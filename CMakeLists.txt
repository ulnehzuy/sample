cmake_minimum_required(VERSION 4.0)

project(sample CXX)

set(CMAKE_CXX_EXTENSIONS OFF)

find_package(SDL3 REQUIRED CONFIG)

find_package(OpenGL REQUIRED)
find_package(Vulkan REQUIRED)

function(sample_add name dependency)
	add_executable(${name} src/${name}.cpp)

	target_compile_features(${name} PRIVATE cxx_std_23)
	target_include_directories(${name} PRIVATE src)
	target_link_libraries(${name} PRIVATE
		SDL3::SDL3
		${dependency}
	)
endfunction()

# OpenGL::OpenGL does not exist, somehow
sample_add(gl1 OpenGL::GL)
sample_add(gl2 OpenGL::GL)
sample_add(gl3 OpenGL::GL)
sample_add(gl4 OpenGL::GL)
sample_add(gl5 OpenGL::GL)
sample_add(gl6 OpenGL::GL)
sample_add(gl7 OpenGL::GL)
sample_add(gl8 OpenGL::GL)
sample_add(gl9 OpenGL::GL)

sample_add(vk2026 Vulkan::Headers)

# TODO: this sample is yet to be finished
set_target_properties(vk2026 PROPERTIES
	EXCLUDE_FROM_ALL ON
)
