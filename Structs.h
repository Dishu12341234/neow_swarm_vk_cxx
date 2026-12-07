#pragma once

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#define GLM_ENABLE_EXPERIMENTAL
#include <cstdint>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

// UBO
struct UniformBufferObject {
  glm::mat4 model;
  glm::mat4 view;
  glm::mat4 proj;
};

// PCS
struct PushConstantC1 {
  glm::mat4 data;
};

// everything a mesh needs to record its draw call
// (the pipeline itself is bound by the caller)
struct DrawInfo {
  VkCommandBuffer commandBuffer{};
  VkPipelineLayout pipelineLayout{};
  VkDescriptorSet descriptorSet{};
  uint32_t currentFrame{0};
  VkExtent2D swapChainExtent{};
  uint32_t instanceCount{1};
};

struct Transform {
  glm::vec3 position{0.f};
  glm::vec3 rotation{0.f};
  glm::vec3 scale{1.f};
};

struct ApplicationDimensions {
  int fbw = 0; // frame buffer width
  int fbh = 0; // frame buffer height

  int ww = 0; // window width
  int wh = 0; // window height

  int cw = 0; // Canonical width
  int ch = 0; // Canonical Height
};
