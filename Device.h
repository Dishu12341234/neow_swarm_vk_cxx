#pragma once
#include "PassInfo.hpp"
#include <optional>

// instance, debug messenger, surface, physical + logical device, queues and
// the main command pool
class Device {
private:
  VulkanContext vkContext{};
  VkSurfaceKHR surface{};
  GLFWwindow *window{nullptr};
  VkDebugUtilsMessengerEXT debugMessenger{};

  bool enableValidationLayers{false};
  VkSampleCountFlagBits maxMsaaSamples{VK_SAMPLE_COUNT_1_BIT};
  VkSampleCountFlagBits msaaSamples{VK_SAMPLE_COUNT_1_BIT};

  std::array<const char *, 1> validationLayers = {"VK_LAYER_KHRONOS_validation"};

  struct QueueFamilyIndices {
    std::optional<uint32_t> graphicsFamily;
    std::optional<uint32_t> presentFamily;

    bool isComplete() {
      return graphicsFamily.has_value() && presentFamily.has_value();
    }
  };

  // Static callback (required signature)
  static VKAPI_ATTR VkBool32 VKAPI_CALL
  debugCallback(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
                VkDebugUtilsMessageTypeFlagsEXT messageType,
                const VkDebugUtilsMessengerCallbackDataEXT *pCallbackData,
                void *pUserData);

  static void populateDebugMessengerCreateInfo(
      VkDebugUtilsMessengerCreateInfoEXT &createInfo);

  // Proxy loaders (extension functions aren't auto-loaded)
  static VkResult CreateDebugUtilsMessengerEXT(
      VkInstance instance,
      const VkDebugUtilsMessengerCreateInfoEXT *pCreateInfo,
      const VkAllocationCallbacks *pAllocator,
      VkDebugUtilsMessengerEXT *pDebugMessenger);

  static void
  DestroyDebugUtilsMessengerEXT(VkInstance instance,
                                VkDebugUtilsMessengerEXT debugMessenger,
                                const VkAllocationCallbacks *pAllocator);

  bool checkValidationLayerSupport();
  void createInstance(const DeviceCreateInfo &createInfo);
  void setupDebugMessenger();
  void createSurface();

  void pickPhysicalDevice();
  int rateDeviceSuitablity(VkPhysicalDevice device);
  QueueFamilyIndices findQueueFamilies(VkPhysicalDevice device);
  bool checkDeviceExtensionSupport(VkPhysicalDevice device);
  VkSampleCountFlagBits getMaxUsableSampleCount();

  void createLogicalDevice();
  void createCommandPool();

public:
  Device();

  void init(const DeviceCreateInfo &createInfo);

  SwapChainSupportDetails querySwapChainSupport();

  const VulkanContext &getContext() { return vkContext; }
  VkSurfaceKHR getSurface() { return surface; }
  VkSampleCountFlagBits getMsaaSamples() { return msaaSamples; }

  void cleanup();
  ~Device();
};
