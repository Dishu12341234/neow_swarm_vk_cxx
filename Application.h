#pragma once
#include "Camera.h"
#include "Descriptors.h"
#include "Device.h"
#include "Event.h"
#include "Fonts.h"
#include "GraphicsPipeline.h"
#include "Mesh.h"
#include "PassInfo.hpp"
#include "Structs.h"
#include "Swapchain.h"
#include "Textures.hpp"
#include "Vertex.h"
#include "Window.h"
#include "utils.h"

#define BLK_EXTENT 16
#define BLK_LAYER_COUNT 32

// Singleton, access it with Application::getInstance().
// The constructor is empty on purpose, everything is set up in init() through
// ApplicationCreateInfo. All members are plain values (no unique_ptr / new),
// and since the instance is a function local static none of it lives on the
// stack either.
class Application {
private:
  Window window;
  Event event;
  Device device;
  Swapchain swapchain;
  Descriptors descriptors;

  GraphicsPipeline blockPipeline;
  GraphicsPipeline fontPipeline;
  GraphicsPipeline gridPipeline;

  Texture blockTextures;
  Fonts font;
  Camera camera;
  Mesh<Vertex> quadMesh;
  Mesh<GridVertex> gridMesh;

  FT_Library ft{};

  VulkanContext vkContext{};
  ApplicationDimensions dimensions{};
  const char *processName{"Vulkos"};

  std::array<utils::Buffer, MAX_FRAMES_IN_FLIGHT> uniformBuffers{};
  std::array<VkCommandBuffer, MAX_FRAMES_IN_FLIGHT> commandBuffers{};

  std::array<VkSemaphore, MAX_FRAMES_IN_FLIGHT> imageAvailableSemaphores{};
  std::array<VkSemaphore, MAX_SWAPCHAIN_IMAGES> renderFinishedSemaphores{};
  std::array<VkFence, MAX_FRAMES_IN_FLIGHT> inFlightFences{};
  uint32_t currentFrame{0};

  KeyTracker keys;

  Application();

  void initWindow(const ApplicationCreateInfo &createInfo);
  void initVulkan(const ApplicationCreateInfo &createInfo);

  void createDescriptors();
  void createPipelines();
  void initFontLib();
  void createTextures();
  void createUniformBuffers();
  void writeDescriptorSets();
  void initGameObjects();
  void createCommandBuffers();
  void createSyncObjects();

  void mainLoop();
  void updateUniformBuffer(uint32_t currentImage);
  void drawFrame();
  void recordCommandBuffer(VkCommandBuffer commandBuffer, uint32_t imageIndex);

  void cleanup();

public:
  static Application &getInstance();

  Application(const Application &) = delete;
  Application &operator=(const Application &) = delete;

  void init(const ApplicationCreateInfo &createInfo);
  void run();

  ~Application();
};
