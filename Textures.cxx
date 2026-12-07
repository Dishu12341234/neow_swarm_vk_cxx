#include "Textures.hpp"
#include <cstring>
#include <stdexcept>
#include <string>

#define STB_IMAGE_IMPLEMENTATION
#include "include/stb-master/stb_image.h"

Texture::Texture() {}

void Texture::init(const TextureCreateInfo &createInfo) {
  vkContext = createInfo.vkContext;
  width = createInfo.width;
  height = createInfo.height;
  layerCount = createInfo.layerCount;
  bytesPerPixel = createInfo.bytesPerPixel;
  format = createInfo.format;

  if (layerCount < createInfo.paths.size())
    layerCount = static_cast<uint32_t>(createInfo.paths.size());

  if (!createInfo.paths.empty() && bytesPerPixel != 4)
    throw std::runtime_error("Texture: loading from files needs 4 bytes/pixel");

  // size from the first valid file
  if (!createInfo.paths.empty() && (width == 0 || height == 0)) {
    for (const char *path : createInfo.paths) {
      int w, h, c;
      if (path != nullptr && stbi_info(path, &w, &h, &c)) {
        width = static_cast<uint32_t>(w);
        height = static_cast<uint32_t>(h);
        break;
      }
    }
  }

  if (width == 0 || height == 0)
    throw std::runtime_error("Texture: invalid size");

  createImage(createInfo);
  createStagingBuffer();
  createSampler(createInfo.filter);

  if (createInfo.paths.empty()) {
    memset(stagingBuffer.mapped, 0, static_cast<size_t>(stagingBuffer.size));
  } else {
    uploadFromFiles(createInfo.paths);
  }
}

void Texture::createImage(const TextureCreateInfo &createInfo) {
  ImageCreateInfo imageInfo{};
  imageInfo.width = width;
  imageInfo.height = height;
  imageInfo.arrayLayers = layerCount;
  imageInfo.format = format;
  imageInfo.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
  utils::createImage(vkContext, imageInfo, textureImage, textureImageMemory);

  ImageViewCreateInfo viewInfo{};
  viewInfo.image = textureImage;
  viewInfo.viewType =
      createInfo.isArray ? VK_IMAGE_VIEW_TYPE_2D_ARRAY : VK_IMAGE_VIEW_TYPE_2D;
  viewInfo.format = format;
  viewInfo.layerCount = layerCount;
  viewInfo.components = createInfo.components;
  textureImageView = utils::createImageView(vkContext, viewInfo);
}

void Texture::createStagingBuffer() {
  BufferCreateInfo bufferInfo{};
  bufferInfo.size = static_cast<VkDeviceSize>(width) * height * bytesPerPixel *
                    layerCount;
  bufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
  bufferInfo.properties =
      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
  bufferInfo.persistentMap = true;
  utils::createBuffer(vkContext, bufferInfo, stagingBuffer);
}

void Texture::createSampler(VkFilter filter) {
  VkSamplerCreateInfo samplerInfo{};
  samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
  samplerInfo.magFilter = filter;
  samplerInfo.minFilter = filter;

  samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT;
  samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT;
  samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;

  samplerInfo.anisotropyEnable = VK_FALSE;
  samplerInfo.maxAnisotropy = 1.f;

  // NO mipmaps (TODO: add them back when needed)
  samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
  samplerInfo.minLod = 0.0f;
  samplerInfo.maxLod = 0.0f;

  samplerInfo.borderColor = VK_BORDER_COLOR_INT_OPAQUE_BLACK;
  samplerInfo.unnormalizedCoordinates = VK_FALSE;
  samplerInfo.compareEnable = VK_FALSE;
  samplerInfo.compareOp = VK_COMPARE_OP_ALWAYS;

  if (vkCreateSampler(vkContext.device, &samplerInfo, nullptr,
                      &textureSampler) != VK_SUCCESS) {
    throw std::runtime_error("failed to create texture sampler!");
  }
}

// bright pink so untextured stuff is easy to spot
void Texture::fillMissingLayer(unsigned char *dst) {
  for (uint32_t i = 0; i < width * height; i++) {
    dst[i * 4 + 0] = 255;
    dst[i * 4 + 1] = 0;
    dst[i * 4 + 2] = 255;
    dst[i * 4 + 3] = 255;
  }
}

void Texture::uploadFromFiles(std::span<const char *const> paths) {
  const size_t layerSize = static_cast<size_t>(width) * height * bytesPerPixel;
  unsigned char *base = static_cast<unsigned char *>(stagingBuffer.mapped);

  for (uint32_t i = 0; i < layerCount; i++) {
    unsigned char *dst = base + i * layerSize;

    if (i >= paths.size() || paths[i] == nullptr) {
      fillMissingLayer(dst);
      continue;
    }

    int texWidth, texHeight, texChannels;
    stbi_uc *pixels = stbi_load(paths[i], &texWidth, &texHeight, &texChannels,
                                STBI_rgb_alpha);

    if (!pixels)
      throw std::runtime_error(std::string("Failed to load image: ") + paths[i]);

    if (static_cast<uint32_t>(texWidth) != width ||
        static_cast<uint32_t>(texHeight) != height) {
      stbi_image_free(pixels);
      throw std::runtime_error(std::string("Image size mismatch: ") + paths[i]);
    }

    memcpy(dst, pixels, layerSize);
    stbi_image_free(pixels);
  }

  submitUpload();
}

// staging buffer -> image, leaves the image in SHADER_READ_ONLY_OPTIMAL
// the staging buffer is destroyed afterwards
void Texture::submitUpload() {
  ImageTransitionInfo transitionInfo{};
  transitionInfo.image = textureImage;
  transitionInfo.layerCount = layerCount;

  transitionInfo.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  transitionInfo.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
  utils::transitionImageLayout(vkContext, transitionInfo);

  utils::copyBufferToImage(vkContext, stagingBuffer.buffer, textureImage, width,
                           height, layerCount);

  transitionInfo.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
  transitionInfo.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
  utils::transitionImageLayout(vkContext, transitionInfo);

  utils::destroyBuffer(vkContext, stagingBuffer);
}

void Texture::cleanup() {
  utils::destroyBuffer(vkContext, stagingBuffer); // no-op after submitUpload

  if (textureSampler != VK_NULL_HANDLE) {
    vkDestroySampler(vkContext.device, textureSampler, nullptr);
    textureSampler = VK_NULL_HANDLE;
  }

  if (textureImageView != VK_NULL_HANDLE) {
    vkDestroyImageView(vkContext.device, textureImageView, nullptr);
    textureImageView = VK_NULL_HANDLE;
  }

  if (textureImage != VK_NULL_HANDLE) {
    vkDestroyImage(vkContext.device, textureImage, nullptr);
    textureImage = VK_NULL_HANDLE;
  }

  if (textureImageMemory != VK_NULL_HANDLE) {
    vkFreeMemory(vkContext.device, textureImageMemory, nullptr);
    textureImageMemory = VK_NULL_HANDLE;
  }
}

Texture::~Texture() {}
