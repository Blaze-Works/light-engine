#pragma once

#include <util/Window.hpp>

namespace bl {

class WindowProvider {
  public:
	explicit WindowProvider(WindowEventHandler *eventHandler);
	Window createWindow(WindowSettings settings, std::string title);
	Window createWindow(WindowSettings settings);

  private:
	WindowEventHandler *_eventHandler;
};

} // namespace bl