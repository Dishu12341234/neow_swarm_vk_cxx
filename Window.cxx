#include "Window.h"
#include <iostream>
#include <numeric>
#include <stdexcept>

Window::Window() {}

void Window::init(const WindowCreateInfo &createInfo) {
#ifdef GLFW_PLATFORM_X11
  if (createInfo.forceX11)
    glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
#endif

  if (!glfwInit())
    throw std::runtime_error("failed to init glfw");

  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  glfwWindowHint(GLFW_RESIZABLE, createInfo.resizable ? GLFW_TRUE : GLFW_FALSE);

  window = glfwCreateWindow(createInfo.width, createInfo.height,
                            createInfo.title, nullptr, nullptr);
  if (!window)
    throw std::runtime_error("failed to create window");

  // center the window on the primary monitor
  GLFWmonitor *monitor = glfwGetPrimaryMonitor();
  const GLFWvidmode *mode = glfwGetVideoMode(monitor);

  int monX, monY;
  glfwGetMonitorPos(monitor, &monX, &monY);

  glfwSetWindowPos(window, monX + (mode->width - createInfo.width) / 2,
                   monY + (mode->height - createInfo.height) / 2);

  if (createInfo.cursorDisabled)
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

  int w, h, fbw, fbh;
  glfwGetWindowSize(window, &w, &h);
  glfwGetFramebufferSize(window, &fbw, &fbh);
  std::cout << "Window: " << w << "x" << h << "\n";
  std::cout << "Framebuffer: " << fbw << "x" << fbh << "\n";

  dimensions.fbw = fbw;
  dimensions.fbh = fbh;
  dimensions.ww = w;
  dimensions.wh = h;

  int g = std::gcd(dimensions.fbw, dimensions.fbh);

  dimensions.cw = dimensions.fbw / g;
  dimensions.ch = dimensions.fbh / g;
}

bool Window::shouldClose() { return glfwWindowShouldClose(window); }

void Window::cleanup() {
  if (window != nullptr) {
    glfwDestroyWindow(window);
    window = nullptr;
  }
  glfwTerminate();
}

Window::~Window() {}
