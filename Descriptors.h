#pragma once
#include "PassInfo.hpp"

// descriptor set layout + pool + one set per frame in flight
class Descriptors {
private:
  VulkanContext vkContext{};

  VkDescriptorSetLayout descriptorSetLayout{};
  VkDescriptorPool descriptorPool{};
  std::array<VkDescriptorSet, MAX_FRAMES_IN_FLIGHT> descriptorSets{};

public:
  Descriptors();

  void init(const DescriptorsCreateInfo &createInfo);

  void writeBuffer(uint32_t frame, uint32_t binding, VkDescriptorType type,
                   const VkDescriptorBufferInfo &bufferInfo);
  // combined image sampler
  void writeImage(uint32_t frame, uint32_t binding,
                  const VkDescriptorImageInfo &imageInfo);

  VkDescriptorSetLayout getLayout() { return descriptorSetLayout; }
  VkDescriptorSet getSet(uint32_t frame) { return descriptorSets[frame]; }

  void cleanup();
  ~Descriptors();
};
