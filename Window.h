#pragma once
#include "PassInfo.hpp"

class Window {
private:
  GLFWwindow *window{nullptr};
  ApplicationDimensions dimensions{};

public:
  Window();

  void init(const WindowCreateInfo &createInfo);

  bool shouldClose();
  GLFWwindow *getHandle() { return window; }
  const ApplicationDimensions &getDimensions() { return dimensions; }

  void cleanup();
  ~Window();
};
