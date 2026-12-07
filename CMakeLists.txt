cmake_minimum_required(VERSION 3.16)
project(Vulkos LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20) # std::span, [[unlikely]]
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON) # for clangd

# main.cxx enables validation layers when NDEBUG is not defined
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

find_package(Vulkan REQUIRED)
find_package(glfw3 REQUIRED)
find_package(glm REQUIRED)
find_package(Freetype REQUIRED)

add_executable(vulkos
  main.cxx
  Application.cxx
  Camera.cxx
  Descriptors.cxx
  Device.cxx
  Event.cxx
  Fonts.cxx
  GraphicsPipeline.cxx
  Mesh.cxx
  Swapchain.cxx
  Textures.cxx
  utils.cxx
  Vertex.cxx
  Window.cxx
)

target_include_directories(vulkos PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(vulkos PRIVATE
  Vulkan::Vulkan
  glfw
  glm::glm
  Freetype::Freetype
)

target_compile_options(vulkos PRIVATE -Wall)
