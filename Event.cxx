#include "Event.h"
#include <chrono>

Event::Event() {}

void Event::init(const EventCreateInfo &createInfo) {
  window = createInfo.window;

  // the callbacks find us through the user pointer
  // (we must not move after this, which is fine since the Application is a
  // singleton)
  glfwSetWindowUserPointer(window, this);
  glfwSetKeyCallback(window, Event::keyPressedCallback);
  glfwSetCursorPosCallback(window, Event::cursorPositionCallback);
  glfwSetMouseButtonCallback(window, Event::mouseButtonCallback);

  glfwGetCursorPos(window, &mouseX, &mouseY);
}

void Event::keyPressedCallback(GLFWwindow *window, int key, int scancode,
                               int action, int mods) {
  if (action == GLFW_REPEAT || key < 0)
    return;
  Event *event = static_cast<Event *>(glfwGetWindowUserPointer(window));
  if (!event)
    return;

  event->keyDown[key] = (action == GLFW_PRESS);
}

void Event::cursorPositionCallback(GLFWwindow *window, double xpos,
                                   double ypos) {
  Event *event = static_cast<Event *>(glfwGetWindowUserPointer(window));
  if (!event)
    return;

  event->mouseX = xpos;
  event->mouseY = ypos;
}

void Event::mouseButtonCallback(GLFWwindow *window, int button, int action,
                                int mods) {
  if (action == GLFW_REPEAT || button < 0)
    return;
  Event *event = static_cast<Event *>(glfwGetWindowUserPointer(window));
  if (!event)
    return;

  event->mouseDown[button] = (action == GLFW_PRESS);
}

void Event::eventLoop() {
  static auto startingTime = std::chrono::high_resolution_clock::now();
  static auto lastTime = startingTime;

  auto currentTime = std::chrono::high_resolution_clock::now();
  timeElapsed_ms =
      std::chrono::duration<double, std::milli>(currentTime - startingTime)
          .count();

  auto delta = currentTime - lastTime;
  lastTime = currentTime;

  dt = std::chrono::duration<double, std::milli>(delta).count();
  glfwPollEvents();
}

bool Event::getKeyPressed(int key) { return keyDown[key]; }

bool Event::getMouseButtonPressed(int button) { return mouseDown[button]; }

const unsigned long long Event::getTimeElapsed_ms() { return timeElapsed_ms; }

Event::~Event() {}
