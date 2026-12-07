#include "utils.h"
#include <fstream>
#include <iostream>
#include <stdexcept>

uint32_t utils::findMemoryType(const VulkanContext &vkContext,
                               uint32_t typeFilter,
                               VkMemoryPropertyFlags properties) {
  VkPhysicalDeviceMemoryProperties memProperties;
  vkGetPhysicalDeviceMemoryProperties(vkContext.physicalDevice, &memProperties);

  for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
    if ((typeFilter & (1 << i)) && (memProperties.memoryTypes[i].propertyFlags &
                                    properties) == properties) {
      return i;
    }
  }

  throw std::runtime_error("failed to find suitable memory type!");
}

void utils::createBuffer(const VulkanContext &vkContext,
                         const BufferCreateInfo &createInfo, Buffer &buffer) {
  VkBufferCreateInfo bufferInfo{};
  bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
  bufferInfo.size = createInfo.size;
  bufferInfo.usage = createInfo.usage;
  bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

  if (vkCreateBuffer(vkContext.device, &bufferInfo, nullptr, &buffer.buffer) !=
      VK_SUCCESS) {
    throw std::runtime_error("failed to create buffer!");
  }

  VkMemoryRequirements memRequirements;
  vkGetBufferMemoryRequirements(vkContext.device, buffer.buffer,
                                &memRequirements);

  VkMemoryAllocateInfo allocInfo{};
  allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
  allocInfo.allocationSize = memRequirements.size;
  allocInfo.memoryTypeIndex = findMemoryType(
      vkContext, memRequirements.memoryTypeBits, createInfo.properties);

  if (vkAllocateMemory(vkContext.device, &allocInfo, nullptr, &buffer.memory) !=
      VK_SUCCESS) {
    throw std::runtime_error("failed to allocate buffer memory!");
  }

  vkBindBufferMemory(vkContext.device, buffer.buffer, buffer.memory, 0);

  buffer.size = createInfo.size;
  buffer.mapped = nullptr;

  if (createInfo.persistentMap) {
    vkMapMemory(vkContext.device, buffer.memory, 0, createInfo.size, 0,
                &buffer.mapped);
  }
}

void utils::destroyBuffer(const VulkanContext &vkContext, Buffer &buffer) {
  if (buffer.mapped != nullptr)
    vkUnmapMemory(vkContext.device, buffer.memory);

  if (buffer.buffer != VK_NULL_HANDLE)
    vkDestroyBuffer(vkContext.device, buffer.buffer, nullptr);

  if (buffer.memory != VK_NULL_HANDLE)
    vkFreeMemory(vkContext.device, buffer.memory, nullptr);

  buffer = {};
}

VkCommandBuffer utils::beginSingleTimeCommands(const VulkanContext &vkContext) {
  VkCommandBufferAllocateInfo allocInfo{};
  allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
  allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
  allocInfo.commandPool = vkContext.commandPool;
  allocInfo.commandBufferCount = 1;

  VkCommandBuffer commandBuffer;
  vkAllocateCommandBuffers(vkContext.device, &allocInfo, &commandBuffer);

  VkCommandBufferBeginInfo beginInfo{};
  beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
  beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

  vkBeginCommandBuffer(commandBuffer, &beginInfo);

  return commandBuffer;
}

void utils::endSingleTimeCommands(const VulkanContext &vkContext,
                                  VkCommandBuffer commandBuffer) {
  vkEndCommandBuffer(commandBuffer);

  VkSubmitInfo submitInfo{};
  submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
  submitInfo.commandBufferCount = 1;
  submitInfo.pCommandBuffers = &commandBuffer;

  vkQueueSubmit(vkContext.graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE);
  vkQueueWaitIdle(vkContext.graphicsQueue);

  vkFreeCommandBuffers(vkContext.device, vkContext.commandPool, 1,
                       &commandBuffer);
}

void utils::copyBuffer(const VulkanContext &vkContext, VkBuffer srcBuffer,
                       VkBuffer dstBuffer, VkDeviceSize size) {
  VkCommandBuffer commandBuffer = beginSingleTimeCommands(vkContext);

  VkBufferCopy copyRegion{};
  copyRegion.size = size;
  vkCmdCopyBuffer(commandBuffer, srcBuffer, dstBuffer, 1, &copyRegion);

  endSingleTimeCommands(vkContext, commandBuffer);
}

void utils::createImage(const VulkanContext &vkContext,
                        const ImageCreateInfo &createInfo, VkImage &image,
                        VkDeviceMemory &imageMemory) {
  VkImageCreateInfo imageInfo{};
  imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
  imageInfo.imageType = VK_IMAGE_TYPE_2D;
  imageInfo.extent = {createInfo.width, createInfo.height, 1};
  imageInfo.mipLevels = createInfo.mipLevels;
  imageInfo.arrayLayers = createInfo.arrayLayers;
  imageInfo.format = createInfo.format;
  imageInfo.tiling = createInfo.tiling;
  imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  imageInfo.usage = createInfo.usage;
  imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
  imageInfo.samples = createInfo.samples;

  if (vkCreateImage(vkContext.device, &imageInfo, nullptr, &image) !=
      VK_SUCCESS) {
    throw std::runtime_error("failed to create image");
  }

  VkMemoryRequirements memRequirements;
  vkGetImageMemoryRequirements(vkContext.device, image, &memRequirements);

  VkMemoryAllocateInfo allocInfo{};
  allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
  allocInfo.allocationSize = memRequirements.size;
  allocInfo.memoryTypeIndex = findMemoryType(
      vkContext, memRequirements.memoryTypeBits, createInfo.properties);

  if (vkAllocateMemory(vkContext.device, &allocInfo, nullptr, &imageMemory) !=
      VK_SUCCESS) {
    throw std::runtime_error("Failed to allocate image memory");
  }

  vkBindImageMemory(vkContext.device, image, imageMemory, 0);
}

VkImageView utils::createImageView(const VulkanContext &vkContext,
                                   const ImageViewCreateInfo &createInfo) {
  VkImageViewCreateInfo viewInfo{};
  viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
  viewInfo.image = createInfo.image;
  viewInfo.viewType = createInfo.viewType;
  viewInfo.format = createInfo.format;
  viewInfo.components = createInfo.components;
  viewInfo.subresourceRange.aspectMask = createInfo.aspectMask;
  viewInfo.subresourceRange.baseMipLevel = 0;
  viewInfo.subresourceRange.levelCount = createInfo.mipLevels;
  viewInfo.subresourceRange.baseArrayLayer = 0;
  viewInfo.subresourceRange.layerCount = createInfo.layerCount;

  VkImageView imageView;
  if (vkCreateImageView(vkContext.device, &viewInfo, nullptr, &imageView) !=
      VK_SUCCESS) {
    throw std::runtime_error("failed to create image view!");
  }

  return imageView;
}

// before copying the buffer to the image we need to set it into the right
// layout
void utils::transitionImageLayout(const VulkanContext &vkContext,
                                  const ImageTransitionInfo &transitionInfo) {
  VkCommandBuffer commandBuffer = beginSingleTimeCommands(vkContext);

  VkImageMemoryBarrier barrier{};
  barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
  barrier.oldLayout = transitionInfo.oldLayout;
  barrier.newLayout = transitionInfo.newLayout;

  // We are not transfering queue family ownership rn!!!
  barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;

  barrier.image = transitionInfo.image;
  barrier.subresourceRange.aspectMask = transitionInfo.aspectMask;
  barrier.subresourceRange.baseMipLevel = 0;
  barrier.subresourceRange.levelCount = transitionInfo.mipLevels;
  barrier.subresourceRange.baseArrayLayer = 0;
  barrier.subresourceRange.layerCount = transitionInfo.layerCount;

  VkPipelineStageFlags sourceStage;
  VkPipelineStageFlags destinationStage;

  if (transitionInfo.oldLayout == VK_IMAGE_LAYOUT_UNDEFINED &&
      transitionInfo.newLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL) {
    barrier.srcAccessMask = 0;
    barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;

    sourceStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
    destinationStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
  } else if (transitionInfo.oldLayout == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL &&
             transitionInfo.newLayout ==
                 VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL) {
    barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;

    sourceStage = VK_PIPELINE_STAGE_TRANSFER_BIT;
    destinationStage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
  } else {
    throw std::invalid_argument("unsupported layout transition!");
  }

  vkCmdPipelineBarrier(commandBuffer, sourceStage, destinationStage, 0, 0,
                       nullptr, 0, nullptr, 1, &barrier);

  endSingleTimeCommands(vkContext, commandBuffer);
}

// the buffer is expected to hold the layers one after another, tightly packed
void utils::copyBufferToImage(const VulkanContext &vkContext, VkBuffer buffer,
                              VkImage image, uint32_t width, uint32_t height,
                              uint32_t layerCount) {
  VkCommandBuffer commandBuffer = beginSingleTimeCommands(vkContext);

  VkBufferImageCopy region{};
  region.bufferOffset = 0;
  region.bufferRowLength = 0;
  region.bufferImageHeight = 0;

  region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
  region.imageSubresource.mipLevel = 0;
  region.imageSubresource.baseArrayLayer = 0;
  region.imageSubresource.layerCount = layerCount;

  region.imageOffset = {0, 0, 0};
  region.imageExtent = {width, height, 1};

  vkCmdCopyBufferToImage(commandBuffer, buffer, image,
                         VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

  endSingleTimeCommands(vkContext, commandBuffer);
}

std::vector<char> utils::readFile(const char *filename) {
  std::ifstream file(filename, std::ios::ate | std::ios::binary);

  if (!file.is_open()) {
    std::cout << "File: " << filename << std::endl;
    throw std::runtime_error("Failed to open file");
  }

  size_t fileSize = (size_t)file.tellg();
  std::vector<char> buffer(fileSize);

  file.seekg(0);
  file.read(buffer.data(), fileSize);

  file.close();
  return buffer;
}
