#include "Application.h"
#include "Vertex.h"
#include <array>
#include <cstring>
#include <iostream>
#include <stdexcept>

#include <math.h>
#include <vulkan/vulkan.h>
#include <vulkan/vulkan_core.h>

// Converts a single 8-bit sRGB channel (0-255) to a linear float (0.0-1.0)
#define SRGB_U8_TO_LINEAR(c)                                                   \
  (((c) / 255.0f) <= 0.04045f                                                  \
       ? (((c) / 255.0f) / 12.92f)                                             \
       : powf((((c) / 255.0f) + 0.055f) / 1.055f, 2.4f))

// Produces a VkClearColorValue for _SRGB attachments from 8-bit RGBA values
#define VK_CLEAR_COLOR_SRGB(r, g, b, a)                                        \
  ((VkClearColorValue){.float32 = {SRGB_U8_TO_LINEAR(r), SRGB_U8_TO_LINEAR(g), \
                                   SRGB_U8_TO_LINEAR(b), (a) / 255.0f}})

Application::Application() {}

Application &Application::getInstance() {
  static Application instance;
  return instance;
}

void Application::init(const ApplicationCreateInfo &createInfo) {
  this->processName = createInfo.processName;

  initWindow(createInfo);
  initVulkan(createInfo);
}

void Application::run() {
  mainLoop();
  cleanup();
}

void Application::initWindow(const ApplicationCreateInfo &createInfo) {
  window.init(createInfo.window);
  dimensions = window.getDimensions();

  EventCreateInfo eventInfo{};
  eventInfo.window = window.getHandle();
  event.init(eventInfo);
}

void Application::initVulkan(const ApplicationCreateInfo &createInfo) {
  DeviceCreateInfo deviceInfo{};
  deviceInfo.appName = processName;
  deviceInfo.window = window.getHandle();
  deviceInfo.enableValidation = createInfo.enableValidation;
  deviceInfo.maxMsaaSamples = createInfo.maxMsaaSamples;
  device.init(deviceInfo);

  vkContext = device.getContext();

  SwapChainSupportDetails support = device.querySwapChainSupport();

  SwapchainCreateInfo swapchainInfo{};
  swapchainInfo.vkContext = vkContext;
  swapchainInfo.window = window.getHandle();
  swapchainInfo.surface = device.getSurface();
  swapchainInfo.support = &support;
  swapchainInfo.msaaSamples = device.getMsaaSamples();
  swapchain.init(swapchainInfo);

  createDescriptors();
  createPipelines();

  initFontLib();
  createTextures();
  createUniformBuffers();
  writeDescriptorSets();

  initGameObjects();
  createCommandBuffers();
  createSyncObjects();
}

void Application::createDescriptors() {
  std::array<VkDescriptorSetLayoutBinding, 3> bindings{};

  // 0 -> UBO
  bindings[0].binding = 0;
  bindings[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
  bindings[0].descriptorCount = 1;
  bindings[0].stageFlags = VK_SHADER_STAGE_VERTEX_BIT;

  // 1 -> block texture array
  bindings[1].binding = 1;
  bindings[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
  bindings[1].descriptorCount = 1;
  bindings[1].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

  // 2 -> font atlas
  bindings[2].binding = 2;
  bindings[2].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
  bindings[2].descriptorCount = 1;
  bindings[2].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

  DescriptorsCreateInfo descriptorsInfo{};
  descriptorsInfo.vkContext = vkContext;
  descriptorsInfo.bindings = bindings;
  descriptors.init(descriptorsInfo);
}

void Application::createPipelines() {
  // ---- blocks ----
  auto blockAttributes = Vertex::getAttributeDescriptions();

  GraphicsPipelineCreateInfo blockPipelineInfo{};
  blockPipelineInfo.vkContext = vkContext;
  blockPipelineInfo.renderPass = swapchain.getRenderPass();
  blockPipelineInfo.msaaSamples = swapchain.getMsaaSamples();
  blockPipelineInfo.descriptorSetLayout = descriptors.getLayout();
  blockPipelineInfo.vertShaderPath = PROJECT_ROOT "shaders/block_v.spv";
  blockPipelineInfo.fragShaderPath = PROJECT_ROOT "shaders/block_f.spv";
  blockPipelineInfo.bindingDescription = Vertex::getBindingDescription();
  blockPipelineInfo.attributeDescriptions = blockAttributes;
  blockPipelineInfo.cullMode = VK_CULL_MODE_NONE; // switch to BACK_BIT once
                                                  // your winding is verified
  blockPipelineInfo.pushConstantSize = sizeof(PushConstantC1);
  blockPipeline.init(blockPipelineInfo);

  // ---- font ----
  auto fontAttributes = FontVertex::getAttributeDescriptions();

  GraphicsPipelineCreateInfo fontPipelineInfo{};
  fontPipelineInfo.vkContext = vkContext;
  fontPipelineInfo.renderPass = swapchain.getRenderPass();
  fontPipelineInfo.msaaSamples = swapchain.getMsaaSamples();
  fontPipelineInfo.descriptorSetLayout = descriptors.getLayout();
  fontPipelineInfo.vertShaderPath = PROJECT_ROOT "shaders/font_v.spv";
  fontPipelineInfo.fragShaderPath = PROJECT_ROOT "shaders/font_f.spv";
  fontPipelineInfo.bindingDescription = FontVertex::getBindingDescription();
  fontPipelineInfo.attributeDescriptions = fontAttributes;
  fontPipelineInfo.cullMode = VK_CULL_MODE_NONE;
  fontPipelineInfo.depthTest = false;
  fontPipelineInfo.blendEnable = true;
  fontPipelineInfo.pushConstantSize = sizeof(PushConstantC1);
  fontPipeline.init(fontPipelineInfo);

  auto gridAttributes = GridVertex::getAttributeDescriptions();

  GraphicsPipelineCreateInfo gridPipelineInfo{};
  gridPipelineInfo.vkContext = vkContext;
  gridPipelineInfo.renderPass = swapchain.getRenderPass();
  gridPipelineInfo.msaaSamples = swapchain.getMsaaSamples();
  gridPipelineInfo.descriptorSetLayout = descriptors.getLayout();
  gridPipelineInfo.vertShaderPath = PROJECT_ROOT "shaders/grid_v.spv";
  gridPipelineInfo.fragShaderPath = PROJECT_ROOT "shaders/grid_f.spv";
  gridPipelineInfo.bindingDescription = GridVertex::getBindingDescription();
  gridPipelineInfo.attributeDescriptions = gridAttributes;
  gridPipelineInfo.cullMode = VK_CULL_MODE_NONE;
  gridPipelineInfo.depthTest = false;
  gridPipelineInfo.blendEnable = true;
  gridPipelineInfo.pushConstantSize = sizeof(PushConstantC1);
  gridPipelineInfo.topology = VK_PRIMITIVE_TOPOLOGY_LINE_LIST;
  gridPipeline.init(gridPipelineInfo);
}

void Application::initFontLib() {
  if (FT_Init_FreeType(&ft)) {
    throw std::runtime_error("ERROR::FREETYPE Could not init FreeType lib");
  }
}

void Application::createTextures() {
  // layer i of the array. layers without a path become bright pink
  std::array<const char *, 3> blockPaths = {
      PROJECT_ROOT "textures/grass_top.png",
      PROJECT_ROOT "textures/grass_side.png", nullptr};

  TextureCreateInfo blockTextureInfo{};
  blockTextureInfo.vkContext = vkContext;
  blockTextureInfo.paths = blockPaths;
  blockTextureInfo.width = BLK_EXTENT;
  blockTextureInfo.height = BLK_EXTENT;
  blockTextureInfo.layerCount = BLK_LAYER_COUNT;
  blockTextureInfo.isArray = true;
  blockTextures.init(blockTextureInfo);

  FontCreateInfo fontInfo{};
  fontInfo.vkContext = vkContext;
  fontInfo.ft = ft;
  fontInfo.fontPath = PROJECT_ROOT "fonts/PixelifySans-VariableFont_wght.ttf";
  font.init(fontInfo);
  font.buildTextMesh("neon swarm", .1f);
}

void Application::createUniformBuffers() {
  std::cout << "Creating Uniform Buffers..." << std::endl;

  BufferCreateInfo bufferInfo{};
  bufferInfo.size = sizeof(UniformBufferObject);
  bufferInfo.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
  bufferInfo.properties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                          VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
  bufferInfo.persistentMap = true;

  for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
    utils::createBuffer(vkContext, bufferInfo, uniformBuffers[i]);
  }
}

void Application::writeDescriptorSets() {
  VkDescriptorImageInfo blockImageInfo{};
  blockImageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
  blockImageInfo.imageView = blockTextures.getImageView();
  blockImageInfo.sampler = blockTextures.getSampler();

  VkDescriptorImageInfo fontImageInfo{};
  fontImageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
  fontImageInfo.imageView = font.getImageView();
  fontImageInfo.sampler = font.getSampler();

  for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
    VkDescriptorBufferInfo bufferInfo{};
    bufferInfo.buffer = uniformBuffers[i].buffer;
    bufferInfo.offset = 0;
    bufferInfo.range = sizeof(UniformBufferObject);

    descriptors.writeBuffer(i, 0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
                            bufferInfo);
    descriptors.writeImage(i, 1, blockImageInfo);
    descriptors.writeImage(i, 2, fontImageInfo);
  }
}

// demo content: two quads facing the camera, one per texture layer
void Application::initGameObjects() {
  CameraCreateInfo cameraInfo{};
  cameraInfo.position = glm::vec3(-3.f, 0.f, 0.f); // looks down +x
  camera.init(cameraInfo);

  MeshCreateInfo meshInfo{};
  meshInfo.vkContext = vkContext;
  meshInfo.vertexCapacity = 24;
  meshInfo.indexCapacity = 36;
  quadMesh.init(meshInfo);

  // per face: bottom-left, bottom-right, top-right, top-left
  // layer 0 = grass_top, 1 = grass_side, 2 = pink (missing)
  std::array<Vertex, 24> vertices = {{
      {{-.5f, -.5f, .5f}, {0.f, 1.f}, 1.f, 1.f},
      {{.5f, -.5f, .5f}, {1.f, 1.f}, 1.f, 1.f},
      {{.5f, .5f, .5f}, {1.f, 0.f}, 1.f, 1.f},
      {{-.5f, .5f, .5f}, {0.f, 0.f}, 1.f, 1.f},
      // -Z (bottom)
  }};

  std::array<uint32_t, 36> indices{};
  for (uint32_t f = 0; f < 6; f++) {
    const uint32_t b = f * 4;
    const uint32_t quad[6] = {0, 1, 2, 2, 3, 0};
    for (uint32_t i = 0; i < 6; i++)
      indices[f * 6 + i] = b + quad[i];
  }

  quadMesh.upload(vertices, indices);

  MeshCreateInfo gridMeshInfo{};
  gridMeshInfo.vkContext = vkContext;
  gridMeshInfo.vertexCapacity = 2;
  gridMeshInfo.indexCapacity = 2;
  gridMesh.init(gridMeshInfo);

  std::array<GridVertex, 2> gridVertices;
  gridVertices[0] = {.pos = {-16.f, -.5f, .5f}, .color = {1.f, 1.f, 1.f}};
  gridVertices[1] = {.pos = {16.f, -.5f, .5f}, .color = {0.f, 1.f, 1.f}};
  std::array<uint32_t, 4> gridIndices = {
      0,
      1,
  };
  gridMesh.upload(gridVertices, gridIndices);
}

void Application::createCommandBuffers() {
  std::cout << "Creating Command Buffers..." << std::endl;

  VkCommandBufferAllocateInfo allocInfo{};
  allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
  allocInfo.commandPool = vkContext.commandPool;
  allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
  allocInfo.commandBufferCount = MAX_FRAMES_IN_FLIGHT;

  if (vkAllocateCommandBuffers(vkContext.device, &allocInfo,
                               commandBuffers.data()) != VK_SUCCESS) {
    throw std::runtime_error("failed to allocate command buffers");
  }
}

void Application::createSyncObjects() {
  VkSemaphoreCreateInfo semaphoreInfo{};
  semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

  VkFenceCreateInfo fenceInfo{};
  fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
  fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT; // start signaled

  // Per-frame semaphores (image acquire) and fences
  for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
    if (vkCreateSemaphore(vkContext.device, &semaphoreInfo, nullptr,
                          &imageAvailableSemaphores[i]) != VK_SUCCESS ||
        vkCreateFence(vkContext.device, &fenceInfo, nullptr,
                      &inFlightFences[i]) != VK_SUCCESS) {
      throw std::runtime_error("failed to create semaphore or fence!");
    }
  }

  // Per-swapchain-image render-finished semaphores
  for (uint32_t i = 0; i < swapchain.getImageCount(); i++) {
    if (vkCreateSemaphore(vkContext.device, &semaphoreInfo, nullptr,
                          &renderFinishedSemaphores[i]) != VK_SUCCESS) {
      throw std::runtime_error("failed to create renderFinished semaphore!");
    }
  }
}

void Application::mainLoop() {
  while (!window.shouldClose()) {
    event.eventLoop();
    drawFrame();
  }
}

void Application::updateUniformBuffer(uint32_t currentImage) {
  if (keys.justPressed(event, GLFW_KEY_ESCAPE))
    glfwSetWindowShouldClose(window.getHandle(), GLFW_TRUE);

  UniformBufferObject ubo{};
  camera.update(ubo, swapchain.getExtent(), event);

  memcpy(uniformBuffers[currentImage].mapped, &ubo, sizeof(ubo));

  keys.update(event, {GLFW_KEY_ESCAPE});
}

void Application::drawFrame() {
  // 1. Wait for previous frame to finish
  vkWaitForFences(vkContext.device, 1, &inFlightFences[currentFrame], VK_TRUE,
                  UINT64_MAX);

  // 2. Acquire an image from the swapchain
  uint32_t imageIndex;
  VkResult res = vkAcquireNextImageKHR(
      vkContext.device, swapchain.getSwapChain(), UINT64_MAX,
      imageAvailableSemaphores[currentFrame], VK_NULL_HANDLE, &imageIndex);

  if (res != VK_SUCCESS && res != VK_SUBOPTIMAL_KHR) {
    throw std::runtime_error("failed to acquire swap chain image!");
  }

  // only reset the fence once we know we are going to submit work
  vkResetFences(vkContext.device, 1, &inFlightFences[currentFrame]);

  vkResetCommandBuffer(commandBuffers[currentFrame], 0);

  updateUniformBuffer(currentFrame);
  recordCommandBuffer(commandBuffers[currentFrame], imageIndex);

  // 3. Submit the command buffer to the graphics queue
  VkSubmitInfo submitInfo{};
  submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

  VkSemaphore waitSemaphores[] = {imageAvailableSemaphores[currentFrame]};
  VkPipelineStageFlags waitStages[] = {
      VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
  submitInfo.waitSemaphoreCount = 1;
  submitInfo.pWaitSemaphores = waitSemaphores;
  submitInfo.pWaitDstStageMask = waitStages;

  submitInfo.commandBufferCount = 1;
  submitInfo.pCommandBuffers = &commandBuffers[currentFrame];

  // renderFinishedSemaphore per swapchain image
  VkSemaphore signalSemaphores[] = {renderFinishedSemaphores[imageIndex]};
  submitInfo.signalSemaphoreCount = 1;
  submitInfo.pSignalSemaphores = signalSemaphores;

  if (vkQueueSubmit(vkContext.graphicsQueue, 1, &submitInfo,
                    inFlightFences[currentFrame]) != VK_SUCCESS)
    throw std::runtime_error("failed to submit draw command buffer!");

  // 4. Present the image
  VkPresentInfoKHR presentInfo{};
  presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
  presentInfo.waitSemaphoreCount = 1;
  presentInfo.pWaitSemaphores = signalSemaphores;

  VkSwapchainKHR swapChains[] = {swapchain.getSwapChain()};
  presentInfo.swapchainCount = 1;
  presentInfo.pSwapchains = swapChains;
  presentInfo.pImageIndices = &imageIndex;

  vkQueuePresentKHR(vkContext.presentQueue, &presentInfo);

  // 5. Advance frame
  currentFrame = (currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
}

void Application::recordCommandBuffer(VkCommandBuffer commandBuffer,
                                      uint32_t imageIndex) {
  VkCommandBufferBeginInfo beginInfo{};
  beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
  beginInfo.flags = 0;
  beginInfo.pInheritanceInfo = nullptr;

  if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS) {
    throw std::runtime_error("failed to begin recording command buffer!");
  }

  VkExtent2D &swapChainExtent = swapchain.getExtent();

  VkRenderPassBeginInfo renderPassInfo{};
  renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
  renderPassInfo.renderPass = swapchain.getRenderPass();
  renderPassInfo.framebuffer = swapchain.getFramebuffer(imageIndex);

  renderPassInfo.renderArea.offset = {0, 0};
  renderPassInfo.renderArea.extent = swapChainExtent;

  std::array<VkClearValue, 2> clearValues{};
  clearValues[0].color = VK_CLEAR_COLOR_SRGB(10, 9, 40, 255);
  clearValues[1].depthStencil = {1.0f, 0};

  renderPassInfo.clearValueCount = static_cast<uint32_t>(clearValues.size());
  renderPassInfo.pClearValues = clearValues.data();

  vkCmdBeginRenderPass(commandBuffer, &renderPassInfo,
                       VK_SUBPASS_CONTENTS_INLINE);

  // dynamic state
  VkViewport viewport{};
  viewport.x = .0f;
  viewport.y = .0f;
  viewport.width = (float)swapChainExtent.width;
  viewport.height = (float)swapChainExtent.height;
  viewport.minDepth = .0f;
  viewport.maxDepth = 1.0f;
  vkCmdSetViewport(commandBuffer, 0, 1, &viewport);

  VkRect2D scissor{};
  scissor.offset = {0, 0};
  scissor.extent = swapChainExtent;
  vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

  DrawInfo drawInfoBlock{};
  drawInfoBlock.commandBuffer = commandBuffer;
  drawInfoBlock.pipelineLayout = blockPipeline.getPipelineLayout();
  drawInfoBlock.descriptorSet = descriptors.getSet(currentFrame);
  drawInfoBlock.currentFrame = currentFrame;
  drawInfoBlock.swapChainExtent = swapChainExtent;

  DrawInfo drawInfoFont = drawInfoBlock;
  drawInfoFont.pipelineLayout = fontPipeline.getPipelineLayout();

  DrawInfo drawInfoGrid = drawInfoBlock;
  drawInfoGrid.instanceCount = 32 * 2;
  drawInfoGrid.pipelineLayout = gridPipeline.getPipelineLayout();

  // ---- blocks ----
  blockPipeline.bind(commandBuffer);
  PushConstantC1 model{};
  model.data = glm::mat4(1.f);
  quadMesh.draw(drawInfoBlock, &model, sizeof(model));

  // ---- text (drawn last, on top of everything) ----
  fontPipeline.bind(commandBuffer);
  float aspect = float(swapChainExtent.width) / float(swapChainExtent.height);
  PushConstantC1 c1{};
  c1.data =
      glm::ortho(-aspect, aspect, -1.0f, 1.0f, 0.0f, 1.0f) *
      glm::translate(glm::mat4(1.f), glm::vec3(-aspect + .05f, -.85f, 0.f));
  font.draw(drawInfoFont, c1);

  // ---- grids ----
  gridPipeline.bind(commandBuffer);
  gridMesh.draw(drawInfoGrid, &model, sizeof(model));
  vkCmdEndRenderPass(commandBuffer);

  if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS) {
    throw std::runtime_error("failed to record command buffer!");
  }
}

void Application::cleanup() {
  vkDeviceWaitIdle(vkContext.device);

  // Destroy per-frame semaphores and fences
  for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
    vkDestroySemaphore(vkContext.device, imageAvailableSemaphores[i], nullptr);
    vkDestroyFence(vkContext.device, inFlightFences[i], nullptr);
  }

  // Destroy per-swapchain-image render-finished semaphores
  for (uint32_t i = 0; i < swapchain.getImageCount(); i++) {
    vkDestroySemaphore(vkContext.device, renderFinishedSemaphores[i], nullptr);
  }

  quadMesh.cleanup();
  gridMesh.cleanup();
  font.cleanup();
  blockTextures.cleanup();

  for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
    utils::destroyBuffer(vkContext, uniformBuffers[i]);
  }

  blockPipeline.cleanup();
  fontPipeline.cleanup();
  gridPipeline.cleanup();
  descriptors.cleanup();

  FT_Done_FreeType(ft);

  swapchain.cleanup();
  device.cleanup(); // also destroys the command pool
  window.cleanup();

  std::cout << "Byeeeee :)" << std::endl;
}

Application::~Application() {}
