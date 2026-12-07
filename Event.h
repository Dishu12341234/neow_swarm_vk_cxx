#ifndef EVENT_H
#define EVENT_H
#include "PassInfo.hpp"
#include <array>
#include <initializer_list>

class Event {
private:
  GLFWwindow *window{nullptr};
  std::array<bool, GLFW_KEY_LAST + 1> keyDown{};
  std::array<bool, GLFW_MOUSE_BUTTON_LAST + 1> mouseDown{};

  unsigned long long timeElapsed_ms = 0; // elapsed Time in millseconds

  static void keyPressedCallback(GLFWwindow *window, int key, int scancode,
                                 int action, int mods);
  static void mouseButtonCallback(GLFWwindow *window, int button, int action,
                                  int mods);
  static void cursorPositionCallback(GLFWwindow *window, double xpos,
                                     double ypos);

public:
  double dt{0};
  double mouseX{0}, mouseY{0};

  Event();
  void init(const EventCreateInfo &createInfo);

  void eventLoop();
  bool getKeyPressed(int key);
  bool getMouseButtonPressed(int button);

  const unsigned long long getTimeElapsed_ms();
  ~Event();
};

class KeyTracker {
  std::array<bool, GLFW_KEY_LAST + 1> prevState{};

public:
  // Call this once per frame AFTER all key checks
  void update(Event &event, std::initializer_list<int> keys) {
    for (int key : keys)
      prevState[key] = event.getKeyPressed(key);
  }

  bool justPressed(Event &event, int key) {
    return event.getKeyPressed(key) && !prevState[key];
  }

  bool justReleased(Event &event, int key) {
    return !event.getKeyPressed(key) && prevState[key];
  }
};

#endif
