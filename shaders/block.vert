#version 450

layout(binding = 0) uniform UniformBufferObject {
  mat4 model;
  mat4 view;
  mat4 proj;
} ubo;

layout(push_constant) uniform PushConstant {
  mat4 model;
} pc;

layout(location = 0) in vec3 inPos;
layout(location = 1) in vec2 inUV;
layout(location = 2) in float inLayer;
layout(location = 3) in float inBrightness;

layout(location = 0) out vec2 fragUV;
layout(location = 1) out float fragLayer;
layout(location = 2) out float fragBrightness;

void main() {
  gl_Position = ubo.proj * ubo.view * pc.model * vec4(inPos, 1.0);
  fragUV = inUV;
  fragLayer = inLayer;
  fragBrightness = inBrightness;
}
