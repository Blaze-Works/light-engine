#include <util/WindowProvider.hpp>

namespace bl {

WindowProvider::WindowProvider(WindowEventHandler* eventHandler) {
	_eventHandler = eventHandler;
}

Window WindowProvider::createWindow(WindowSettings settings, std::string title) {
	Window window(_eventHandler, settings, title);
	return window;
}

Window WindowProvider::createWindow(WindowSettings settings) {
	return this->createWindow(settings, "Untitled");
}

} // namespace bl