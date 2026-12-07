#include "Application.h"
#include <cstdlib>
#include <iostream>
#include <stdexcept>

// for PID
#include <unistd.h>

int main(int argc, char const *argv[]) {
  pid_t pid = getpid();
  std::cout << "process ID: " << pid << std::endl;
  std::cout << "Process Name: " << argv[0] << std::endl;

  ApplicationCreateInfo createInfo{};
  createInfo.processName = argv[0];
  createInfo.window.title = "Vulkos";
  createInfo.window.forceX11 = true;
#ifndef NDEBUG
  createInfo.enableValidation = true;
#endif

  Application &application = Application::getInstance();
  try {
    application.init(createInfo);
    application.run();
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
