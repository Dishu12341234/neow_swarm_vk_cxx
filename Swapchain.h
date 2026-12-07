#pragma once
#include "PassInfo.hpp"

// swapchain + image views + render pass + msaa color / depth resources +
// framebuffers
// TODO: recreation on resize (window is non-resizable for now)
class Swapchain {
private:
  VulkanContext vkContext{};
  GLFWwindow *window{nullptr};
  VkSurfaceKHR surface{};

  VkSwapchainKHR swapChain{};
  std::array<VkImage, MAX_SWAPCHAIN_IMAGES> swapChainImages{};
  std::array<VkImageView, MAX_SWAPCHAIN_IMAGES> swapChainImageViews{};
  std::array<VkFramebuffer, MAX_SWAPCHAIN_IMAGES> swapChainFramebuffers{};
  uint32_t imageCount{0};
  VkFormat swapChainImageFormat{};
  VkExtent2D swapChainExtent{};

  VkRenderPass renderPass{};

  VkSampleCountFlagBits msaaSamples{VK_SAMPLE_COUNT_1_BIT};
  bool useMsaa{false};

  VkImage colorImage{};
  VkDeviceMemory colorImageMemory{};
  VkImageView colorImageView{};

  VkImage depthImage{};
  VkDeviceMemory depthImageMemory{};
  VkImageView depthImageView{};

  VkSurfaceFormatKHR chooseSwapSurfaceFormat(
      const SwapChainSupportDetails &support);
  VkPresentModeKHR chooseSwapPresentMode(const SwapChainSupportDetails &support);
  VkExtent2D chooseSwapExtent(const VkSurfaceCapabilitiesKHR &capabilities);

  void createSwapChain(const SwapChainSupportDetails &support);
  void createImageViews();
  void createRenderPass();
  void createColorResources();
  void createDepthResources();
  void createFramebuffers();

public:
  Swapchain();

  void init(const SwapchainCreateInfo &createInfo);

  VkSwapchainKHR getSwapChain() { return swapChain; }
  VkRenderPass getRenderPass() { return renderPass; }
  VkExtent2D &getExtent() { return swapChainExtent; }
  VkFormat getImageFormat() { return swapChainImageFormat; }
  uint32_t getImageCount() { return imageCount; }
  VkFramebuffer getFramebuffer(uint32_t idx) {
    return swapChainFramebuffers[idx];
  }
  VkSampleCountFlagBits getMsaaSamples() { return msaaSamples; }

  void cleanup();
  ~Swapchain();
};
