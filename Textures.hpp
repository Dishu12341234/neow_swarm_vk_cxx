#ifndef TEXTURES_HPP
#define TEXTURES_HPP

#include "PassInfo.hpp"
#include "utils.h"

// One class for 2D textures and 2D texture arrays.
//
//  * from files   : set createInfo.paths, init() does everything
//  * filled by you: leave createInfo.paths empty, write pixels through
//                   getUploadPointer() and then call submitUpload()
//
// layers are stored tightly packed one after another in the staging buffer
class Texture {
private:
  VulkanContext vkContext{};

  uint32_t width{0};
  uint32_t height{0};
  uint32_t layerCount{1};
  uint32_t bytesPerPixel{4};
  VkFormat format{VK_FORMAT_R8G8B8A8_SRGB};

  VkImage textureImage{};
  VkDeviceMemory textureImageMemory{};
  VkImageView textureImageView{};
  VkSampler textureSampler{};

  utils::Buffer stagingBuffer{};

  void createImage(const TextureCreateInfo &createInfo);
  void createStagingBuffer();
  void createSampler(VkFilter filter);

  void fillMissingLayer(unsigned char *dst);
  void uploadFromFiles(std::span<const char *const> paths);

public:
  Texture();

  void init(const TextureCreateInfo &createInfo);

  // valid between init() and submitUpload()
  void *getUploadPointer() { return stagingBuffer.mapped; }
  void submitUpload();

  VkImageView getImageView() { return textureImageView; }
  VkSampler getSampler() { return textureSampler; }
  uint32_t getWidth() { return width; }
  uint32_t getHeight() { return height; }

  void cleanup();
  ~Texture();
};

#endif
