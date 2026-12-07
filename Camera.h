#ifndef CAMERA_H
#define CAMERA_H

#include "Event.h"
#include "PassInfo.hpp"

// Z-up free fly camera
// WASD to move, SPACE / LEFT SHIFT to go up / down, mouse to look
class Camera {
private:
  glm::vec3 cameraPos{0.f};
  glm::vec3 forward{1.f, 0.f, 0.f};
  glm::vec3 forwardFlat{1.f, 0.f, 0.f};
  glm::vec3 left{0.f, 1.f, 0.f};
  glm::vec3 worldUp{0.f, 0.f, 1.f};

  float pitch{0};
  float yaw{0};
  float speed{0};
  float sensitivity{0.1f};
  float fov{90.f};
  float nearPlane{0.025f};
  float farPlane{1000.f};

  double lastX{0};
  double lastY{0};
  bool firstUpdate{true};

public:
  bool locked = false; // true -> ignore mouse look (menus, inventory, ...)

  Camera();

  void init(const CameraCreateInfo &createInfo);

  void update(UniformBufferObject &UBO, VkExtent2D &swapChainExtent,
              Event &event);

  glm::vec3 getPosition() { return cameraPos; }

  ~Camera();
};

#endif
