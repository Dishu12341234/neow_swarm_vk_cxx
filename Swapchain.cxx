#include "Swapchain.h"
#include "utils.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <stdexcept>

Swapchain::Swapchain() {}

void Swapchain::init(const SwapchainCreateInfo &createInfo) {
  this->vkContext = createInfo.vkContext;
  this->window = createInfo.window;
  this->surface = createInfo.surface;
  this->msaaSamples = createInfo.msaaSamples;
  this->useMsaa = msaaSamples != VK_SAMPLE_COUNT_1_BIT;

  createSwapChain(*createInfo.support);
  createImageViews();
  createRenderPass();
  if (useMsaa)
    createColorResources();
  createDepthResources();
  createFramebuffers();
}

// A swap suface define how pixels are stored(RGB vs BRGA or linear vs sRGB)
VkSurfaceFormatKHR
Swapchain::chooseSwapSurfaceFormat(const SwapChainSupportDetails &support) {
  for (uint32_t i = 0; i < support.formatCount; i++) {
    if (support.formats[i].format == VK_FORMAT_B8G8R8A8_SRGB &&
        support.formats[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
      return support.formats[i];
    }
  }

  return support.formats[0];
}

// this specifies how to presnet the images to the screen (vsync or mailbox or
// normal)
VkPresentModeKHR
Swapchain::chooseSwapPresentMode(const SwapChainSupportDetails &support) {
  for (uint32_t i = 0; i < support.presentModeCount; i++) {
    if (support.presentModes[i] == VK_PRESENT_MODE_MAILBOX_KHR) {
      return support.presentModes[i];
    }
  }

  return VK_PRESENT_MODE_FIFO_KHR; // always available
}

// Extent defines the resolution of the image
// MacOS has a fixed extent while other windowing systems have a varible extent
// which is clamped to the window bounds also High-DPI displays like Apple
// Liquid Retina displays have to be configure in a sepreate way
VkExtent2D Swapchain::chooseSwapExtent(const VkSurfaceCapabilitiesKHR &capabilities) {
#ifdef __APPLE__
  // MoltenVK on macOS (Retina-safe)
  int width, height;
  glfwGetFramebufferSize(window, &width, &height);

  return {static_cast<uint32_t>(width), static_cast<uint32_t>(height)};
#else
  if (capabilities.currentExtent.width !=
      std::numeric_limits<uint32_t>::max()) {
    return capabilities.currentExtent;
  }

  // The surface does not have a fixed size and you must create it by yourself
  int width, height;
  glfwGetFramebufferSize(window, &width, &height);

  VkExtent2D actualExtent = {static_cast<uint32_t>(width),
                             static_cast<uint32_t>(height)};

  actualExtent.width =
      std::clamp(actualExtent.width, capabilities.minImageExtent.width,
                 capabilities.maxImageExtent.width);
  actualExtent.height =
      std::clamp(actualExtent.height, capabilities.minImageExtent.height,
                 capabilities.maxImageExtent.height);

  return actualExtent;
#endif
}

// In a swapchain we only use color images as that is all the is need to simply
// draw on the screen Depth buffers and other stuff is handled in other places
void Swapchain::createSwapChain(const SwapChainSupportDetails &support) {
  std::cout << "Creating Swap Chain..." << std::endl;

  VkSurfaceFormatKHR surfaceFormat = chooseSwapSurfaceFormat(support);
  VkPresentModeKHR presentMode = chooseSwapPresentMode(support);
  VkExtent2D extent = chooseSwapExtent(support.capabilities);

  swapChainImageFormat = surfaceFormat.format;
  swapChainExtent = extent;

  // add one to allow triple buffering
  uint32_t desiredImageCount = support.capabilities.minImageCount + 1;

  // 0 is a special number meaning that there is not upper limit
  if (support.capabilities.maxImageCount > 0 &&
      desiredImageCount > support.capabilities.maxImageCount) {
    desiredImageCount = support.capabilities.maxImageCount;
  }
  desiredImageCount = std::min<uint32_t>(desiredImageCount, MAX_SWAPCHAIN_IMAGES);

  VkSwapchainCreateInfoKHR createInfo{};
  createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
  createInfo.surface = surface;

  // ---- Image settings ----
  createInfo.minImageCount = desiredImageCount;
  createInfo.imageFormat = surfaceFormat.format;
  createInfo.imageColorSpace = surfaceFormat.colorSpace;
  createInfo.imageExtent = extent;
  createInfo.imageArrayLayers = 1;
  createInfo.imageUsage =
      VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT; // for post VFX use
                                           // VK_IMAGE_USAGE_TRANSFER_DST_BIT

  // If not same then use concurrent which means that we dont have to worry
  // about the manual ownership If same then use exclusive which is faster
  uint32_t queueFamilyIndices[] = {vkContext.graphicsFamily,
                                   vkContext.presentFamily};
  if (vkContext.graphicsFamily != vkContext.presentFamily) {
    createInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
    createInfo.queueFamilyIndexCount = 2;
    createInfo.pQueueFamilyIndices = queueFamilyIndices;
  } else {
    createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    createInfo.queueFamilyIndexCount = 0;     // Optional
    createInfo.pQueueFamilyIndices = nullptr; // Optional
  }

  // We just use what the windowing system provides
  createInfo.preTransform = support.capabilities.currentTransform;
  createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;

  createInfo.presentMode = presentMode;
  createInfo.clipped = VK_TRUE; // don't care about the pixels not on screen
  createInfo.oldSwapchain = VK_NULL_HANDLE; // later stuff

  if (vkCreateSwapchainKHR(vkContext.device, &createInfo, nullptr,
                           &swapChain) != VK_SUCCESS) {
    throw std::runtime_error("failed to create swap chain!");
  }

  // ---- Retrive the images ----
  imageCount = MAX_SWAPCHAIN_IMAGES;
  vkGetSwapchainImagesKHR(vkContext.device, swapChain, &imageCount,
                          swapChainImages.data());
}

// Images views: VkImage is just raw memory. Image views provide the GPU with
// all the neseccary context and information to present the data correctly
void Swapchain::createImageViews() {
  std::cout << "Creating Image Views..." << std::endl;

  for (uint32_t i = 0; i < imageCount; i++) {
    ImageViewCreateInfo viewInfo{};
    viewInfo.image = swapChainImages[i];
    viewInfo.format = swapChainImageFormat;
    viewInfo.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;

    swapChainImageViews[i] = utils::createImageView(vkContext, viewInfo);
  }
}

// Render pass
// It tells vulkan what attachment to use
// How to use
// Layout transitions
//
// attachment layout:
//   0 -> color (msaa target when msaa is on, the swapchain image otherwise)
//   1 -> depth
//   2 -> resolve into the swapchain image (only when msaa is on)
void Swapchain::createRenderPass() {
  std::cout << "Creating Render Pass..." << std::endl;

  VkAttachmentDescription colorAttachment{};
  colorAttachment.format = swapChainImageFormat;
  colorAttachment.samples = msaaSamples;
  colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
  colorAttachment.storeOp =
      useMsaa ? VK_ATTACHMENT_STORE_OP_DONT_CARE : VK_ATTACHMENT_STORE_OP_STORE;
  colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
  colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
  colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  colorAttachment.finalLayout = useMsaa
                                    ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
                                    : VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

  VkAttachmentReference colorAttachmentRef{};
  colorAttachmentRef.attachment = 0;
  colorAttachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

  VkAttachmentDescription depthAttachment{};
  depthAttachment.format = VK_FORMAT_D32_SFLOAT;
  depthAttachment.samples = msaaSamples;
  depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
  depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
  depthAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
  depthAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
  depthAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  depthAttachment.finalLayout =
      VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

  VkAttachmentReference depthAttachmentRef{};
  depthAttachmentRef.attachment = 1;
  depthAttachmentRef.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

  VkAttachmentDescription colorAttachmentResolve{};
  colorAttachmentResolve.format = swapChainImageFormat;
  colorAttachmentResolve.samples = VK_SAMPLE_COUNT_1_BIT;
  colorAttachmentResolve.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
  colorAttachmentResolve.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
  colorAttachmentResolve.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
  colorAttachmentResolve.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
  colorAttachmentResolve.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  colorAttachmentResolve.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

  VkAttachmentReference colorAttachmentResolveRef{};
  colorAttachmentResolveRef.attachment = 2;
  colorAttachmentResolveRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

  VkSubpassDescription subpass{};
  subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
  subpass.colorAttachmentCount = 1;
  subpass.pColorAttachments = &colorAttachmentRef;
  subpass.pDepthStencilAttachment = &depthAttachmentRef;
  subpass.pResolveAttachments = useMsaa ? &colorAttachmentResolveRef : nullptr;

  std::array<VkAttachmentDescription, 3> attachments = {
      colorAttachment, depthAttachment, colorAttachmentResolve};

  VkSubpassDependency dependency{};
  dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
  dependency.dstSubpass = 0;
  dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                            VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
  dependency.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
                             VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
  dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                            VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
  dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
                             VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

  VkRenderPassCreateInfo renderPassInfo{};
  renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
  renderPassInfo.attachmentCount = useMsaa ? 3 : 2;
  renderPassInfo.pAttachments = attachments.data();
  renderPassInfo.subpassCount = 1;
  renderPassInfo.pSubpasses = &subpass;
  renderPassInfo.dependencyCount = 1;
  renderPassInfo.pDependencies = &dependency;

  if (vkCreateRenderPass(vkContext.device, &renderPassInfo, nullptr,
                         &renderPass) != VK_SUCCESS) {
    throw std::runtime_error("failed to create render pass!");
  }
}

void Swapchain::createColorResources() {
  ImageCreateInfo imageInfo{};
  imageInfo.width = swapChainExtent.width;
  imageInfo.height = swapChainExtent.height;
  imageInfo.samples = msaaSamples;
  imageInfo.format = swapChainImageFormat;
  imageInfo.usage =
      VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
  utils::createImage(vkContext, imageInfo, colorImage, colorImageMemory);

  ImageViewCreateInfo viewInfo{};
  viewInfo.image = colorImage;
  viewInfo.format = swapChainImageFormat;
  viewInfo.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
  colorImageView = utils::createImageView(vkContext, viewInfo);
}

void Swapchain::createDepthResources() {
  std::cout << "Creating Depth Resources..." << std::endl;

  ImageCreateInfo imageInfo{};
  imageInfo.width = swapChainExtent.width;
  imageInfo.height = swapChainExtent.height;
  imageInfo.samples = msaaSamples;
  imageInfo.format = VK_FORMAT_D32_SFLOAT;
  imageInfo.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
  utils::createImage(vkContext, imageInfo, depthImage, depthImageMemory);

  ImageViewCreateInfo viewInfo{};
  viewInfo.image = depthImage;
  viewInfo.format = VK_FORMAT_D32_SFLOAT;
  viewInfo.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
  depthImageView = utils::createImageView(vkContext, viewInfo);
}

// ----creating framebuffers----
void Swapchain::createFramebuffers() {
  std::cout << "Creating Framebuffers..." << std::endl;

  for (uint32_t i = 0; i < imageCount; i++) {
    std::array<VkImageView, 3> attachments{};
    uint32_t attachmentCount = 0;

    if (useMsaa) {
      attachments = {colorImageView, depthImageView, swapChainImageViews[i]};
      attachmentCount = 3;
    } else {
      attachments = {swapChainImageViews[i], depthImageView, VK_NULL_HANDLE};
      attachmentCount = 2;
    }

    VkFramebufferCreateInfo framebufferInfo{};
    framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    framebufferInfo.renderPass = renderPass;
    framebufferInfo.attachmentCount = attachmentCount;
    framebufferInfo.pAttachments = attachments.data();
    framebufferInfo.width = swapChainExtent.width;
    framebufferInfo.height = swapChainExtent.height;
    framebufferInfo.layers = 1;

    if (vkCreateFramebuffer(vkContext.device, &framebufferInfo, nullptr,
                            &swapChainFramebuffers[i]) != VK_SUCCESS) {
      throw std::runtime_error("failed to create framebuffer");
    }
  }
}

void Swapchain::cleanup() {
  for (uint32_t i = 0; i < imageCount; i++) {
    vkDestroyFramebuffer(vkContext.device, swapChainFramebuffers[i], nullptr);
  }

  vkDestroyRenderPass(vkContext.device, renderPass, nullptr);

  if (useMsaa) {
    vkDestroyImageView(vkContext.device, colorImageView, nullptr);
    vkDestroyImage(vkContext.device, colorImage, nullptr);
    vkFreeMemory(vkContext.device, colorImageMemory, nullptr);
  }

  vkDestroyImageView(vkContext.device, depthImageView, nullptr);
  vkDestroyImage(vkContext.device, depthImage, nullptr);
  vkFreeMemory(vkContext.device, depthImageMemory, nullptr);

  for (uint32_t i = 0; i < imageCount; i++) {
    vkDestroyImageView(vkContext.device, swapChainImageViews[i], nullptr);
  }

  vkDestroySwapchainKHR(vkContext.device, swapChain, nullptr);
}

Swapchain::~Swapchain() {}
