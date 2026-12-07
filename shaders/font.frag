#version 450

layout(binding = 2) uniform sampler2D fontAtlas;

layout(location = 0) in vec2 fragUV;
layout(location = 0) out vec4 outColor;

void main() {
  // atlas is R8 (swizzled so r is in every channel) -> coverage
  float coverage = texture(fontAtlas, fragUV).r;
  outColor = vec4(1.0, 1.0, 1.0, coverage);
}
