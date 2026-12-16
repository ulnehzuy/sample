// gl8: instancing using vertex attributes

#include <cstddef>
#include <cstdint>

#include <algorithm>
#include <array>
#include <bit>
#include <format>
#include <iostream>
#include <memory>
#include <optional>
#include <print>
#include <random>
#include <span>
#include <stdexcept>
#include <string_view>

#define GLM_FORCE_INLINE
#include <glm/ext.hpp>
#include <glm/glm.hpp>

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#define GLAD_GL_IMPLEMENTATION
#include <glad/gl.h>

class GObject final
{
	GLuint _vertexArray{};
	GLsizei _vertexCount{};
	GLsizei _elementCount{};
	std::array<GLuint, 2> _bufferStorage{};

public:
	GObject(std::span<const GLfloat> vertexData, std::span<const GLuint> elementData)
	{
		glGenVertexArrays(1, &_vertexArray);
		glBindVertexArray(_vertexArray);

		glGenBuffers(_bufferStorage.size(), _bufferStorage.data());

		glBindBuffer(GL_ARRAY_BUFFER, _bufferStorage[0]);
		glBufferData(GL_ARRAY_BUFFER, vertexData.size() * sizeof(GLfloat), vertexData.data(), GL_STATIC_DRAW);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, _bufferStorage[1]);
		glBufferData(
		        GL_ELEMENT_ARRAY_BUFFER, elementData.size() * sizeof(GLuint), elementData.data(), GL_STATIC_DRAW
		);

		glVertexAttribPointer(
		        0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat), std::bit_cast<void*>(uintptr_t{0})
		);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(
		        1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(GLfloat), std::bit_cast<void*>(3 * sizeof(GLfloat))
		);
		glEnableVertexAttribArray(1);

		_vertexCount = static_cast<GLsizei>(vertexData.size());
		_elementCount = static_cast<GLsizei>(elementData.size());
	}

	~GObject()
	{
		glDeleteBuffers(_bufferStorage.size(), _bufferStorage.data());
		glDeleteVertexArrays(1, &_vertexArray);
	}

	void Bind() const noexcept
	{
		glBindVertexArray(_vertexArray);
	}

	void Draw() const noexcept
	{
		glDrawElements(GL_TRIANGLES, _elementCount, GL_UNSIGNED_INT, nullptr);
	}

	void DrawInstanced(GLsizei count) noexcept
	{
		glDrawElementsInstanced(GL_TRIANGLES, _elementCount, GL_UNSIGNED_INT, nullptr, count);
	}
};

class GShader final
{
	GLuint _program{glCreateProgram()};

	static void CompileShader(GLuint shader)
	{
		glCompileShader(shader);

		GLint result{};
		glGetShaderiv(shader, GL_COMPILE_STATUS, &result);
		if (!result)
		{
			GLint logLength;
			glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
			if (logLength > 1)
			{
				const auto pLog{std::make_unique_for_overwrite<char[]>(static_cast<size_t>(logLength))};
				glGetShaderInfoLog(shader, logLength, nullptr, pLog.get());
				throw std::runtime_error{std::format("glCompileShader - {}", pLog.get())};
			}
			throw std::runtime_error{"glCompileShader - unknown error"};
		}
	}

	static void LinkProgram(GLuint program)
	{
		glLinkProgram(program);

		GLint result{};
		glGetProgramiv(program, GL_LINK_STATUS, &result);
		if (!result)
		{
			GLint logLength;
			glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
			if (logLength > 1)
			{
				const auto pLog{std::make_unique_for_overwrite<char[]>(static_cast<size_t>(logLength))};
				glGetProgramInfoLog(program, logLength, nullptr, pLog.get());
				throw std::runtime_error{std::format("glLinkProgram - {}", pLog.get())};
			}
			throw std::runtime_error{"glLinkProgram - unknown error"};
		}
	}

public:
	GShader(const char* pVertexShaderSource, const char* pFragmentShaderSource)
	{
		const GLuint vertexShader{glCreateShader(GL_VERTEX_SHADER)};
		glShaderSource(vertexShader, 1, &pVertexShaderSource, nullptr);
		CompileShader(vertexShader);

		const GLuint fragmentShader{glCreateShader(GL_FRAGMENT_SHADER)};
		glShaderSource(fragmentShader, 1, &pFragmentShaderSource, nullptr);
		CompileShader(fragmentShader);

		glAttachShader(_program, vertexShader);
		glAttachShader(_program, fragmentShader);
		LinkProgram(_program);

		glDeleteShader(vertexShader);
		glDeleteShader(fragmentShader);
	}

	~GShader()
	{
		glDeleteProgram(_program);
	}

	GShader(const GShader&) = delete;
	GShader& operator=(const GShader&) = delete;

	GShader(GShader&&) noexcept = default;
	GShader& operator=(GShader&&) noexcept = default;

	void Use() const noexcept
	{
		glUseProgram(_program);
	}

	[[nodiscard]]
	GLint GetUniformLocation(const char* pName) const noexcept
	{
		return glGetUniformLocation(_program, pName);
	}

	void Uniform(GLint location, GLint v0) const noexcept
	{
		glUniform1i(location, v0);
	}

	void Uniform(GLint location, glm::mat4 v0) const noexcept
	{
		glUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(v0));
	}
};

class GTexture final
{
	GLuint _texture{};

public:
	GTexture(const char* pPath)
	{
		SDL_Surface* pImage{SDL_LoadBMP(pPath)};
		if (!pImage)
			throw std::runtime_error{std::format("SDL_LoadBMP - {}", SDL_GetError())};
		SDL_Surface* pImage32{SDL_ConvertSurface(pImage, SDL_PIXELFORMAT_RGBA32)};
		SDL_DestroySurface(pImage);
		if (!pImage32)
			throw std::runtime_error{std::format("SDL_ConvertSurface - {}", SDL_GetError())};

		glActiveTexture(GL_TEXTURE0);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

		glGenTextures(1, &_texture);
		glBindTexture(GL_TEXTURE_2D, _texture);
		glTexImage2D(
		        GL_TEXTURE_2D,
		        0,
		        GL_RGBA,
		        pImage32->w,
		        pImage32->h,
		        0,
		        GL_RGBA,
		        GL_UNSIGNED_BYTE,
		        pImage32->pixels
		);
		glGenerateMipmap(GL_TEXTURE_2D);

		SDL_DestroySurface(pImage32);
	}

	~GTexture()
	{
		glDeleteTextures(1, &_texture);
	}

	GTexture(const GTexture&) = delete;
	GTexture& operator=(const GTexture&) = delete;

	GTexture(GTexture&&) noexcept = default;
	GTexture& operator=(GTexture&&) noexcept = default;

	void Bind(GLenum unitOffset) const noexcept
	{
		glActiveTexture(GL_TEXTURE0 + unitOffset);
		glBindTexture(GL_TEXTURE_2D, _texture);
	}
};

class GApp final
{
	static constexpr auto VertexBufferData{std::to_array<GLfloat>({
	        // front (+Z)
	        +0.5f,
	        +0.5f,
	        +0.5f,
	        1.0f,
	        1.0f, // top-right
	        +0.5f,
	        -0.5f,
	        +0.5f,
	        1.0f,
	        0.0f, // bottom-right
	        -0.5f,
	        -0.5f,
	        +0.5f,
	        0.0f,
	        0.0f, // bottom-left
	        -0.5f,
	        +0.5f,
	        +0.5f,
	        0.0f,
	        1.0f, // top-left

		// back (-Z)
	        -0.5f,
	        +0.5f,
	        -0.5f,
	        1.0f,
	        1.0f,
	        -0.5f,
	        -0.5f,
	        -0.5f,
	        1.0f,
	        0.0f,
	        +0.5f,
	        -0.5f,
	        -0.5f,
	        0.0f,
	        0.0f,
	        +0.5f,
	        +0.5f,
	        -0.5f,
	        0.0f,
	        1.0f,

	        // right
	        +0.5f,
	        +0.5f,
	        -0.5f,
	        1.0f,
	        1.0f,
	        +0.5f,
	        -0.5f,
	        -0.5f,
	        1.0f,
	        0.0f,
	        +0.5f,
	        -0.5f,
	        +0.5f,
	        0.0f,
	        0.0f,
	        +0.5f,
	        +0.5f,
	        +0.5f,
	        0.0f,
	        1.0f,

	        // left
	        -0.5f,
	        +0.5f,
	        +0.5f,
	        1.0f,
	        1.0f,
	        -0.5f,
	        -0.5f,
	        +0.5f,
	        1.0f,
	        0.0f,
	        -0.5f,
	        -0.5f,
	        -0.5f,
	        0.0f,
	        0.0f,
	        -0.5f,
	        +0.5f,
	        -0.5f,
	        0.0f,
	        1.0f,

	        // top
	        -0.5f,
	        +0.5f,
	        -0.5f,
	        1.0f,
	        1.0f,
	        -0.5f,
	        +0.5f,
	        +0.5f,
	        1.0f,
	        0.0f,
	        +0.5f,
	        +0.5f,
	        +0.5f,
	        0.0f,
	        0.0f,
	        +0.5f,
	        +0.5f,
	        -0.5f,
	        0.0f,
	        1.0f,

	        // bottom
	        -0.5f,
	        -0.5f,
	        +0.5f,
	        1.0f,
	        1.0f,
	        -0.5f,
	        -0.5f,
	        -0.5f,
	        1.0f,
	        0.0f,
	        +0.5f,
	        -0.5f,
	        -0.5f,
	        0.0f,
	        0.0f,
	        +0.5f,
	        -0.5f,
	        +0.5f,
	        0.0f,
	        1.0f,
	})};

	static constexpr auto ElementBufferData{std::to_array<GLuint>({
	        // front (+Z)
	        0,
	        3,
	        1,
	        1,
	        3,
	        2,

	        // back (-Z)
	        4,
	        7,
	        5,
	        5,
	        7,
	        6,

	        // right (+X)
	        8,
	        11,
	        9,
	        9,
	        11,
	        10,

	        // left (-X)
	        12,
	        15,
	        13,
	        13,
	        15,
	        14,

	        // top (+Y)
	        16,
	        17,
	        19,
	        17,
	        18,
	        19,

	        // bottom (-Y)
	        20,
	        21,
	        23,
	        21,
	        22,
	        23,
	})};

	static constexpr std::string_view VertexShaderSource{
	        R"(
		#version 410 core
		layout (location = 0) in vec3 InPosition;
		layout (location = 1) in vec2 InUv;
		layout (location = 2) in vec3 InCoordinate; // should be called "InPosition", but anyways
		out vec2 Uv;
		uniform mat4 Model;
		uniform mat4 View;
		uniform mat4 Projection;
		void main()
		{
			mat4 model = Model;
			model[3] = vec4(InCoordinate, 1.0);
			gl_Position = Projection * View * model * vec4(InPosition, 1.0);
			Uv = InUv;
		}
		)"
	};

	static constexpr std::string_view FragmentShaderSource{
	        R"(
		#version 410 core
		out vec4 OutColor;
		in vec2 Uv;
		uniform sampler2D TextureBrick;
		uniform sampler2D TextureGraffiti;
		void main()
		{
			OutColor = mix(texture(TextureBrick, Uv), texture(TextureGraffiti, Uv), 0.5);
		}
		)"
	};

	SDL_Window* _pWindow{nullptr};
	SDL_GLContext _context{nullptr};

	std::optional<GObject> _object{};
	std::optional<GShader> _shader{};
	std::optional<GTexture> _textureBrick{};
	std::optional<GTexture> _textureGraffiti{};

	void Dispose() noexcept
	{
		SDL_GL_DestroyContext(_context);
		SDL_DestroyWindow(_pWindow);
		SDL_Quit();
	}

	template <std::size_t N>
	[[nodiscard]]
	static std::array<glm::vec3, N> GetRandomizedPositions()
	{
		std::array<glm::vec3, N> positions{};
		std::ranges::generate(
		        positions,
		        []()
		{
			static std::random_device randomDevice{};
			static std::mt19937 randomGenerator{randomDevice()};
			static std::uniform_real_distribution<float> xDistribution{-5.0f, 5.0f};
			static std::uniform_real_distribution<float> yDistribution{-3.0f, 3.0f};
			static std::uniform_real_distribution<float> zDistribution{-16.0f, 0.0f};

			const float x{xDistribution(randomGenerator)};
			const float y{yDistribution(randomGenerator)};
			const float z{zDistribution(randomGenerator)};

			return glm::vec3{x, y, z};
		}
		);
		return positions;
	}

	[[nodiscard]]
	static glm::mat4 GetPerspectiveProjection(int width, int height)
	{
		const auto realWidth{static_cast<float>(width)};
		const auto realHeight{static_cast<float>(height)};
		return glm::perspective(glm::radians(45.0f), realWidth / realHeight, 0.1f, 100.0f);
	}

public:
	GApp()
	{
		if (!SDL_Init(SDL_INIT_VIDEO))
			throw std::runtime_error{std::format("SDL_Init - {}", SDL_GetError())};

		SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
		SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

		_pWindow = SDL_CreateWindow("GL", 800, 600, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
		if (!_pWindow)
		{
			SDL_Quit();
			throw std::runtime_error{std::format("SDL_CreateWindow - {}", SDL_GetError())};
		}

		_context = SDL_GL_CreateContext(_pWindow);
		if (!_context)
		{
			SDL_DestroyWindow(_pWindow);
			SDL_Quit();
			throw std::runtime_error{std::format("SDL_GL_CreateContext - {}", SDL_GetError())};
		}

		SDL_GL_MakeCurrent(_pWindow, _context);
		SDL_GL_SetSwapInterval(1);

		if (!gladLoadGL(reinterpret_cast<GLADloadfunc>(SDL_GL_GetProcAddress)))
		{
			SDL_GL_DestroyContext(_context);
			SDL_DestroyWindow(_pWindow);
			SDL_Quit();
			throw std::runtime_error{"gladLoadGL"};
		}

		glEnable(GL_DEPTH_TEST);

		try
		{
			_object.emplace(VertexBufferData, ElementBufferData);
			_shader.emplace(VertexShaderSource.data(), FragmentShaderSource.data());
			_textureBrick.emplace("resources/brick.bmp");
			_textureGraffiti.emplace("resources/graffiti.bmp");
		}
		catch (...)
		{
			Dispose();
			throw;
		}
	}

	~GApp()
	{
		Dispose();
	}

	void Run()
	{
		const std::array cubePositions{GetRandomizedPositions<10>()};
		GLuint positionBuffer{};
		glGenBuffers(1, &positionBuffer);
		glBindBuffer(GL_ARRAY_BUFFER, positionBuffer);
		glBufferData(
		        GL_ARRAY_BUFFER, cubePositions.size() * sizeof(glm::vec3), cubePositions.data(), GL_STATIC_DRAW
		);
		glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), nullptr);
		glEnableVertexAttribArray(2);
		glVertexAttribDivisor(2, 1);

		_shader->Use();
		_shader->Uniform(_shader->GetUniformLocation("TextureBrick"), 0);
		_shader->Uniform(_shader->GetUniformLocation("TextureGraffiti"), 1);

		const GLint mLocation{_shader->GetUniformLocation("Model")};
		const GLint vLocation{_shader->GetUniformLocation("View")};
		const GLint pLocation(_shader->GetUniformLocation("Projection"));

		const glm::mat4 m{glm::rotate(glm::mat4{1.0f}, glm::radians(-60.0f), glm::vec3{1.0f, 0.0f, 0.0f})};
		const glm::mat4 v{glm::translate(glm::mat4{1.0f}, glm::vec3{0.0f, 0.0f, -4.0f})};
		glm::mat4 p{GetPerspectiveProjection(800, 600)};

		bool running{true};
		while (running)
		{
			SDL_Event event;
			while (SDL_PollEvent(&event))
			{
				switch (event.type)
				{
				case SDL_EVENT_QUIT:
					running = false;
					break;
				case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED:
					glViewport(0, 0, event.window.data1, event.window.data2);
					p = GetPerspectiveProjection(event.window.data1, event.window.data2);
					break;
				default:
					break;
				}
			}

			glClearColor(0.5f, 0.5f, 0.5f, 1.0f);
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

			_object->Bind();
			_textureBrick->Bind(0);
			_textureGraffiti->Bind(1);

			_shader->Uniform(vLocation, v);
			_shader->Uniform(pLocation, p);

			const float degree{std::fmodf(static_cast<float>(SDL_GetTicks()) / 1000 * 60, 360.0f)};
			const glm::vec3 normalized{glm::normalize(glm::vec3{0.5f, 1.0f, 1.0f})};
			const glm::mat4 mRotate{glm::rotate(glm::mat4{1.0f}, glm::radians(degree), normalized) * m};

			_shader->Uniform(mLocation, mRotate);
			_object->DrawInstanced(static_cast<GLsizei>(cubePositions.size()));

			SDL_GL_SwapWindow(_pWindow);
		}
	}
};

int main()
{
	try
	{
		GApp app{};
		app.Run();
	}
	catch (const std::exception& e)
	{
		std::println(std::cerr, "[F] exception caught - {}", e.what());
		return 1;
	}
	catch (...)
	{
		std::println(std::cerr, "[F] exception caught");
		return 1;
	}
}
