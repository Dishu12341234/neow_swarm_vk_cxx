#include "Camera.h"

Camera::Camera() {}

void Camera::init(const CameraCreateInfo &createInfo) {
  cameraPos = createInfo.position;
  yaw = createInfo.yaw;
  pitch = createInfo.pitch;
  fov = createInfo.fov;
  nearPlane = createInfo.nearPlane;
  farPlane = createInfo.farPlane;
  sensitivity = createInfo.sensitivity;
  speed = createInfo.speed;
}

void Camera::update(UniformBufferObject &UBO, VkExtent2D &swapChainExtent,
                    Event &event) {
  if (firstUpdate) {
    lastX = event.mouseX;
    lastY = event.mouseY;
    firstUpdate = false;
  }

  double dx = (lastX - event.mouseX) * !locked;
  double dy = (lastY - event.mouseY) * !locked;

  lastX = event.mouseX;
  lastY = event.mouseY;

  yaw += dx * sensitivity;
  if (yaw >= 360)
    yaw -= 360;

  if (yaw < 0)
    yaw += 360;

  pitch += dy * sensitivity;
  pitch = glm::clamp(pitch, -89.9f, 89.9f);

  // Z-up forward vector from yaw/pitch
  forward.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
  forward.y = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
  forward.z = sin(glm::radians(pitch));
  forward = glm::normalize(forward);

  forwardFlat = glm::normalize(glm::vec3(forward.x, forward.y, 0.0f));
  left = glm::normalize(glm::cross(worldUp, forwardFlat));

  // ── movement ─────────────────────────────────────────────────────────────
  float distance = speed * static_cast<float>(event.dt);

  if (event.getKeyPressed(GLFW_KEY_W))
    cameraPos += forwardFlat * distance;
  if (event.getKeyPressed(GLFW_KEY_S))
    cameraPos -= forwardFlat * distance;
  if (event.getKeyPressed(GLFW_KEY_A))
    cameraPos += left * distance;
  if (event.getKeyPressed(GLFW_KEY_D))
    cameraPos -= left * distance;
  if (event.getKeyPressed(GLFW_KEY_SPACE))
    cameraPos += worldUp * distance;
  if (event.getKeyPressed(GLFW_KEY_LEFT_SHIFT))
    cameraPos -= worldUp * distance;

  // ── matrices ─────────────────────────────────────────────────────────────
  UBO.model = glm::mat4(1.f);
  UBO.view = glm::lookAt(cameraPos, cameraPos + forward, worldUp);

  UBO.proj = glm::perspective(
      glm::radians(fov), swapChainExtent.width / (float)swapChainExtent.height,
      nearPlane, farPlane);

  UBO.proj[1][1] *= -1;
}

Camera::~Camera() {}
