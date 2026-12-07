#pragma once
#include "PassInfo.hpp"
#include "utils.h"
#include <span>

// GPU mesh. Keeps NO cpu copy of the vertices: upload() writes straight into a
// persistently mapped staging buffer and copies it to the device local buffer.
// Buffers grow (x2) on demand, so the caller owns the cpu side data.
template <typename T> class Mesh {
private:
  VulkanContext vkContext{};

  utils::Buffer stagingVertexBuffer{};
  utils::Buffer vertexBuffer{};
  utils::Buffer stagingIndexBuffer{};
  utils::Buffer indexBuffer{};

  uint32_t vertexCount{0};
  uint32_t indexCount{0};

  void growBuffers(utils::Buffer &staging, utils::Buffer &gpuBuffer,
                   VkDeviceSize required, VkBufferUsageFlags usage);

public:
  Mesh();

  void init(const MeshCreateInfo &createInfo);

  void upload(std::span<const T> vertices, std::span<const uint32_t> indices);

  // the pipeline must already be bound
  void draw(const DrawInfo &drawInfo, const void *pushConstants,
            uint32_t pushConstantSize,
            VkShaderStageFlags stageFlags = VK_SHADER_STAGE_VERTEX_BIT);

  uint32_t getIndexCount() { return indexCount; }

  void cleanup();
  ~Mesh();
};
