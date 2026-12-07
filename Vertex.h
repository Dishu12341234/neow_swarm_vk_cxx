#pragma once
#include "PassInfo.hpp"
#include <array>

struct Vertex {
  glm::vec3 pos;
  glm::vec2 texCoord;
  float layer; // index into the block texture array
  float brightness;

  // Telling vulkan how to setup binding
  // Struct 1/2
  static VkVertexInputBindingDescription getBindingDescription();
  // Struct 2/2
  static std::array<VkVertexInputAttributeDescription, 4>
  getAttributeDescriptions();

  bool operator==(const Vertex &other) const {
    return pos == other.pos && texCoord == other.texCoord &&
           layer == other.layer && brightness == other.brightness;
  }
};

struct FontVertex {
  glm::vec3 pos;
  glm::vec2 uv;

  static VkVertexInputBindingDescription getBindingDescription();
  static std::array<VkVertexInputAttributeDescription, 2>
  getAttributeDescriptions();

  bool operator==(const FontVertex &other) const {
    return pos == other.pos && uv == other.uv;
  }
};

struct GridVertex {
  glm::vec3 pos;
  glm::vec3 color;

  static VkVertexInputBindingDescription getBindingDescription();
  static std::array<VkVertexInputAttributeDescription, 2>
  getAttributeDescriptions();

  bool operator==(const GridVertex &other) const {
    return pos == other.pos && color == other.color;
  }
};
