#include <cstddef>

#include <algorithm>
#include <array>
#include <exception>
#include <format>
#include <limits>
#include <print>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

#define VK_NO_PROTOTYPES // VULKAN_HPP_DISPATCH_LOADER_DYNAMIC=1
#define VULKAN_HPP_ENABLE_DYNAMIC_LOADER_TOOL 0
#define VULKAN_HPP_NO_CONSTRUCTORS
#define VULKAN_HPP_NO_SMART_HANDLE
#include <vulkan/vulkan/vulkan_raii.hpp>

#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/ext.hpp>
#include <glm/glm.hpp>

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>

#define VMA_IMPLEMENTATION
#include <vulkan/vk_mem_alloc.h>

namespace
{
	template <class... Ts>
	void Log(std::format_string<Ts...> format, Ts&&... values)
	{
		std::println(stderr, format, std::forward<Ts>(values)...);
	}

	template <class... Ts>
	[[noreturn]]
	void ThrowRuntimeError(std::format_string<Ts...> format, Ts&&... values)
	{
		throw std::runtime_error{std::format(format, std::forward<Ts>(values)...)};
	}

	void DemoMain(SDL_Window* pWindow)
	{
		using u32 = uint32_t; // provided by Vulkan

		const vk::raii::Context context{reinterpret_cast<PFN_vkGetInstanceProcAddr>(
			SDL_Vulkan_GetVkGetInstanceProcAddr())};

		// INSTANCE

		constexpr vk::ApplicationInfo ApplicationInfo{.apiVersion = vk::ApiVersion13};
		u32 instanceExtensionCount{};
		const char* const* ppInstanceExtensions{SDL_Vulkan_GetInstanceExtensions(&instanceExtensionCount)};
		// llvm/llvm-project#57286
		vk::InstanceCreateInfo instanceCreateInfo{
			.pApplicationInfo = &ApplicationInfo,
			.enabledExtensionCount = instanceExtensionCount,
			.ppEnabledExtensionNames = ppInstanceExtensions
		};
#if !defined(NDEBUG)
		constexpr std::array<const char*, 1> ValidationLayer{"VK_LAYER_KHRONOS_validation"};
		instanceCreateInfo.setPEnabledLayerNames(ValidationLayer);
#endif
		const vk::raii::Instance instance{context, instanceCreateInfo};

		// SURFACE

		VkSurfaceKHR rawSurface{};
		if (!SDL_Vulkan_CreateSurface(pWindow, static_cast<VkInstance>(*instance), nullptr, &rawSurface))
			ThrowRuntimeError("SDL_Vulkan_CreateSurface - ", SDL_GetError());
		const vk::raii::SurfaceKHR surface{instance, rawSurface};

		// PHYSICAL DEVICE

		const auto getGraphicsQueueFamily{[&surface](const vk::raii::PhysicalDevice& physicalDevice)
		{
			const std::vector properties{physicalDevice.getQueueFamilyProperties()};
			for (u32 i{}; i < properties.size(); ++i)
			{
				if (properties[i].queueFlags & vk::QueueFlagBits::eGraphics &&
				    physicalDevice.getSurfaceSupportKHR(i, *surface))
					return i;
			}
			return std::numeric_limits<u32>::max();
		}};

		const vk::raii::PhysicalDevices physicalDevices{instance};
		const auto physicalDeviceIt{std::ranges::find_if(physicalDevices,
		                                                 [&](const vk::raii::PhysicalDevice& physicalDevice)
		{
			const vk::PhysicalDeviceProperties properties{physicalDevice.getProperties()};
			if (properties.apiVersion < vk::ApiVersion13)
				return false;

			const std::vector extensionProperties{physicalDevice.enumerateDeviceExtensionProperties()};
			if (std::ranges::none_of(extensionProperties, [](const vk::ExtensionProperties& p) {
				return std::string_view{p.extensionName} == vk::KHRSwapchainExtensionName;
			}))
				return false;

			// TODO: this might be wrong
			const vk::StructureChain features{
				physicalDevice.getFeatures2<vk::PhysicalDeviceFeatures2,
				                            vk::PhysicalDeviceVulkan12Features,
				                            vk::PhysicalDeviceVulkan13Features>()
			};
			const auto& vulkan12Features{features.get<vk::PhysicalDeviceVulkan12Features>()};
			const auto& vulkan13Features{features.get<vk::PhysicalDeviceVulkan13Features>()};
			if (!vulkan12Features.bufferDeviceAddress || !vulkan13Features.dynamicRendering ||
			    !vulkan13Features.synchronization2)
				return false;

			const std::vector queueFamilyProperties{physicalDevice.getQueueFamilyProperties()};
			return getGraphicsQueueFamily(physicalDevice) != std::numeric_limits<u32>::max();
		})};
		if (physicalDeviceIt == physicalDevices.end())
			ThrowRuntimeError("no compatible physical device found");
		const vk::raii::PhysicalDevice physicalDevice{*physicalDeviceIt};
		Log("[I] selected physical device: {}", std::string_view{physicalDevice.getProperties().deviceName});

		// DEVICE AND QUEUE

		const std::vector queueFamilyProperties{physicalDevice.getQueueFamilyProperties()};
		u32 graphicsQueueFamily{getGraphicsQueueFamily(physicalDevice)};
		if (graphicsQueueFamily == std::numeric_limits<u32>::max())
			ThrowRuntimeError("FUCKED UP (THIS SHOULD NOT REALLY HAPPEN)");
		constexpr float graphicsQueuePriority{1.0f};
		const vk::DeviceQueueCreateInfo graphicsQueueCreateInfo{
			.queueFamilyIndex = graphicsQueueFamily,
			.queueCount = 1,
			.pQueuePriorities = &graphicsQueuePriority
		};

		const vk::StructureChain<vk::DeviceCreateInfo,
		                         vk::PhysicalDeviceVulkan12Features,
		                         vk::PhysicalDeviceVulkan13Features>
			deviceCreateInfoChain{
				{.queueCreateInfoCount = 1,
				 .pQueueCreateInfos = &graphicsQueueCreateInfo,
				 .enabledExtensionCount = 1,
				 .ppEnabledExtensionNames = &vk::KHRSwapchainExtensionName},
				{.bufferDeviceAddress = true},
				{.synchronization2 = true, .dynamicRendering = true}
		};
		const vk::raii::Device device{physicalDevice, deviceCreateInfoChain.get<vk::DeviceCreateInfo>()};
		const vk::raii::Queue graphicsQueue{device, graphicsQueueFamily, 0};

		// GPU-SIDE ALLOCATOR

		const VmaVulkanFunctions vulkanFunctions{
			.vkGetInstanceProcAddr = instance.getDispatcher()->vkGetInstanceProcAddr,
			.vkGetDeviceProcAddr = device.getDispatcher()->vkGetDeviceProcAddr
		};
		const VmaAllocatorCreateInfo allocatorCreateInfo{
			.flags = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT,
			.physicalDevice = static_cast<VkPhysicalDevice>(*physicalDevice),
			.device = static_cast<VkDevice>(*device),
			.pVulkanFunctions = &vulkanFunctions,
			.instance = static_cast<VkInstance>(*instance),
			.vulkanApiVersion = vk::ApiVersion13
		};
		VmaAllocator allocator{};
		if (const VkResult r{vmaCreateAllocator(&allocatorCreateInfo, &allocator)}; r != VK_SUCCESS)
			ThrowRuntimeError("vmaCreateAllocator - {}", vk::to_string(static_cast<vk::Result>(r)));

		// SWAP CHAIN

		const vk::SurfaceCapabilitiesKHR surfaceCapabilities{physicalDevice.getSurfaceCapabilitiesKHR(
			*surface)};
		vk::Extent2D swapChainExtent{surfaceCapabilities.currentExtent};
		if (swapChainExtent.width == std::numeric_limits<u32>::max())
		{
			int width{};
			int height{};
			if (!SDL_GetWindowSizeInPixels(pWindow, &width, &height))
				ThrowRuntimeError("SDL_GetWindowSizeInPixels - {}", SDL_GetError());
			swapChainExtent.width = static_cast<u32>(width);
			swapChainExtent.height = static_cast<u32>(height);
		}

		const vk::SwapchainCreateInfoKHR swapChainCreateInfo{
			.surface = *surface,
			.minImageCount = surfaceCapabilities.minImageCount,
			.imageFormat = vk::Format::eB8G8R8A8Srgb,
			.imageColorSpace = vk::ColorSpaceKHR::eSrgbNonlinear,
			.imageExtent = swapChainExtent,
			.imageArrayLayers = 1,
			.imageUsage = vk::ImageUsageFlagBits::eColorAttachment,
			.preTransform = vk::SurfaceTransformFlagBitsKHR::eIdentity,
			.compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque,
			.presentMode = vk::PresentModeKHR::eFifo
		};
		const vk::raii::SwapchainKHR swapChain{device, swapChainCreateInfo};
		const std::vector swapChainImages{swapChain.getImages()};

		std::vector<vk::raii::ImageView> swapChainImageViews{};
		for (const vk::Image image : swapChainImages)
		{
			const vk::ImageViewCreateInfo createInfo{
				.image = image,
				.viewType = vk::ImageViewType::e2D,
				.format = swapChainCreateInfo.imageFormat,
				.subresourceRange = {
					.aspectMask = vk::ImageAspectFlagBits::eColor, .levelCount = 1, .layerCount = 1
				}
			};
			swapChainImageViews.emplace_back(device, createInfo);
		}

		// DEPTH ATTACHMENT

		vk::Format depthFormat{vk::Format::eD32SfloatS8Uint};
		vk::FormatProperties depthFormatProperties{physicalDevice.getFormatProperties(depthFormat)};
		if (!(depthFormatProperties.optimalTilingFeatures & vk::FormatFeatureFlagBits::eDepthStencilAttachment))
		{
			// one of the two formats must be supported
			depthFormat = vk::Format::eD24UnormS8Uint;
			depthFormatProperties = physicalDevice.getFormatProperties(depthFormat);
		}
		const vk::ImageCreateInfo depthImageCreateInfo{
			.imageType = vk::ImageType::e2D,
			.format = depthFormat,
			.extent = {.width = swapChainExtent.width, .height = swapChainExtent.height, .depth = 1},
			.mipLevels = 1,
			.arrayLayers = 1,
			.samples = vk::SampleCountFlagBits::e1,
			.tiling = vk::ImageTiling::eOptimal,
			.usage = vk::ImageUsageFlagBits::eDepthStencilAttachment,
			.initialLayout = vk::ImageLayout::eUndefined
		};
		const VmaAllocationCreateInfo depthImageAllocationCreateInfo{
			.flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT, .usage = VMA_MEMORY_USAGE_AUTO
		};
		VkImage rawDepthImage{};
		VmaAllocation depthImageAllocation{};
		if (const VkResult r{vmaCreateImage(allocator,
		                                    reinterpret_cast<const VkImageCreateInfo*>(&depthImageCreateInfo),
		                                    &depthImageAllocationCreateInfo,
		                                    &rawDepthImage,
		                                    &depthImageAllocation,
		                                    nullptr)};
		    r != VK_SUCCESS)
			ThrowRuntimeError("vmaCreateImage - {}", vk::to_string(static_cast<vk::Result>(r)));
		const vk::Image depthImage{rawDepthImage};

		const vk::ImageViewCreateInfo depthImageViewCreateInfo{
			.image = depthImage,
			.viewType = vk::ImageViewType::e2D,
			.format = depthFormat,
			.subresourceRange = {
				.aspectMask = vk::ImageAspectFlagBits::eDepth, .levelCount = 1, .layerCount = 1
			}
		};
		const vk::raii::ImageView depthImageView{device, depthImageViewCreateInfo};

		// MESH AND TEXTURES

		// TODO

		// MAIN LOOP

		bool quit{};
		while (!quit)
		{
			SDL_Event event{};
			while (SDL_PollEvent(&event))
			{
				if (event.type == SDL_EVENT_QUIT)
				{
					quit = true;
					break;
				}
			}
		}

		// DESTRUCTION

		vmaDestroyImage(allocator, rawDepthImage, depthImageAllocation);
	}

	void Demo()
	{
		if (!SDL_Init(SDL_INIT_VIDEO))
			ThrowRuntimeError("SDL_Init - {}", SDL_GetError());
		SDL_Window* pWindow{SDL_CreateWindow(__func__, 800, 600, SDL_WINDOW_VULKAN)};
		if (!pWindow)
			ThrowRuntimeError("SDL_CreateWindow - {}", SDL_GetError());

		// vk::raii::Context must be destroyed before calling SDL_Quit()
		DemoMain(pWindow);

		SDL_DestroyWindow(pWindow);
		SDL_Quit();
	}
} // namespace

int main()
{
	try
	{
		Demo();
	}
	catch (const std::exception& error)
	{
		Log("[F] {}", error.what());
		return 1;
	}
	catch (...)
	{
		Log("[F] unknown fatal error");
		return 1;
	}
}
