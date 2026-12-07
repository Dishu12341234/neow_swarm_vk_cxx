#include "Device.h"
#include <algorithm>
#include <cstring>
#include <iostream>
#include <stdexcept>

Device::Device() {}

void Device::init(const DeviceCreateInfo &createInfo) {
  this->window = createInfo.window;
  this->enableValidationLayers = createInfo.enableValidation;
  this->maxMsaaSamples = createInfo.maxMsaaSamples;

  createInstance(createInfo);
  setupDebugMessenger();
  createSurface();
  pickPhysicalDevice();
  createLogicalDevice();
  createCommandPool();
}

void Device::createInstance(const DeviceCreateInfo &createInfo) {
  std::cout << "Creating Vulkan Instance..." << std::endl;
  if (enableValidationLayers && !checkValidationLayerSupport()) {
    throw std::runtime_error("Validation layers requested, but not available");
  }

  // --- Application info ---
  VkApplicationInfo appInfo{};
  appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
  appInfo.pApplicationName = createInfo.appName;
  appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
  appInfo.pEngineName = "No Engine";
  appInfo.engineVersion = VK_MAKE_VERSION(1, 0, 0);
  appInfo.apiVersion = VK_API_VERSION_1_3; // Use 1.1 for MoltenVK

  // --- Required extensions ---
  std::array<const char *, 16> extensions{};
  uint32_t extensionCount = 0;

  uint32_t glfwExtensionCount = 0;
  const char **glfwExtensions =
      glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
  for (uint32_t i = 0; i < glfwExtensionCount; i++)
    extensions[extensionCount++] = glfwExtensions[i];

  VkInstanceCreateInfo instanceInfo{};
  instanceInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
  instanceInfo.pApplicationInfo = &appInfo;

#ifdef __APPLE__
  extensions[extensionCount++] = VK_KHR_PORTABILITY_ENUMERATION_EXTENSION_NAME;
  instanceInfo.flags |= VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
#endif

  if (enableValidationLayers)
    extensions[extensionCount++] = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;

  instanceInfo.enabledExtensionCount = extensionCount;
  instanceInfo.ppEnabledExtensionNames = extensions.data();

  // --- Validation layers ---
  VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo{};
  if (enableValidationLayers) {
    instanceInfo.enabledLayerCount =
        static_cast<uint32_t>(validationLayers.size());
    instanceInfo.ppEnabledLayerNames = validationLayers.data();

    populateDebugMessengerCreateInfo(debugCreateInfo);
    instanceInfo.pNext =
        &debugCreateInfo; // catches errors during instance create/destroy
  }

  if (vkCreateInstance(&instanceInfo, nullptr, &vkContext.instance) !=
      VK_SUCCESS) {
    throw std::runtime_error("failed to create instance!");
  }
}

// finding if VL_LAYERS_KHRONOS_validation is there or not
bool Device::checkValidationLayerSupport() {
  std::array<VkLayerProperties, 64> availableLayers{};
  uint32_t layerCount = static_cast<uint32_t>(availableLayers.size());
  vkEnumerateInstanceLayerProperties(&layerCount, availableLayers.data());

  for (const char *layerName : validationLayers) {
    bool layerFound = false;

    for (uint32_t i = 0; i < layerCount; i++) {
      if (strcmp(layerName, availableLayers[i].layerName) == 0) {
        layerFound = true;
        break;
      }
    }

    if (!layerFound) {
      return false;
    }
  }

  return true;
}

void Device::createSurface() {
  std::cout << "Creating window surface..." << std::endl;
  if (glfwCreateWindowSurface(vkContext.instance, window, nullptr, &surface) !=
      VK_SUCCESS) {
    throw std::runtime_error("Failed to create Window surface");
  }
}

void Device::pickPhysicalDevice() {
  std::cout << "Picking Physical Device..." << std::endl;

  uint32_t deviceCount = 0;
  vkEnumeratePhysicalDevices(vkContext.instance, &deviceCount, nullptr);

  if (deviceCount == 0) {
    throw std::runtime_error("failed to find GPUs that support Vulkan");
  }

  std::array<VkPhysicalDevice, 16> devices{};
  deviceCount = std::min<uint32_t>(deviceCount, devices.size());
  vkEnumeratePhysicalDevices(vkContext.instance, &deviceCount, devices.data());

  int bestScore = 0;
  for (uint32_t i = 0; i < deviceCount; i++) {
    int score = rateDeviceSuitablity(devices[i]);
    std::cout << "Score: " << score << std::endl;

    if (score > bestScore) {
      bestScore = score;
      vkContext.physicalDevice = devices[i];
    }
  }

  if (bestScore <= 0) {
    throw std::runtime_error("Failed to find a suitable GPU");
  }

  QueueFamilyIndices indices = findQueueFamilies(vkContext.physicalDevice);
  vkContext.graphicsFamily = indices.graphicsFamily.value();
  vkContext.presentFamily = indices.presentFamily.value();

  msaaSamples = getMaxUsableSampleCount();
}

// returns 0 if the device can't be used at all
int Device::rateDeviceSuitablity(VkPhysicalDevice device) {
  VkPhysicalDeviceProperties props;
  VkPhysicalDeviceFeatures feats;
  vkGetPhysicalDeviceProperties(device, &props);
  vkGetPhysicalDeviceFeatures(device, &feats);

  std::cout << "Device: " << props.deviceName << std::endl;

  if (!findQueueFamilies(device).isComplete())
    return 0;

  if (!checkDeviceExtensionSupport(device))
    return 0;

  // swapchain must have at least one format and one present mode
  uint32_t formatCount = 0;
  uint32_t presentModeCount = 0;
  vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, nullptr);
  vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentModeCount,
                                            nullptr);
  if (formatCount == 0 || presentModeCount == 0)
    return 0;

  int score = 0;

  // Prefer discrete or integrated GPU
  if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
    score += 20000;
  else if (props.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU)
    score += 5000;

  // Bigger textures = better
  score += props.limits.maxImageDimension2D;

  // Useful features
  if (feats.samplerAnisotropy)
    score += 1000;

  return score;
}

// Queue -> a line in which a set of commands needs to be executed
// there maybe multiple types of queues(Graphics, Computem, ...)
// Queue Family -> Conatains multiple queues for the GPU(Note: A queue family
// must be homogenous)
Device::QueueFamilyIndices Device::findQueueFamilies(VkPhysicalDevice device) {
  QueueFamilyIndices indices;

  std::array<VkQueueFamilyProperties, 16> queueFamilies{};
  uint32_t queueFamilyCount = static_cast<uint32_t>(queueFamilies.size());
  vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount,
                                           queueFamilies.data());

  for (uint32_t i = 0; i < queueFamilyCount; i++) {
    if (queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)
      indices.graphicsFamily = i;

    VkBool32 presentSupport = false;
    vkGetPhysicalDeviceSurfaceSupportKHR(device, i, surface, &presentSupport);
    if (presentSupport)
      indices.presentFamily = i;

    if (indices.isComplete())
      break;
  }
  // NOTE: some GPU supports different graphics and presentation queues

  return indices;
}

bool Device::checkDeviceExtensionSupport(VkPhysicalDevice device) {
  std::array<VkExtensionProperties, 512> availableExtensions{};
  uint32_t extensionCount = static_cast<uint32_t>(availableExtensions.size());
  vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount,
                                       availableExtensions.data());

  for (uint32_t i = 0; i < extensionCount; i++) {
    if (strcmp(availableExtensions[i].extensionName,
               VK_KHR_SWAPCHAIN_EXTENSION_NAME) == 0)
      return true;
  }

  return false;
}

VkSampleCountFlagBits Device::getMaxUsableSampleCount() {
  VkPhysicalDeviceProperties physicalDeviceProperties;
  vkGetPhysicalDeviceProperties(vkContext.physicalDevice,
                                &physicalDeviceProperties);

  VkSampleCountFlags counts =
      physicalDeviceProperties.limits.framebufferColorSampleCounts &
      physicalDeviceProperties.limits.framebufferDepthSampleCounts;

  // walk down from the cap (see DeviceCreateInfo::maxMsaaSamples)
  const VkSampleCountFlagBits candidates[] = {
      VK_SAMPLE_COUNT_64_BIT, VK_SAMPLE_COUNT_32_BIT, VK_SAMPLE_COUNT_16_BIT,
      VK_SAMPLE_COUNT_8_BIT,  VK_SAMPLE_COUNT_4_BIT,  VK_SAMPLE_COUNT_2_BIT};

  for (VkSampleCountFlagBits candidate : candidates) {
    if (candidate <= maxMsaaSamples && (counts & candidate))
      return candidate;
  }

  return VK_SAMPLE_COUNT_1_BIT;
}

// Logical device -> A brige between the program and the GPU
void Device::createLogicalDevice() {
  std::cout << "Creating Logical Device..." << std::endl;

  // right now only creating a single queue per family(can create muliple)
  float queuePriority = 1.f;
  std::array<VkDeviceQueueCreateInfo, 2> queueCreateInfos{};
  uint32_t queueCreateInfoCount = 0;

  const uint32_t families[2] = {vkContext.graphicsFamily,
                                vkContext.presentFamily};
  for (uint32_t i = 0; i < 2; i++) {
    if (i == 1 && families[1] == families[0])
      break;

    queueCreateInfos[queueCreateInfoCount].sType =
        VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queueCreateInfos[queueCreateInfoCount].queueFamilyIndex = families[i];
    queueCreateInfos[queueCreateInfoCount].queueCount = 1;
    queueCreateInfos[queueCreateInfoCount].pQueuePriorities = &queuePriority;
    queueCreateInfoCount++;
  }

  // ---- Specifing which feature we wanna use ----
  VkPhysicalDeviceFeatures supportedFeatures{};
  vkGetPhysicalDeviceFeatures(vkContext.physicalDevice, &supportedFeatures);

  VkPhysicalDeviceFeatures deviceFeatures{};
  deviceFeatures.samplerAnisotropy = supportedFeatures.samplerAnisotropy;

  std::array<const char *, 2> deviceExtensions{};
  uint32_t deviceExtensionCount = 0;
  deviceExtensions[deviceExtensionCount++] = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
#ifdef __APPLE__
  deviceExtensions[deviceExtensionCount++] = "VK_KHR_portability_subset";
#endif

  VkDeviceCreateInfo createInfo{};
  createInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
  createInfo.queueCreateInfoCount = queueCreateInfoCount;
  createInfo.pQueueCreateInfos = queueCreateInfos.data();
  createInfo.pEnabledFeatures = &deviceFeatures;
  createInfo.enabledExtensionCount = deviceExtensionCount;
  createInfo.ppEnabledExtensionNames = deviceExtensions.data();

  if (vkCreateDevice(vkContext.physicalDevice, &createInfo, nullptr,
                     &vkContext.device) != VK_SUCCESS) {
    throw std::runtime_error("Faild to create logical device");
  }

  // ---- retrive the queues ----
  vkGetDeviceQueue(vkContext.device, vkContext.graphicsFamily, 0,
                   &vkContext.graphicsQueue);
  vkGetDeviceQueue(vkContext.device, vkContext.presentFamily, 0,
                   &vkContext.presentQueue);
}

// Allocator for command buffers
void Device::createCommandPool() {
  std::cout << "Creating Command Pool..." << std::endl;

  VkCommandPoolCreateInfo poolInfo{};
  poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
  poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
  poolInfo.queueFamilyIndex = vkContext.graphicsFamily;

  if (vkCreateCommandPool(vkContext.device, &poolInfo, nullptr,
                          &vkContext.commandPool) != VK_SUCCESS) {
    throw std::runtime_error("failed to create command pool");
  }
}

// This function asks the GPU about the capablities of the SwapChain
SwapChainSupportDetails Device::querySwapChainSupport() {
  SwapChainSupportDetails details;

  vkGetPhysicalDeviceSurfaceCapabilitiesKHR(vkContext.physicalDevice, surface,
                                            &details.capabilities);

  details.formatCount = static_cast<uint32_t>(details.formats.size());
  vkGetPhysicalDeviceSurfaceFormatsKHR(vkContext.physicalDevice, surface,
                                       &details.formatCount,
                                       details.formats.data());

  details.presentModeCount = static_cast<uint32_t>(details.presentModes.size());
  vkGetPhysicalDeviceSurfacePresentModesKHR(vkContext.physicalDevice, surface,
                                            &details.presentModeCount,
                                            details.presentModes.data());

  return details;
}

// -----------------------------------------------------------------------
// Debug messenger
// -----------------------------------------------------------------------
VkResult Device::CreateDebugUtilsMessengerEXT(
    VkInstance instance, const VkDebugUtilsMessengerCreateInfoEXT *pCreateInfo,
    const VkAllocationCallbacks *pAllocator,
    VkDebugUtilsMessengerEXT *pDebugMessenger) {
  auto func = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
      instance, "vkCreateDebugUtilsMessengerEXT");

  if (func != nullptr)
    return func(instance, pCreateInfo, pAllocator, pDebugMessenger);

  return VK_ERROR_EXTENSION_NOT_PRESENT;
}

void Device::DestroyDebugUtilsMessengerEXT(
    VkInstance instance, VkDebugUtilsMessengerEXT debugMessenger,
    const VkAllocationCallbacks *pAllocator) {
  auto func = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
      instance, "vkDestroyDebugUtilsMessengerEXT");

  if (func != nullptr)
    func(instance, debugMessenger, pAllocator);
}

void Device::populateDebugMessengerCreateInfo(
    VkDebugUtilsMessengerCreateInfoEXT &createInfo) {
  createInfo = {};
  createInfo.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;

  // add VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT here if you want spam
  createInfo.messageSeverity =
      VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | // likely bugs
      VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;    // violations / crashes

  createInfo.messageType =
      VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |    // unrelated to spec
      VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | // spec violations
      VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT; // non-optimal usage

  createInfo.pfnUserCallback = debugCallback;
  createInfo.pUserData = nullptr;
}

VKAPI_ATTR VkBool32 VKAPI_CALL Device::debugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
    VkDebugUtilsMessageTypeFlagsEXT messageType,
    const VkDebugUtilsMessengerCallbackDataEXT *pCallbackData,
    void * /*pUserData*/) {
  const char *severity = "VERBOSE";
  if (messageSeverity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT)
    severity = "ERROR  ";
  else if (messageSeverity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT)
    severity = "WARNING";
  else if (messageSeverity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT)
    severity = "INFO   ";

  const char *type = "GENERAL   ";
  if (messageType & VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT)
    type = "VALIDATION";
  else if (messageType & VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT)
    type = "PERF      ";

  std::cerr << "\n[VK " << severity << "][" << type << "] "
            << pCallbackData->pMessage << "\n";

  return VK_FALSE;
}

void Device::setupDebugMessenger() {
  if (!enableValidationLayers)
    return;

  VkDebugUtilsMessengerCreateInfoEXT createInfo{};
  populateDebugMessengerCreateInfo(createInfo);

  if (CreateDebugUtilsMessengerEXT(vkContext.instance, &createInfo, nullptr,
                                   &debugMessenger) != VK_SUCCESS)
    throw std::runtime_error("Failed to set up debug messenger!");
}

void Device::cleanup() {
  vkDestroyCommandPool(vkContext.device, vkContext.commandPool, nullptr);
  vkDestroyDevice(vkContext.device, nullptr);
  vkDestroySurfaceKHR(vkContext.instance, surface, nullptr);

  if (enableValidationLayers && debugMessenger != VK_NULL_HANDLE)
    DestroyDebugUtilsMessengerEXT(vkContext.instance, debugMessenger, nullptr);

  vkDestroyInstance(vkContext.instance, nullptr);
}

Device::~Device() {}
