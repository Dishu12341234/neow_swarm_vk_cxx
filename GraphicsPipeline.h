#ifndef H_GPIPE
#define H_GPIPE
#include "PassInfo.hpp"
#include <vector>

// One data driven pipeline. Instead of one subclass per pipeline (copy pasting
// 150 lines each time) everything that differs is in GraphicsPipelineCreateInfo.
// Viewport and scissor are dynamic -> set them in the command buffer.
class GraphicsPipeline {
private:
  VulkanContext vkContext{};

  VkPipelineLayout pipelineLayout{};
  VkPipeline graphicsPipeline{};

  VkShaderModule createShaderModule(const std::vector<char> &code);

public:
  GraphicsPipeline();

  void init(const GraphicsPipelineCreateInfo &createInfo);

  VkPipelineLayout getPipelineLayout() { return pipelineLayout; }
  VkPipeline getPipeline() { return graphicsPipeline; }

  void bind(VkCommandBuffer commandBuffer);

  void cleanup();
  ~GraphicsPipeline();
};
#endif
