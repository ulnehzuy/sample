#include <cstddef>
#include <cstdint>
#include <cstring>

#include <algorithm>
#include <array>
#include <exception>
#include <format>
#include <limits>
#include <print>
#include <ranges>
#include <stdexcept>
#include <string_view>
#include <tuple>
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
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_vulkan.h>

#define VMA_IMPLEMENTATION
#include <vulkan/vk_mem_alloc.h>

namespace
{
	using u16 = std::uint16_t;
	using u32 = std::uint32_t;
	using u64 = std::uint64_t;
	using usz = std::size_t;

	struct Vertex final
	{
		glm::vec3 position;
		glm::vec3 normal;
		glm::vec2 uv;
	};

	struct Uniform final
	{
		glm::mat4 projection;
		glm::mat4 view;
		glm::mat4 model;
		glm::vec4 lightSource;
		u16 textureVariant;
	};

	// mutable normal
	constinit std::array CubeVertices{
	        // clang-format off

		// front (+Z)
		Vertex{{+0.5f, +0.5f, +0.5f}, { 0.0f,  0.0f, +1.0f}, {1.0f, 1.0f}},
		Vertex{{+0.5f, -0.5f, +0.5f}, { 0.0f,  0.0f, +1.0f}, {1.0f, 0.0f}},
		Vertex{{-0.5f, -0.5f, +0.5f}, { 0.0f,  0.0f, +1.0f}, {0.0f, 0.0f}},
		Vertex{{-0.5f, +0.5f, +0.5f}, { 0.0f,  0.0f, +1.0f}, {0.0f, 1.0f}},

		// back (-Z)
		Vertex{{-0.5f, +0.5f, -0.5f}, { 0.0f,  0.0f, -1.0f}, {1.0f, 1.0f}},
		Vertex{{-0.5f, -0.5f, -0.5f}, { 0.0f,  0.0f, -1.0f}, {1.0f, 0.0f}},
		Vertex{{+0.5f, -0.5f, -0.5f}, { 0.0f,  0.0f, -1.0f}, {0.0f, 0.0f}},
		Vertex{{+0.5f, +0.5f, -0.5f}, { 0.0f,  0.0f, -1.0f}, {0.0f, 1.0f}},

		// right (+X)
		Vertex{{+0.5f, +0.5f, -0.5f}, {+1.0f,  0.0f,  0.0f}, {1.0f, 1.0f}},
		Vertex{{+0.5f, -0.5f, -0.5f}, {+1.0f,  0.0f,  0.0f}, {1.0f, 0.0f}},
		Vertex{{+0.5f, -0.5f, +0.5f}, {+1.0f,  0.0f,  0.0f}, {0.0f, 0.0f}},
		Vertex{{+0.5f, +0.5f, +0.5f}, {+1.0f,  0.0f,  0.0f}, {0.0f, 1.0f}},

		// left (-X)
		Vertex{{-0.5f, +0.5f, +0.5f}, {-1.0f,  0.0f,  0.0f}, {1.0f, 1.0f}},
		Vertex{{-0.5f, -0.5f, +0.5f}, {-1.0f,  0.0f,  0.0f}, {1.0f, 0.0f}},
		Vertex{{-0.5f, -0.5f, -0.5f}, {-1.0f,  0.0f,  0.0f}, {0.0f, 0.0f}},
		Vertex{{-0.5f, +0.5f, -0.5f}, {-1.0f,  0.0f,  0.0f}, {0.0f, 1.0f}},

		// top (+Y)
		Vertex{{-0.5f, +0.5f, -0.5f}, { 0.0f, +1.0f,  0.0f}, {1.0f, 1.0f}},
		Vertex{{-0.5f, +0.5f, +0.5f}, { 0.0f, +1.0f,  0.0f}, {1.0f, 0.0f}},
		Vertex{{+0.5f, +0.5f, +0.5f}, { 0.0f, +1.0f,  0.0f}, {0.0f, 0.0f}},
		Vertex{{+0.5f, +0.5f, -0.5f}, { 0.0f, +1.0f,  0.0f}, {0.0f, 1.0f}},

		// bottom (-Y)
		Vertex{{-0.5f, -0.5f, +0.5f}, { 0.0f, -1.0f,  0.0f}, {1.0f, 1.0f}},
		Vertex{{-0.5f, -0.5f, -0.5f}, { 0.0f, -1.0f,  0.0f}, {1.0f, 0.0f}},
		Vertex{{+0.5f, -0.5f, -0.5f}, { 0.0f, -1.0f,  0.0f}, {0.0f, 0.0f}},
		Vertex{{+0.5f, -0.5f, +0.5f}, { 0.0f, -1.0f,  0.0f}, {0.0f, 1.0f}},

	        // clang-format on
	};

	constexpr std::array<u16, 36> CubeIndices{
	        // clang-format off
		 0,  3,  1,  1,  3,  2, // front
		 4,  7,  5,  5,  7,  6, // back
		 8, 11,  9,  9, 11, 10, // right
		12, 15, 13, 13, 15, 14, // left
		16, 17, 19, 17, 18, 19, // top
		20, 21, 23, 21, 22, 23, // bottom
	        // clang-format on
	};

	constexpr std::array<const char*, 2> TexturePaths{
	        "resources/brick.bmp",
	        "resources/smile.bmp",
	};

	constexpr const char* PShaderSourcePath{"resources/vk2026.spirv"};

	constexpr u32 MaxFramesInFlight{2};

	template <class... Ts>
	void Log(std::format_string<Ts...> format, Ts&&... values)
	{
		SDL_Log("%s", std::format(format, std::forward<Ts>(values)...).c_str());
	}

	template <class... Ts>
	[[noreturn]]
	void ThrowRuntimeError(std::format_string<Ts...> format, Ts&&... values)
	{
		throw std::runtime_error{std::format(format, std::forward<Ts>(values)...)};
	}

	// surface should be externally managed
	void LoadBmpImage(const char* pPath, SDL_Surface** ppSurface)
	{
		SDL_Surface* pSurface{SDL_LoadBMP(pPath)};
		if (!pSurface)
			ThrowRuntimeError("SDL_LoadBMP - {}", SDL_GetError());
		*ppSurface = SDL_ConvertSurface(pSurface, SDL_PIXELFORMAT_RGBA32);
		SDL_DestroySurface(pSurface);
		if (!*ppSurface)
			ThrowRuntimeError("SDL_ConvertSurface - {}", SDL_GetError());
	}

	void DemoMain(SDL_Window* pWindow)
	{
		const vk::raii::Context context{
		        reinterpret_cast<PFN_vkGetInstanceProcAddr>(SDL_Vulkan_GetVkGetInstanceProcAddr())
		};

		// INSTANCE

		constexpr vk::ApplicationInfo ApplicationInfo{
		        .apiVersion = vk::ApiVersion13,
		};
		u32 instanceExtensionCount{};
		const char* const* ppInstanceExtensions{SDL_Vulkan_GetInstanceExtensions(&instanceExtensionCount)};
		// llvm/llvm-project#57286 :(
		vk::InstanceCreateInfo instanceCreateInfo{
		        .pApplicationInfo = &ApplicationInfo,
		        .enabledExtensionCount = instanceExtensionCount,
		        .ppEnabledExtensionNames = ppInstanceExtensions,
		};
#if !defined(NDEBUG)
		constexpr std::array<const char*, 1> ValidationLayer{"VK_LAYER_KHRONOS_validation"};
		instanceCreateInfo.enabledLayerCount = ValidationLayer.size();
		instanceCreateInfo.ppEnabledLayerNames = ValidationLayer.data();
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
		const auto physicalDeviceIt{std::ranges::find_if(
		        physicalDevices,
		        [&](const vk::raii::PhysicalDevice& physicalDevice)
		{
			const vk::PhysicalDeviceProperties properties{physicalDevice.getProperties()};
			if (properties.apiVersion < vk::ApiVersion13)
				return false;

			const std::vector extensionProperties{physicalDevice.enumerateDeviceExtensionProperties()};
			if (std::ranges::none_of(
			            extensionProperties,
			            [](const vk::ExtensionProperties& p)
			{ return std::string_view{p.extensionName} == vk::KHRSwapchainExtensionName; }
			    ) ||
			    std::ranges::none_of(extensionProperties, [](const vk::ExtensionProperties& p) {
				return std::string_view{p.extensionName} == vk::KHRMaintenance5ExtensionName;
			}))
				return false;

			// TODO: this might be wrong
			const vk::StructureChain features{physicalDevice.getFeatures2<
			        vk::PhysicalDeviceFeatures2,
			        vk::PhysicalDeviceVulkan12Features,
			        vk::PhysicalDeviceVulkan13Features>()};
			const auto& features2{features.get<vk::PhysicalDeviceFeatures2>()};
			const auto& vulkan12Features{features.get<vk::PhysicalDeviceVulkan12Features>()};
			const auto& vulkan13Features{features.get<vk::PhysicalDeviceVulkan13Features>()};
			if (!features2.features.samplerAnisotropy || !vulkan12Features.bufferDeviceAddress ||
			    !vulkan12Features.descriptorBindingVariableDescriptorCount ||
			    !vulkan13Features.dynamicRendering || !vulkan13Features.synchronization2)
				return false;

			const std::vector queueFamilyProperties{physicalDevice.getQueueFamilyProperties()};
			return getGraphicsQueueFamily(physicalDevice) != std::numeric_limits<u32>::max();
		}
		)};
		if (physicalDeviceIt == physicalDevices.end())
			ThrowRuntimeError("no compatible physical device found");
		const vk::raii::PhysicalDevice physicalDevice{*physicalDeviceIt};
		Log("[I] selected physical device: {}", std::string_view{physicalDevice.getProperties().deviceName});

		// DEVICE AND QUEUE

		const std::vector queueFamilyProperties{physicalDevice.getQueueFamilyProperties()};
		u32 graphicsQueueFamily{getGraphicsQueueFamily(physicalDevice)};
		if (graphicsQueueFamily == std::numeric_limits<u32>::max())
			ThrowRuntimeError("FUCKED UP (THIS SHOULD NOT REALLY HAPPEN)");
		constexpr float GraphicsQueuePriority{1.0f};
		const vk::DeviceQueueCreateInfo graphicsQueueCreateInfo{
		        .queueFamilyIndex = graphicsQueueFamily,
		        .queueCount = 1,
		        .pQueuePriorities = &GraphicsQueuePriority,
		};

		constexpr std::array<const char*, 2> DeviceExtensions{
		        vk::KHRSwapchainExtensionName,
		        vk::KHRMaintenance5ExtensionName,
		};
		const vk::StructureChain<
		        vk::DeviceCreateInfo,
		        vk::PhysicalDeviceFeatures2,
		        vk::PhysicalDeviceVulkan12Features,
		        vk::PhysicalDeviceVulkan13Features,
		        vk::PhysicalDeviceMaintenance5FeaturesKHR>
		        deviceCreateInfoChain{
		                {
		                        .queueCreateInfoCount = 1,
		                        .pQueueCreateInfos = &graphicsQueueCreateInfo,
		                        .enabledExtensionCount = static_cast<u32>(DeviceExtensions.size()),
		                        .ppEnabledExtensionNames = DeviceExtensions.data(),
		                },
		                {
		                        .features =
		                                {
		                                        .samplerAnisotropy = true,
		                                },
		                },
		                {
		                        .descriptorBindingVariableDescriptorCount = true,
		                        .bufferDeviceAddress = true,
		                },
		                {
		                        .synchronization2 = true,
		                        .dynamicRendering = true,
		                },
		                {
		                        .maintenance5 = true,
		                }
		};
		const vk::raii::Device device{physicalDevice, deviceCreateInfoChain.get<vk::DeviceCreateInfo>()};
		const vk::raii::Queue graphicsQueue{device, graphicsQueueFamily, 0};

		// GPU-SIDE ALLOCATOR

		const VmaVulkanFunctions vulkanFunctions{
		        .vkGetInstanceProcAddr = instance.getDispatcher()->vkGetInstanceProcAddr,
		        .vkGetDeviceProcAddr = device.getDispatcher()->vkGetDeviceProcAddr,
		};
		const VmaAllocatorCreateInfo allocatorCreateInfo{
		        .flags = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT,
		        .physicalDevice = static_cast<VkPhysicalDevice>(*physicalDevice),
		        .device = static_cast<VkDevice>(*device),
		        .pVulkanFunctions = &vulkanFunctions,
		        .instance = static_cast<VkInstance>(*instance),
		        .vulkanApiVersion = vk::ApiVersion13,
		};
		VmaAllocator allocator{};
		if (const VkResult r{vmaCreateAllocator(&allocatorCreateInfo, &allocator)}; r != VK_SUCCESS)
			ThrowRuntimeError("vmaCreateAllocator - {}", vk::to_string(static_cast<vk::Result>(r)));

		// SWAP CHAIN

		const vk::SurfaceCapabilitiesKHR surfaceCapabilities{
		        physicalDevice.getSurfaceCapabilitiesKHR(*surface)
		};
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
		        .presentMode = vk::PresentModeKHR::eFifo,
		};
		const vk::raii::SwapchainKHR swapChain{device, swapChainCreateInfo};

		const std::vector swapChainImages{swapChain.getImages()};

		std::vector<vk::raii::ImageView> swapChainImageViews{};
		for (const vk::Image image : swapChainImages)
		{
			swapChainImageViews.emplace_back(
			        device,
			        vk::ImageViewCreateInfo{
			                .image = image,
			                .viewType = vk::ImageViewType::e2D,
			                .format = swapChainCreateInfo.imageFormat,
			                .subresourceRange = {
			                        .aspectMask = vk::ImageAspectFlagBits::eColor,
			                        .levelCount = 1,
			                        .layerCount = 1,
			                },
			        }
			);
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
		        .extent =
		                {
		                        .width = swapChainExtent.width,
		                        .height = swapChainExtent.height,
		                        .depth = 1,
		                },
		        .mipLevels = 1,
		        .arrayLayers = 1,
		        .samples = vk::SampleCountFlagBits::e1,
		        .tiling = vk::ImageTiling::eOptimal,
		        .usage = vk::ImageUsageFlagBits::eDepthStencilAttachment,
		        .initialLayout = vk::ImageLayout::eUndefined,
		};
		constexpr VmaAllocationCreateInfo DepthImageAllocationCreateInfo{
		        .flags = VMA_ALLOCATION_CREATE_DEDICATED_MEMORY_BIT,
		        .usage = VMA_MEMORY_USAGE_AUTO,
		};
		VkImage rawDepthImage{};
		VmaAllocation depthImageAllocation{};
		if (const VkResult r{vmaCreateImage(
		            allocator,
		            reinterpret_cast<const VkImageCreateInfo*>(&depthImageCreateInfo),
		            &DepthImageAllocationCreateInfo,
		            &rawDepthImage,
		            &depthImageAllocation,
		            nullptr
		    )};
		    r != VK_SUCCESS)
			ThrowRuntimeError("vmaCreateImage - {}", vk::to_string(static_cast<vk::Result>(r)));
		const vk::Image depthImage{rawDepthImage};

		const vk::raii::ImageView depthImageView{
		        device,
		        vk::ImageViewCreateInfo{
		                .image = depthImage,
		                .viewType = vk::ImageViewType::e2D,
		                .format = depthFormat,
		                .subresourceRange = {
		                        .aspectMask = vk::ImageAspectFlagBits::eDepth,
		                        .levelCount = 1,
		                        .layerCount = 1,
		                },
		        }
		};

		// GEOMETRY

		constexpr vk::DeviceSize CubeVertexSize{CubeVertices.size() * sizeof(Vertex)};
		constexpr vk::DeviceSize CubeIndexSize{CubeIndices.size() * sizeof(u16)};
		const vk::BufferCreateInfo cubeBufferCreateInfo{
		        .size = CubeVertexSize + CubeIndexSize,
		        .usage = vk::BufferUsageFlagBits::eVertexBuffer | vk::BufferUsageFlagBits::eIndexBuffer,
		};
		constexpr VmaAllocationCreateInfo CubeAllocationCreateInfo{
		        .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
			         VMA_ALLOCATION_CREATE_HOST_ACCESS_ALLOW_TRANSFER_INSTEAD_BIT |
			         VMA_ALLOCATION_CREATE_MAPPED_BIT,
		        .usage = VMA_MEMORY_USAGE_AUTO,
		};
		VkBuffer rawCubeBuffer{};
		VmaAllocation cubeAllocation{};
		VmaAllocationInfo cubeAllocationInfo{};
		if (const VkResult r{vmaCreateBuffer(
		            allocator,
		            reinterpret_cast<const VkBufferCreateInfo*>(&cubeBufferCreateInfo),
		            &CubeAllocationCreateInfo,
		            &rawCubeBuffer,
		            &cubeAllocation,
		            &cubeAllocationInfo
		    )};
		    r != VK_SUCCESS)
			ThrowRuntimeError("vmaCreateBuffer - {}", vk::to_string(static_cast<vk::Result>(r)));

		std::memcpy(cubeAllocationInfo.pMappedData, CubeVertices.data(), CubeVertexSize);
		std::memcpy(
		        static_cast<std::byte*>(cubeAllocationInfo.pMappedData) + CubeVertexSize,
		        CubeIndices.data(),
		        CubeIndexSize
		);

		// UNIFORM

		std::array<Uniform, MaxFramesInFlight> uniforms{};
		uniforms.fill({
		        {0.0f},
		        {0.0f},
		        {0.0f},
		        {0.0f, 8.0f, 8.0f, 0.0f},
		        0,
		});

		std::array<vk::Buffer, MaxFramesInFlight> uniformBuffers{};
		std::array<VmaAllocation, MaxFramesInFlight> uniformAllocations{};
		std::array<VmaAllocationInfo, MaxFramesInFlight> uniformAllocationInfos{};
		std::array<vk::DeviceAddress, MaxFramesInFlight> uniformDeviceAddresses{};
		for (const auto&& [buffer, allocation, allocationInfo, deviceAddress] : std::views::zip(
		             uniformBuffers, uniformAllocations, uniformAllocationInfos, uniformDeviceAddresses
		     ))
		{
			constexpr vk::BufferCreateInfo UniformBufferCreateInfo{
			        .size = sizeof(Uniform),
			        .usage = vk::BufferUsageFlagBits::eShaderDeviceAddress,
			};
			constexpr VmaAllocationCreateInfo UniformAllocationCreateInfo{
			        .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
				         VMA_ALLOCATION_CREATE_HOST_ACCESS_ALLOW_TRANSFER_INSTEAD_BIT |
				         VMA_ALLOCATION_CREATE_MAPPED_BIT,
			        .usage = VMA_MEMORY_USAGE_AUTO,
			};

			VkBuffer rawUniformBuffer{};
			if (const VkResult r{vmaCreateBuffer(
			            allocator,
			            reinterpret_cast<const VkBufferCreateInfo*>(&UniformBufferCreateInfo),
			            &UniformAllocationCreateInfo,
			            &rawUniformBuffer,
			            &allocation,
			            &allocationInfo
			    )};
			    r != VK_SUCCESS)
				ThrowRuntimeError("vmaCreateBuffer - {}", vk::to_string(static_cast<vk::Result>(r)));
			buffer = rawUniformBuffer;

			deviceAddress = device.getBufferAddress(
			        vk::BufferDeviceAddressInfo{
			                .buffer = buffer,
			        }
			);
		}

		// SYNCHRONIZATION

		std::vector<vk::raii::Fence> fences{};
		fences.reserve(MaxFramesInFlight);
		std::vector<vk::raii::Semaphore> imageAcquiredSemaphores{};
		imageAcquiredSemaphores.reserve(MaxFramesInFlight);
		for (u32 i{}; i < MaxFramesInFlight; ++i)
		{
			fences.emplace_back(
			        device,
			        vk::FenceCreateInfo{
			                .flags = vk::FenceCreateFlagBits::eSignaled,
			        }
			);
			imageAcquiredSemaphores.emplace_back(device, vk::SemaphoreCreateInfo{});
		}

		std::vector<vk::raii::Semaphore> renderCompleteSemaphores{};
		renderCompleteSemaphores.reserve(swapChainImages.size());
		for (usz i{}; i < swapChainImages.size(); ++i)
			renderCompleteSemaphores.emplace_back(device, vk::SemaphoreCreateInfo{});

		// COMMAND POOL AND BUFFERS

		const vk::raii::CommandPool commandPool{
		        device,
		        vk::CommandPoolCreateInfo{
		                .flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
		                .queueFamilyIndex = graphicsQueueFamily,
		        }
		};
		const vk::raii::CommandBuffers commandBuffers{
		        device,
		        vk::CommandBufferAllocateInfo{
		                .commandPool = *commandPool,
		                .commandBufferCount = MaxFramesInFlight,
		        }
		};

		// TEXTURES

		std::array<vk::Image, TexturePaths.size()> textureImages{};
		std::array<VmaAllocation, TexturePaths.size()> textureAllocations{};
		std::array<vk::DescriptorImageInfo, TexturePaths.size()> textureDescriptorImageInfos{};

		std::vector<vk::raii::ImageView> textureImageViews{};
		textureImageViews.reserve(TexturePaths.size());
		std::vector<vk::raii::Sampler> textureSamplers{};
		textureSamplers.reserve(TexturePaths.size());

		for (const auto&& [path, image, allocation, descriptorImageInfo] :
		     std::views::zip(TexturePaths, textureImages, textureAllocations, textureDescriptorImageInfos))
		{
			SDL_Surface* pImageData{};
			LoadBmpImage(path, &pImageData);

			// CREATE IMAGE AND VIEW

			const vk::ImageCreateInfo textureImageCreateInfo{
			        .imageType = vk::ImageType::e2D,
			        .format = vk::Format::eR8G8B8A8Srgb,
			        .extent =
			                {
			                        .width = static_cast<u32>(pImageData->w),
			                        .height = static_cast<u32>(pImageData->h),
			                        .depth = 1,
			                },
			        .mipLevels = 1,
			        .arrayLayers = 1,
			        .samples = vk::SampleCountFlagBits::e1,
			        .tiling = vk::ImageTiling::eOptimal,
			        .usage = vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled,
			        .initialLayout = vk::ImageLayout::eUndefined,
			};
			constexpr VmaAllocationCreateInfo TextureAllocationCreateInfo{
			        .usage = VMA_MEMORY_USAGE_AUTO,
			};

			VkImage rawTextureImage{};
			if (const VkResult r{vmaCreateImage(
			            allocator,
			            reinterpret_cast<const VkImageCreateInfo*>(&textureImageCreateInfo),
			            &TextureAllocationCreateInfo,
			            &rawTextureImage,
			            &allocation,
			            nullptr
			    )};
			    r != VK_SUCCESS)
				ThrowRuntimeError("vmaCreateImage - {}", vk::to_string(static_cast<vk::Result>(r)));
			image = rawTextureImage;

			textureImageViews.emplace_back(
			        device,
			        vk::ImageViewCreateInfo{
			                .image = image,
			                .viewType = vk::ImageViewType::e2D,
			                .format = textureImageCreateInfo.format,
			                .subresourceRange = {
			                        .aspectMask = vk::ImageAspectFlagBits::eColor,
			                        .levelCount = 1,
			                        .layerCount = 1,
			                },
			        }
			);

			// CREATE STAGING BUFFER

			const auto imageDataSize{static_cast<vk::DeviceSize>(pImageData->h * pImageData->pitch)};
			const vk::BufferCreateInfo stagingBufferCreateInfo{
			        .size = imageDataSize,
			        .usage = vk::BufferUsageFlagBits::eTransferSrc,
			};
			constexpr VmaAllocationCreateInfo StagingBufferAllocationCreateInfo{
			        .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
				         VMA_ALLOCATION_CREATE_MAPPED_BIT,
			        .usage = VMA_MEMORY_USAGE_AUTO,
			};
			VkBuffer rawStagingBuffer{};
			VmaAllocation stagingBufferAllocation{};
			VmaAllocationInfo stagingBufferAllocationInfo{};
			if (const VkResult r{vmaCreateBuffer(
			            allocator,
			            reinterpret_cast<const VkBufferCreateInfo*>(&stagingBufferCreateInfo),
			            &StagingBufferAllocationCreateInfo,
			            &rawStagingBuffer,
			            &stagingBufferAllocation,
			            &stagingBufferAllocationInfo
			    )};
			    r != VK_SUCCESS)
				ThrowRuntimeError("vmaCreateBuffer - {}", vk::to_string(static_cast<vk::Result>(r)));

			const vk::Buffer stagingBuffer{rawStagingBuffer};
			std::memcpy(stagingBufferAllocationInfo.pMappedData, pImageData->pixels, imageDataSize);

			// RECORD COMMANDS

			const vk::raii::Fence tmpFence{device, vk::FenceCreateInfo{}};
			const vk::raii::CommandBuffer tmpCommandBuffer{std::move(
			        vk::raii::CommandBuffers{
			                device,
			                vk::CommandBufferAllocateInfo{
			                        .commandPool = commandPool,
			                        .commandBufferCount = 1,
			                }
			        }.front()
			)};

			tmpCommandBuffer.begin(
			        vk::CommandBufferBeginInfo{
			                .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit,
			        }
			);
			const vk::ImageMemoryBarrier2 imageTransferBarrier{
			        .srcStageMask = vk::PipelineStageFlagBits2::eNone,
			        .srcAccessMask = vk::AccessFlagBits2::eNone,
			        .dstStageMask = vk::PipelineStageFlagBits2::eTransfer,
			        .dstAccessMask = vk::AccessFlagBits2::eTransferWrite,
			        .oldLayout = vk::ImageLayout::eUndefined,
			        .newLayout = vk::ImageLayout::eTransferDstOptimal,
			        .image = image,
			        .subresourceRange = {
			                .aspectMask = vk::ImageAspectFlagBits::eColor,
			                .levelCount = 1,
			                .layerCount = 1,
			        },
			};
			tmpCommandBuffer.pipelineBarrier2(
			        vk::DependencyInfo{
			                .imageMemoryBarrierCount = 1,
			                .pImageMemoryBarriers = &imageTransferBarrier,
			        }
			);
			tmpCommandBuffer.copyBufferToImage(
			        stagingBuffer,
			        image,
			        vk::ImageLayout::eTransferDstOptimal,
			        vk::BufferImageCopy{
			                .imageSubresource =
			                        {
			                                .aspectMask = vk::ImageAspectFlagBits::eColor,
			                                .mipLevel = 0,
			                                .layerCount = 1,
			                        },
			                .imageExtent = {
			                        .width = static_cast<u32>(pImageData->w),
			                        .height = static_cast<u32>(pImageData->h),
			                        .depth = 1,
			                },
			        }
			);
			const vk::ImageMemoryBarrier2 imageReadBarrier{
			        .srcStageMask = vk::PipelineStageFlagBits2::eTransfer,
			        .srcAccessMask = vk::AccessFlagBits2::eTransferWrite,
			        .dstStageMask = vk::PipelineStageFlagBits2::eFragmentShader,
			        .dstAccessMask = vk::AccessFlagBits2::eShaderRead,
			        .oldLayout = vk::ImageLayout::eTransferDstOptimal,
			        .newLayout = vk::ImageLayout::eReadOnlyOptimal,
			        .image = image,
			        .subresourceRange = {
			                .aspectMask = vk::ImageAspectFlagBits::eColor,
			                .levelCount = 1,
			                .layerCount = 1,
			        },
			};
			tmpCommandBuffer.pipelineBarrier2(
			        vk::DependencyInfo{
			                .imageMemoryBarrierCount = 1,
			                .pImageMemoryBarriers = &imageReadBarrier,
			        }
			);
			tmpCommandBuffer.end();

			// SUBMIT COMMANDS

			const vk::CommandBufferSubmitInfo tmpSubmitInfo{
			        .commandBuffer = tmpCommandBuffer,
			};
			graphicsQueue.submit2(
			        vk::SubmitInfo2{
			                .commandBufferInfoCount = 1,
			                .pCommandBufferInfos = &tmpSubmitInfo,
			        },
			        tmpFence
			);
			std::ignore = device.waitForFences(*tmpFence, true, std::numeric_limits<u64>::max());

			// CREATE SAMPLER AND DESCRIPTOR INFO

			textureSamplers.emplace_back(
			        device,
			        vk::SamplerCreateInfo{
			                .magFilter = vk::Filter::eLinear,
			                .minFilter = vk::Filter::eLinear,
			                .mipmapMode = vk::SamplerMipmapMode::eLinear,
			                .anisotropyEnable = true,
			                .maxAnisotropy = 8.0f,
			                .maxLod = 1,
			        }
			);
			descriptorImageInfo = {
			        .sampler = *textureSamplers.back(),
			        .imageView = *textureImageViews.back(),
			        .imageLayout = vk::ImageLayout::eReadOnlyOptimal,
			};

			// DESTRUCTION

			vmaDestroyBuffer(allocator, rawStagingBuffer, stagingBufferAllocation);
			SDL_DestroySurface(pImageData);
		}

		// DESCRIPTORS

		constexpr vk::DescriptorBindingFlags TextureDescriptorBindingFlags{
		        vk::DescriptorBindingFlagBits::eVariableDescriptorCount
		};
		const vk::DescriptorSetLayoutBindingFlagsCreateInfo textureDescriptorSetLayoutBindingFlagsCreateInfo{
		        .bindingCount = 1,
		        .pBindingFlags = &TextureDescriptorBindingFlags,
		};
		constexpr vk::DescriptorSetLayoutBinding TextureDescriptorSetLayoutBinding{
		        .descriptorType = vk::DescriptorType::eCombinedImageSampler,
		        .descriptorCount = static_cast<u32>(TexturePaths.size()),
		        .stageFlags = vk::ShaderStageFlagBits::eFragment,
		};
		const vk::raii::DescriptorSetLayout textureDescriptorSetLayout{
		        device,
		        vk::DescriptorSetLayoutCreateInfo{
		                .pNext = &textureDescriptorSetLayoutBindingFlagsCreateInfo,
		                .bindingCount = 1,
		                .pBindings = &TextureDescriptorSetLayoutBinding,
		        }
		};

		constexpr vk::DescriptorPoolSize TextureDescriptorPoolSize{
		        .type = vk::DescriptorType::eCombinedImageSampler,
		        .descriptorCount = TexturePaths.size(),
		};
		const vk::raii::DescriptorPool textureDescriptorPool{
		        device,
		        vk::DescriptorPoolCreateInfo{
		                .flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet,
		                .maxSets = 1,
		                .poolSizeCount = 1,
		                .pPoolSizes = &TextureDescriptorPoolSize,
		        }
		};

		constexpr u32 TextureDescriptorCount{TexturePaths.size()};
		const vk::DescriptorSetVariableDescriptorCountAllocateInfo
		        textureDescriptorSetVariableDescriptorCountAllocateInfo{
		                .descriptorSetCount = 1,
		                .pDescriptorCounts = &TextureDescriptorCount,
		};
		const vk::raii::DescriptorSet textureDescriptorSet{std::move(
		        vk::raii::DescriptorSets{
		                device,
		                vk::DescriptorSetAllocateInfo{
		                        .pNext = &textureDescriptorSetVariableDescriptorCountAllocateInfo,
		                        .descriptorPool = *textureDescriptorPool,
		                        .descriptorSetCount = 1,
		                        .pSetLayouts = &*textureDescriptorSetLayout,
		                }
		        }.front()
		)};
		device.updateDescriptorSets(
		        vk::WriteDescriptorSet{
		                .dstSet = textureDescriptorSet,
		                .descriptorCount = static_cast<u32>(textureDescriptorImageInfos.size()),
		                .descriptorType = TextureDescriptorSetLayoutBinding.descriptorType,
		                .pImageInfo = textureDescriptorImageInfos.data(),
		        },
		        nullptr
		);

		// SHADERS

		usz shaderSourceSize{};
		void* pShaderSource{SDL_LoadFile(PShaderSourcePath, &shaderSourceSize)};
		if (!pShaderSource)
			ThrowRuntimeError("SDL_LoadFile - {}", SDL_GetError());
		const vk::ShaderModuleCreateInfo shaderModuleCreateInfo{
		        .codeSize = shaderSourceSize,
		        .pCode = reinterpret_cast<u32*>(pShaderSource),
		};

		// GRAPHICS PIPELINE

		constexpr vk::PushConstantRange PushConstantRange{
		        .stageFlags = vk::ShaderStageFlagBits::eVertex,
		        .size = sizeof(vk::DeviceSize),
		};
		const vk::raii::PipelineLayout pipelineLayout{
		        device,
		        vk::PipelineLayoutCreateInfo{
		                .setLayoutCount = 1,
		                .pSetLayouts = &textureDescriptorSetLayout,
		                .pushConstantRangeCount = 1,
		                .pPushConstantRanges = &PushConstantRange,
		        }
		};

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

		SDL_free(pShaderSource);
		for (const auto&& [image, allocation] : std::views::zip(textureImages, textureAllocations))
			vmaDestroyImage(allocator, static_cast<VkImage>(image), allocation);
		for (const auto&& [buffer, allocation] : std::views::zip(uniformBuffers, uniformAllocations))
			vmaDestroyBuffer(allocator, static_cast<VkBuffer>(buffer), allocation);
		vmaDestroyBuffer(allocator, rawCubeBuffer, cubeAllocation);
		vmaDestroyImage(allocator, rawDepthImage, depthImageAllocation);
		vmaDestroyAllocator(allocator);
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
