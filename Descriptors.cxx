#include "Descriptors.h"
#include <iostream>
#include <stdexcept>

Descriptors::Descriptors() {}

void Descriptors::init(const DescriptorsCreateInfo &createInfo) {
  std::cout << "Creating Descriptors..." << std::endl;
  vkContext = createInfo.vkContext;

  if (createInfo.bindings.size() > MAX_DESCRIPTOR_BINDINGS)
    throw std::runtime_error("too many descriptor bindings!");

  // ---- layout ----
  VkDescriptorSetLayoutCreateInfo layoutInfo{};
  layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
  layoutInfo.bindingCount = static_cast<uint32_t>(createInfo.bindings.size());
  layoutInfo.pBindings = createInfo.bindings.data();

  if (vkCreateDescriptorSetLayout(vkContext.device, &layoutInfo, nullptr,
                                  &descriptorSetLayout) != VK_SUCCESS) {
    throw std::runtime_error("failed to create descriptor set layout!");
  }

  // ---- pool (one entry per binding, one set per frame) ----
  std::array<VkDescriptorPoolSize, MAX_DESCRIPTOR_BINDINGS> poolSizes{};
  for (size_t i = 0; i < createInfo.bindings.size(); i++) {
    poolSizes[i].type = createInfo.bindings[i].descriptorType;
    poolSizes[i].descriptorCount =
        createInfo.bindings[i].descriptorCount * MAX_FRAMES_IN_FLIGHT;
  }

  VkDescriptorPoolCreateInfo poolInfo{};
  poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
  poolInfo.poolSizeCount = static_cast<uint32_t>(createInfo.bindings.size());
  poolInfo.pPoolSizes = poolSizes.data();
  poolInfo.maxSets = MAX_FRAMES_IN_FLIGHT;

  if (vkCreateDescriptorPool(vkContext.device, &poolInfo, nullptr,
                             &descriptorPool) != VK_SUCCESS) {
    throw std::runtime_error("failed to create descriptor pool!");
  }

  // ---- sets ----
  std::array<VkDescriptorSetLayout, MAX_FRAMES_IN_FLIGHT> layouts{};
  layouts.fill(descriptorSetLayout);

  VkDescriptorSetAllocateInfo allocInfo{};
  allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
  allocInfo.descriptorPool = descriptorPool;
  allocInfo.descriptorSetCount = MAX_FRAMES_IN_FLIGHT;
  allocInfo.pSetLayouts = layouts.data();

  if (vkAllocateDescriptorSets(vkContext.device, &allocInfo,
                               descriptorSets.data()) != VK_SUCCESS) {
    throw std::runtime_error("failed to allocate descriptor sets!");
  }
}

void Descriptors::writeBuffer(uint32_t frame, uint32_t binding,
                              VkDescriptorType type,
                              const VkDescriptorBufferInfo &bufferInfo) {
  VkWriteDescriptorSet descriptorWrite{};
  descriptorWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
  descriptorWrite.dstSet = descriptorSets[frame];
  descriptorWrite.dstBinding = binding;
  descriptorWrite.dstArrayElement = 0;
  descriptorWrite.descriptorType = type;
  descriptorWrite.descriptorCount = 1;
  descriptorWrite.pBufferInfo = &bufferInfo;

  vkUpdateDescriptorSets(vkContext.device, 1, &descriptorWrite, 0, nullptr);
}

void Descriptors::writeImage(uint32_t frame, uint32_t binding,
                             const VkDescriptorImageInfo &imageInfo) {
  VkWriteDescriptorSet descriptorWrite{};
  descriptorWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
  descriptorWrite.dstSet = descriptorSets[frame];
  descriptorWrite.dstBinding = binding;
  descriptorWrite.dstArrayElement = 0;
  descriptorWrite.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
  descriptorWrite.descriptorCount = 1;
  descriptorWrite.pImageInfo = &imageInfo;

  vkUpdateDescriptorSets(vkContext.device, 1, &descriptorWrite, 0, nullptr);
}

void Descriptors::cleanup() {
  vkDestroyDescriptorPool(vkContext.device, descriptorPool, nullptr);
  vkDestroyDescriptorSetLayout(vkContext.device, descriptorSetLayout, nullptr);
}

Descriptors::~Descriptors() {}
