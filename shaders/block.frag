#version 450

layout(binding = 1) uniform sampler2DArray blockTextures;

layout(location = 0) in vec2 fragUV;
layout(location = 1) in float fragLayer;
layout(location = 2) in float fragBrightness;

layout(location = 0) out vec4 outColor;

void main() {
  vec4 texel = texture(blockTextures, vec3(fragUV, fragLayer));
  outColor = vec4(texel.rgb * fragBrightness, texel.a);
}
