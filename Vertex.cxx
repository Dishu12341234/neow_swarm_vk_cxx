#include "Vertex.h"
#include <cstddef>
#include <vulkan/vulkan_core.h>

// Telling vulkan how to pass data to the vertex shader once it's been uploaded
// into the GPU
VkVertexInputBindingDescription Vertex::getBindingDescription() {
  VkVertexInputBindingDescription bindingDescription{};
  bindingDescription.binding = 0; // binding index to zero
  bindingDescription.stride = sizeof(Vertex);
  bindingDescription.inputRate =
      VK_VERTEX_INPUT_RATE_VERTEX; // advance to the next input per vertex

  return bindingDescription;
}

std::array<VkVertexInputAttributeDescription, 4>
Vertex::getAttributeDescriptions() {
  std::array<VkVertexInputAttributeDescription, 4> attributeDescriptions{};
  attributeDescriptions[0].binding = 0;
  attributeDescriptions[0].location = 0; // layout(location = 0)
  attributeDescriptions[0].format = VK_FORMAT_R32G32B32_SFLOAT; // vec3
  attributeDescriptions[0].offset = offsetof(Vertex, pos);

  attributeDescriptions[1].binding = 0;
  attributeDescriptions[1].location = 1;
  attributeDescriptions[1].format = VK_FORMAT_R32G32_SFLOAT; // vec2
  attributeDescriptions[1].offset = offsetof(Vertex, texCoord);

  attributeDescriptions[2].binding = 0;
  attributeDescriptions[2].location = 2;
  attributeDescriptions[2].format = VK_FORMAT_R32_SFLOAT;
  attributeDescriptions[2].offset = offsetof(Vertex, layer);

  attributeDescriptions[3].binding = 0;
  attributeDescriptions[3].location = 3;
  attributeDescriptions[3].format = VK_FORMAT_R32_SFLOAT;
  attributeDescriptions[3].offset = offsetof(Vertex, brightness);

  // Formats
  //  float -> VK_FORMAT_R32_SFLOAT
  //  vec2  -> VK_FORMAT_R32G32_SFLOAT
  //  vec3  -> VK_FORMAT_R32G32B32_SFLOAT
  //  vec4  -> VK_FORMAT_R32G32B32A32_SFLOAT
  // ivec2  -> VK_FORMAT_R32G32_SINT
  // uvec4  -> VK_FORMAT_R32G32B32A32_UINT

  return attributeDescriptions;
}

VkVertexInputBindingDescription FontVertex::getBindingDescription() {
  VkVertexInputBindingDescription bindingDescription{};
  bindingDescription.binding = 0;
  bindingDescription.stride = sizeof(FontVertex);
  bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

  return bindingDescription;
}

std::array<VkVertexInputAttributeDescription, 2>
FontVertex::getAttributeDescriptions() {
  std::array<VkVertexInputAttributeDescription, 2> attributeDescriptions{};
  attributeDescriptions[0].binding = 0;
  attributeDescriptions[0].location = 0;
  attributeDescriptions[0].format = VK_FORMAT_R32G32B32_SFLOAT; // vec3
  attributeDescriptions[0].offset = offsetof(FontVertex, pos);

  attributeDescriptions[1].binding = 0;
  attributeDescriptions[1].location = 1;
  attributeDescriptions[1].format = VK_FORMAT_R32G32_SFLOAT; // vec2
  attributeDescriptions[1].offset = offsetof(FontVertex, uv);

  return attributeDescriptions;
}

VkVertexInputBindingDescription GridVertex::getBindingDescription() {
  VkVertexInputBindingDescription bindingDescription{};
  bindingDescription.binding = 0;
  bindingDescription.stride = sizeof(GridVertex);
  bindingDescription.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

  return bindingDescription;
}

std::array<VkVertexInputAttributeDescription, 2>
GridVertex::getAttributeDescriptions() {
  std::array<VkVertexInputAttributeDescription, 2> attributeDescriptions{};

  attributeDescriptions[0].binding = 0;
  attributeDescriptions[0].location = 0;
  attributeDescriptions[0].format = VK_FORMAT_R32G32B32_SFLOAT; // vec3
  attributeDescriptions[0].offset = offsetof(GridVertex, pos);

  attributeDescriptions[1].binding = 0;
  attributeDescriptions[1].location = 1;
  attributeDescriptions[1].format = VK_FORMAT_R32G32B32_SFLOAT; // vec3
  attributeDescriptions[1].offset = offsetof(GridVertex, color);

  return attributeDescriptions;
}
