#version 450

layout(binding = 0) uniform UniformBufferObject {
  mat4 model;
  mat4 view;
  mat4 proj;
} ubo;

layout(push_constant) uniform PushConstant {
  mat4 model;
} pc;
//C1

mat4 rotationX( in float angle ) {
	return mat4(	1.0,		0,			0,			0,
			 		0, 	cos(angle),	-sin(angle),		0,
					0, 	sin(angle),	 cos(angle),		0,
					0, 			0,			  0, 		1);
}

mat4 rotationY( in float angle ) {
	return mat4(	cos(angle),		0,		sin(angle),	0,
			 				0,		1.0,			 0,	0,
					-sin(angle),	0,		cos(angle),	0,
							0, 		0,				0,	1);
}

mat4 rotationZ( in float angle ) {
	return mat4(	cos(angle),		-sin(angle),	0,	0,
			 		sin(angle),		cos(angle),		0,	0,
							0,				0,		1,	0,
							0,				0,		0,	1);
}

layout(location = 0) in vec3 pos;
layout(location = 1) in vec3 color;

layout(location = 0) out vec3 outColor;

void main() {
  int width = 32;
  mat4 r = mat4(1.f);
  const float PI = 3.14159265359;
  if (gl_InstanceIndex / width == 0)
    r= rotationZ(PI / 2.f);
  gl_Position = ubo.proj * ubo.view * pc.model * r * vec4(pos + vec3(0, gl_InstanceIndex % width - width / 2 + 1, 0), .5f);
  outColor = color;
  gl_PointSize = 2.f;
}
