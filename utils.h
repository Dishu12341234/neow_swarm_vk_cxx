#pragma once
#include "PassInfo.hpp"
#include <vector>

namespace utils {

struct Buffer {
  VkBuffer buffer{VK_NULL_HANDLE};
  VkDeviceMemory memory{VK_NULL_HANDLE};
  VkDeviceSize size{0}; // capacity in bytes
  void *mapped{nullptr};
};

uint32_t findMemoryType(const VulkanContext &vkContext, uint32_t typeFilter,
                        VkMemoryPropertyFlags properties);

void createBuffer(const VulkanContext &vkContext,
                  const BufferCreateInfo &createInfo, Buffer &buffer);
void destroyBuffer(const VulkanContext &vkContext, Buffer &buffer);
void copyBuffer(const VulkanContext &vkContext, VkBuffer srcBuffer,
                VkBuffer dstBuffer, VkDeviceSize size);

void createImage(const VulkanContext &vkContext,
                 const ImageCreateInfo &createInfo, VkImage &image,
                 VkDeviceMemory &imageMemory);
VkImageView createImageView(const VulkanContext &vkContext,
                            const ImageViewCreateInfo &createInfo);
void transitionImageLayout(const VulkanContext &vkContext,
                           const ImageTransitionInfo &transitionInfo);
void copyBufferToImage(const VulkanContext &vkContext, VkBuffer buffer,
                       VkImage image, uint32_t width, uint32_t height,
                       uint32_t layerCount);

VkCommandBuffer beginSingleTimeCommands(const VulkanContext &vkContext);
void endSingleTimeCommands(const VulkanContext &vkContext,
                           VkCommandBuffer commandBuffer);

std::vector<char> readFile(const char *filename);

} // namespace utils
