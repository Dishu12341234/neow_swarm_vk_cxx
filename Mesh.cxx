#include "Mesh.h"
#include "Vertex.h"
#include <algorithm>
#include <cstring>

template <typename T> Mesh<T>::Mesh() {}

template <typename T> void Mesh<T>::init(const MeshCreateInfo &createInfo) {
  vkContext = createInfo.vkContext;

  if (createInfo.vertexCapacity > 0)
    growBuffers(stagingVertexBuffer, vertexBuffer,
                sizeof(T) * createInfo.vertexCapacity,
                VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);

  if (createInfo.indexCapacity > 0)
    growBuffers(stagingIndexBuffer, indexBuffer,
                sizeof(uint32_t) * createInfo.indexCapacity,
                VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
}

// (re)creates a staging + device local pair, old contents are dropped
template <typename T>
void Mesh<T>::growBuffers(utils::Buffer &staging, utils::Buffer &gpuBuffer,
                          VkDeviceSize required, VkBufferUsageFlags usage) {
  VkDeviceSize newSize = std::max(required, gpuBuffer.size * 2);

  utils::destroyBuffer(vkContext, staging);
  utils::destroyBuffer(vkContext, gpuBuffer);

  BufferCreateInfo bufferInfo{};
  bufferInfo.size = newSize;

  // TX
  bufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
  bufferInfo.properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                          VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
  bufferInfo.persistentMap = true;
  utils::createBuffer(vkContext, bufferInfo, staging);

  // the actual buffer, destination of the transfer
  bufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT | usage;
  bufferInfo.properties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
  bufferInfo.persistentMap = false;
  utils::createBuffer(vkContext, bufferInfo, gpuBuffer);
}

template <typename T>
void Mesh<T>::upload(std::span<const T> vertices,
                     std::span<const uint32_t> indices) {
  vertexCount = static_cast<uint32_t>(vertices.size());
  indexCount = static_cast<uint32_t>(indices.size());

  if (vertexCount == 0 || indexCount == 0)
    return;

  // the old buffers might still be in use by a frame in flight
  vkQueueWaitIdle(vkContext.graphicsQueue);

  const VkDeviceSize vertexBytes = sizeof(T) * vertexCount;
  const VkDeviceSize indexBytes = sizeof(uint32_t) * indexCount;

  if (vertexBytes > vertexBuffer.size)
    growBuffers(stagingVertexBuffer, vertexBuffer, vertexBytes,
                VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);

  if (indexBytes > indexBuffer.size)
    growBuffers(stagingIndexBuffer, indexBuffer, indexBytes,
                VK_BUFFER_USAGE_INDEX_BUFFER_BIT);

  memcpy(stagingVertexBuffer.mapped, vertices.data(), (size_t)vertexBytes);
  utils::copyBuffer(vkContext, stagingVertexBuffer.buffer, vertexBuffer.buffer,
                    vertexBytes);

  memcpy(stagingIndexBuffer.mapped, indices.data(), (size_t)indexBytes);
  utils::copyBuffer(vkContext, stagingIndexBuffer.buffer, indexBuffer.buffer,
                    indexBytes);
}

template <typename T>
void Mesh<T>::draw(const DrawInfo &drawInfo, const void *pushConstants,
                   uint32_t pushConstantSize, VkShaderStageFlags stageFlags) {
  if (vertexCount == 0 || indexCount == 0) [[unlikely]]
    return;

  VkBuffer vertexBuffers[] = {vertexBuffer.buffer};
  VkDeviceSize offsets[] = {0};

  vkCmdBindVertexBuffers(drawInfo.commandBuffer, 0, 1, vertexBuffers, offsets);
  vkCmdBindIndexBuffer(drawInfo.commandBuffer, indexBuffer.buffer, 0,
                       VK_INDEX_TYPE_UINT32);

  if (pushConstants != nullptr && pushConstantSize > 0)
    vkCmdPushConstants(drawInfo.commandBuffer, drawInfo.pipelineLayout,
                       stageFlags, 0, pushConstantSize, pushConstants);

  vkCmdBindDescriptorSets(
      drawInfo.commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS,
      drawInfo.pipelineLayout, 0, 1, &drawInfo.descriptorSet, 0, nullptr);

  vkCmdDrawIndexed(drawInfo.commandBuffer, indexCount, drawInfo.instanceCount,
                   0, 0, 0);
}

template <typename T> void Mesh<T>::cleanup() {
  utils::destroyBuffer(vkContext, stagingVertexBuffer);
  utils::destroyBuffer(vkContext, vertexBuffer);
  utils::destroyBuffer(vkContext, stagingIndexBuffer);
  utils::destroyBuffer(vkContext, indexBuffer);
  vertexCount = 0;
  indexCount = 0;
}

template <typename T> Mesh<T>::~Mesh() {}

template class Mesh<Vertex>;
template class Mesh<FontVertex>;
template class Mesh<GridVertex>;
