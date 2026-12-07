#ifndef PASSINFO_HPP
#define PASSINFO_HPP

#define GLFW_INCLUDE_VULKAN
#include "Structs.h"
#include <GLFW/glfw3.h>
#include <array>
#include <cstdint>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <span>

#define PROJECT_ROOT "/home/divyansh/starter/"

#define MAX_FRAMES_IN_FLIGHT 3
#define MAX_SWAPCHAIN_IMAGES 8
#define MAX_DESCRIPTOR_BINDINGS 16
#define MAX_TEXT_CHARS 512

// ---------------------------------------------------------------------------
// Shared context. Every class gets a copy of this (it is just a handful of
// handles) through its creation struct.
// ---------------------------------------------------------------------------
struct VulkanContext {
  VkInstance instance{};
  VkPhysicalDevice physicalDevice{};
  VkDevice device{};
  VkQueue graphicsQueue{};
  VkQueue presentQueue{};
  VkCommandPool commandPool{};
  uint32_t graphicsFamily{0};
  uint32_t presentFamily{0};
};

// ---------------------------------------------------------------------------
// Creation structs
// ---------------------------------------------------------------------------
struct WindowCreateInfo {
  int width{1080};
  int height{720};
  const char *title{"Vulkan"};
  bool resizable{false};
  bool cursorDisabled{true};
  bool forceX11{false};
};

struct EventCreateInfo {
  GLFWwindow *window{nullptr};
};

struct DeviceCreateInfo {
  const char *appName{"Vulkos"};
  GLFWwindow *window{nullptr};
  bool enableValidation{false};
  VkSampleCountFlagBits maxMsaaSamples{VK_SAMPLE_COUNT_2_BIT};
};

struct SwapChainSupportDetails {
  VkSurfaceCapabilitiesKHR capabilities{};
  std::array<VkSurfaceFormatKHR, 32> formats{};
  uint32_t formatCount{0};
  std::array<VkPresentModeKHR, 8> presentModes{};
  uint32_t presentModeCount{0};
};

struct SwapchainCreateInfo {
  VulkanContext vkContext{};
  GLFWwindow *window{nullptr};
  VkSurfaceKHR surface{};
  const SwapChainSupportDetails *support{nullptr};
  VkSampleCountFlagBits msaaSamples{VK_SAMPLE_COUNT_1_BIT};
};

struct BufferCreateInfo {
  VkDeviceSize size{0};
  VkBufferUsageFlags usage{0};
  VkMemoryPropertyFlags properties{0};
  bool persistentMap{false};
};

struct ImageCreateInfo {
  uint32_t width{1};
  uint32_t height{1};
  uint32_t mipLevels{1};
  uint32_t arrayLayers{1};
  VkSampleCountFlagBits samples{VK_SAMPLE_COUNT_1_BIT};
  VkFormat format{VK_FORMAT_R8G8B8A8_SRGB};
  VkImageTiling tiling{VK_IMAGE_TILING_OPTIMAL};
  VkImageUsageFlags usage{0};
  VkMemoryPropertyFlags properties{VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT};
};

struct ImageViewCreateInfo {
  VkImage image{};
  VkImageViewType viewType{VK_IMAGE_VIEW_TYPE_2D};
  VkFormat format{VK_FORMAT_UNDEFINED};
  VkImageAspectFlags aspectMask{VK_IMAGE_ASPECT_COLOR_BIT};
  uint32_t mipLevels{1};
  uint32_t layerCount{1};
  VkComponentMapping components{}; // zero == identity swizzle
};

struct ImageTransitionInfo {
  VkImage image{};
  VkImageAspectFlags aspectMask{VK_IMAGE_ASPECT_COLOR_BIT};
  VkImageLayout oldLayout{VK_IMAGE_LAYOUT_UNDEFINED};
  VkImageLayout newLayout{VK_IMAGE_LAYOUT_UNDEFINED};
  uint32_t mipLevels{1};
  uint32_t layerCount{1};
};

struct TextureCreateInfo {
  VulkanContext vkContext{};

  // layer i is loaded from paths[i]
  // a nullptr entry (or a layer past the end of 'paths') is filled with
  // bright pink so missing textures are easy to spot
  // if 'paths' is empty the texture is blank (zeroed) and you fill it through
  // Texture::getUploadPointer() + Texture::submitUpload()
  std::span<const char *const> paths{};

  uint32_t width{0}; // 0 -> taken from the first valid file in 'paths'
  uint32_t height{0};
  uint32_t layerCount{1};
  bool isArray{false}; // view as sampler2DArray

  VkFormat format{VK_FORMAT_R8G8B8A8_SRGB};
  uint32_t bytesPerPixel{4};
  VkComponentMapping components{};
  VkFilter filter{VK_FILTER_NEAREST};
};

struct MeshCreateInfo {
  VulkanContext vkContext{};
  uint32_t vertexCapacity{0}; // in vertices, 0 -> allocated on first upload
  uint32_t indexCapacity{0};  // in indices
};

struct FontCreateInfo {
  VulkanContext vkContext{};
  FT_Library ft{};
  const char *fontPath{nullptr};
  uint32_t pixelHeight{64};
  VkFilter filter{VK_FILTER_NEAREST};
};

struct DescriptorsCreateInfo {
  VulkanContext vkContext{};
  std::span<const VkDescriptorSetLayoutBinding> bindings{};
};

struct GraphicsPipelineCreateInfo {
  VulkanContext vkContext{};
  VkRenderPass renderPass{};
  VkSampleCountFlagBits msaaSamples{VK_SAMPLE_COUNT_1_BIT};
  VkDescriptorSetLayout descriptorSetLayout{};

  const char *vertShaderPath{nullptr};
  const char *fragShaderPath{nullptr};

  VkVertexInputBindingDescription bindingDescription{};
  std::span<const VkVertexInputAttributeDescription> attributeDescriptions{};

  VkPrimitiveTopology topology{VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
  VkCullModeFlags cullMode{VK_CULL_MODE_BACK_BIT};
  VkFrontFace frontFace{VK_FRONT_FACE_COUNTER_CLOCKWISE};
  bool depthTest{true};
  bool blendEnable{false};

  uint32_t pushConstantSize{0}; // 0 -> no push constants
  VkShaderStageFlags pushConstantStages{VK_SHADER_STAGE_VERTEX_BIT};
};

struct CameraCreateInfo {
  glm::vec3 position{0.f, 0.f, 0.f};
  float yaw{0.f};
  float pitch{0.f};
  float fov{90.f};
  float nearPlane{0.025f};
  float farPlane{1000.f};
  float sensitivity{0.1f};
  float speed{.0054f}; // units per millisecond
};

struct ApplicationCreateInfo {
  const char *processName{"Vulkos"};
  WindowCreateInfo window{};
  bool enableValidation{false};
  VkSampleCountFlagBits maxMsaaSamples{VK_SAMPLE_COUNT_2_BIT};
};

#endif
