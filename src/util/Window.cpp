#include <gl/glad.h>
#include <input/Keyboard.hpp>
#include <input/Mouse.hpp>
#include <string>
#include <util/Logger.hpp>
#include <util/Window.hpp>

#include <exception>

namespace bl {

double Window::_lastDrawTime       = 0.0;
bool   Window::_openGLContextAlive = false;

Window::Window(WindowEventHandler *eventHandler, WindowSettings settings, const std::string &title) {
	_eventHandler      = eventHandler;
	_title             = title;
	_width             = settings.width > 0 ? settings.width : 1;
	_height            = settings.height > 0 ? settings.height : 1;
	_framebufferWidth  = 0;
	_framebufferHeight = 0;
	_mouseX            = 0.0;
	_mouseY            = 0.0;
	_phase             = "";
	_framerateLimit    = 0;
	_vsync             = false;
	_fullscreen        = settings.fullscreen;
	_currentFullscreen = settings.fullscreen;
	_scaledWidth       = _width;
	_scaledHeight      = _height;
	_windowedX         = 0;
	_windowedY         = 0;
	_windowedWidth     = _width;
	_windowedHeight    = _height;
	_minimized         = false;
	_cursorEntered     = false;

	this->throwOnGlError();
	this->phase("Pre startup");

	LOG_INFO(std::string(settings.describe()));

	if (!glfwInit()) {
		LOG_ERROR("Failed to initialize GLFW");
		exit(-1);
	}

	glfwSetErrorCallback(throwGlError);

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
	_context = "3.3 Core";

	_handle = glfwCreateWindow(_width, _height, title.c_str(), nullptr, nullptr);
	if (! _handle) {
		LOG_ERROR("Failed to create GLFW window with 3.3 core profile, trying fallbacks...");

		// Fallback 1: try 3.3 without forcing core profile
		glfwDefaultWindowHints();
		glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
		glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
		 _context = "3.1";

		 _handle = glfwCreateWindow(_width, _height, title.c_str(), nullptr, nullptr);
	}

	if (! _handle) {
		LOG_ERROR("Fallback: trying OpenGL 2.1 compatibility profile...");
		glfwDefaultWindowHints();
		glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
		glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
		 _context = "2.1";

		 _handle = glfwCreateWindow(_width, _height, title.c_str(), nullptr, nullptr);
	}

	if (! _handle) {
		LOG_ERROR("Failed to create GLFW window after fallbacks");
		glfwTerminate();
		exit(-1);
	}

	glfwSetWindowUserPointer(_handle, this);
	glfwMakeContextCurrent(_handle);
	glfwShowWindow(_handle);

	if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
		LOG_ERROR("Failed to initialize GLAD");
		exit(-1);
	}
	Window::_openGLContextAlive = true;

	// Enable GL debug callbacks when available
	if (GLAD_GL_VERSION_4_3 || GLAD_GL_KHR_debug) {
		glEnable(GL_DEBUG_OUTPUT);
		glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
		glDebugMessageCallback([](GLenum source, GLenum type, GLuint id, GLenum, GLsizei length, const GLchar *message, const void *userParam) {
			(void)source;
			(void)type;
			(void)id;
			(void)length;
			(void)userParam;
			// Log all messages as errors for visibility
			LOG_ERROR(std::string("GL Debug: ") + message);
		},
		                       nullptr);
	}

	glViewport(0, 0, _width, _height);
	this->updateFramebufferSize();
	this->vsync(_vsync);
	this->setupCallbacks();
}

Window::~Window() {
	this->close();
}

bool Window::isOpenGLContextAlive() {
	return Window::_openGLContextAlive;
}

void Window::setupCallbacks() {
	glfwSetFramebufferSizeCallback(_handle, onFramebufferSizeChanged);
	glfwSetWindowPosCallback(_handle, onWindowPosChanged);
	glfwSetWindowSizeCallback(_handle, onWindowSizeChanged);
	glfwSetWindowFocusCallback(_handle, onWindowFocusChanged);
	glfwSetCursorEnterCallback(_handle, onCursorEnterChanged);
	glfwSetWindowIconifyCallback(_handle, onMinimizeChanged);
	glfwSetMouseButtonCallback(_handle, onMouseButtonListeners);
	glfwSetKeyCallback(_handle, onKeyListeners);
	glfwSetCursorPosCallback(_handle, onMouseMoveListeners);
	glfwSetScrollCallback(_handle, onMouseWheelListeners);
}

void Window::phase(const std::string phase) {
	_phase = phase;
}

void Window::pos(int x, int y) {
	glfwSetWindowPos(_handle, x, y);
}

void Window::updateFramebufferSize() {
	int is[1] = {};
	int js[1] = {};
	glfwGetFramebufferSize(_handle, is, js);
	_framebufferWidth  = is[0] > 0 ? is[0] : 1;
	_framebufferHeight = js[0] > 0 ? js[0] : 1;
}

void Window::setIconFromFile() {
}

void Window::setIconFromResource() {
}

void Window::setIcon() {
}

void Window::lockPointer() {
	glfwSetInputMode(_handle, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}

void Window::releasePointer() {
	glfwSetInputMode(_handle, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
}

void Window::framerateLimit(int framerateLimit) {
	_framerateLimit = framerateLimit;
}

const std::string& Window::title() {
	return _title;
}

const std::string& Window::context() const {
	return _context;
}

void Window::title(const std::string &title) {
	_title = title;
	glfwSetWindowTitle(_handle, _title.c_str());
}

GLFWwindow *Window::handle() const {
	return _handle;
}

int Window::framebufferWidth() {
	return _framebufferWidth;
}

int Window::framebufferHeight() {
	return _framebufferHeight;
}

void Window::framebufferWidth(int framebufferWidth) {
	_framebufferWidth = framebufferWidth;
}

void Window::framebufferHeight(int framebufferHeight) {
	_framebufferHeight = framebufferHeight;
}

int Window::width() {
	return _width;
}

int Window::height() {
	return _height;
}

int Window::scaledWidth() {
	return _scaledWidth;
}

int Window::scaledHeight() {
	return _scaledHeight;
}

int Window::x() {
	return _x;
}

int Window::y() {
	return _y;
}

float Window::aspectRatio() {
	return (float)_width / (float)_height;
}

bool Window::cursorEnterState() {
	return _cursorEntered;
}

double Window::mouseX() {
	return _mouseX;
}

double Window::mouseY() {
	return _mouseY;
}

bool Window::shouldClose() const {
	return glfwWindowShouldClose(_handle);
}

void Window::limitDisplayFPS(int fps) {
	double d = _lastDrawTime + 1.0 / (double)fps;
	double e;

	for (e = glfwGetTime(); e < d; e = glfwGetTime()) {
		glfwWaitEventsTimeout(d - e);
	}

	_lastDrawTime = e;
}

void Window::pollEvents() {
	glfwPollEvents();
}

void Window::swapBuffers() {
	if (_fullscreen != _currentFullscreen) {
		_currentFullscreen = _fullscreen;
		this->updateFullscreen(_vsync);
	}
	glfwSwapBuffers(_handle);
}

void Window::updateFullscreen(bool vsync) {
	try {
		this->updateWindowRegion();
		this->vsync(vsync);
		this->swapBuffers();
	} catch (std::exception e) {
	}
}

void Window::vsync(bool vsync) {
	_vsync = vsync;
	glfwSwapInterval((int)vsync);
}

bool Window::isVsyncEnabled() {
	return _vsync;
}

void Window::updateWindowRegion() {
	// bool bl = glfwGetWindowMonitor(_handle) != 0L;
	if (_fullscreen) {
		// Fullscreen mode not implemented.
	} else {
		_x      = _windowedX;
		_y      = _windowedY;
		_width  = _windowedWidth;
		_height = _windowedHeight;
		glfwSetWindowMonitor(_handle, 0L, _x, _y, _width, _height, -1);
	}
}

void Window::logOnGlError() {
	// No-op: placeholder for OpenGL error logging.
}

void Window::close() {
	if (_handle) {
		Window::_openGLContextAlive = false;
		glfwDestroyWindow(_handle);
		glfwTerminate();
		_handle = nullptr;
	}
}

void Window::throwOnGlError() {
	// No-op: placeholder before OpenGL initialization.
}

void Window::scaleFactor(double scaleFactor) {
	int i              = (int)((double)_framebufferWidth / scaleFactor);
	_scaledWidth  = (double)_framebufferWidth / scaleFactor > (double)i ? i + 1 : i;
	int j              = (int)((double)_framebufferHeight / scaleFactor);
	_scaledHeight = (double)_framebufferHeight / scaleFactor > (double)j ? j + 1 : j;
}

int Window::calculateScaleFactor(int guiScale, bool forceUnicodeFont) {
	int i;
	for (i = 1; i != guiScale && i < _framebufferWidth &&
	            i < _framebufferHeight && _framebufferWidth / (i * 1) >= 320 &&
	            _framebufferHeight / (i + 1) >= 240;
	     ++i) {
	}

	if (forceUnicodeFont && i % 2 != 0)
		++i;
	return i;
}

void Window::onFramebufferSizeChanged(GLFWwindow *window, int width, int height) {
	Window *self = static_cast<Window *>(glfwGetWindowUserPointer(window));
	if (self && self->_eventHandler) {
		self->_framebufferWidth  = width > 0 ? width : 1;
		self->_framebufferHeight = height > 0 ? height : 1;
		self->_eventHandler->onResolutionChanged();
	}
}

void Window::onWindowPosChanged(GLFWwindow *window, int x, int y) {
	Window *self = static_cast<Window *>(glfwGetWindowUserPointer(window));
	if (self) {
		self->_x = x;
		self->_y = y;
	}
}

void Window::onWindowSizeChanged(GLFWwindow *window, int width, int height) {
	Window *self = static_cast<Window *>(glfwGetWindowUserPointer(window));
	if (self) {
		self->_width  = width > 0 ? width : 1;
		self->_height = height > 0 ? height : 1;
		self->updateFramebufferSize();
		self->_eventHandler->onResolutionChanged();

		for (WindowResizefun l : self->_resizeListeners)
			l(self->_width, self->_height);
	}
}

void Window::onWindowFocusChanged(GLFWwindow *window, int focused) {
	Window *self = static_cast<Window *>(glfwGetWindowUserPointer(window));
	if (self) {
		if (self->_eventHandler) {
			self->_eventHandler->onWindowFocusChanged(focused != 0);
		}

		for (WindowFocusfun l : self->_focusListeners)
			l(focused);
	}
}

void Window::onCursorEnterChanged(GLFWwindow *window, int entered) {
	Window *self = static_cast<Window *>(glfwGetWindowUserPointer(window));
	if (self) {
		self->_cursorEntered = entered != 0;
		if (self->_eventHandler) {
			self->_eventHandler->onCursorEnterChanged();
		}
	}
}

void Window::onCursorPosChanged(GLFWwindow *window, double mouseX, double mouseY) {
	Window *self = static_cast<Window *>(glfwGetWindowUserPointer(window));
	if (self) {
		self->_mouseX = mouseX;
		self->_mouseY = mouseY;
		if (self->_eventHandler) {
			self->_eventHandler->onCursorPosChanged();
		}
	}
}

void Window::onMinimizeChanged(GLFWwindow *window, int minimized) {
	Window *self = static_cast<Window *>(glfwGetWindowUserPointer(window));
	if (self) {
		self->_minimized = minimized != 0;
	}
}

void Window::onMouseButtonListeners(GLFWwindow *window, int button, int action, int mods) {
	Window *self = static_cast<Window *>(glfwGetWindowUserPointer(window));

	if (self) {
		double xpos[1];
		double ypos[1];
		glfwGetCursorPos(window, xpos, ypos);

		if (action == GLFW_PRESS) {
			for (WindowMouseDownfun l : self->_mouseDownListeners)
				l(button, xpos[0], ypos[0]);
		} else if (action == GLFW_RELEASE) {
			for (WindowMouseUpfun l : self->_mouseUpListeners)
				l(button, xpos[0], ypos[0]);
		}
	}

	Mouse::mouseButtonCallback(window, button, action, mods);
}

void Window::onKeyListeners(GLFWwindow *window, int key, int scancode, int action, int mods) {
	Window *self = static_cast<Window *>(glfwGetWindowUserPointer(window));

	if (self) {
		if (action == GLFW_PRESS) {
			for (WindowKeyDownfun l : self->_keyDownListeners)
				l(key);
		} else if (action == GLFW_RELEASE) {
			for (WindowKeyUpfun l : self->_keyUpListeners)
				l(key);
		}
	}

	Keyboard::keyCallback(window, key, scancode, action, mods);
}

void Window::onMouseMoveListeners(GLFWwindow *window, double xpos, double ypos) {
	Window *self = static_cast<Window *>(glfwGetWindowUserPointer(window));
	if (self) {
		self->_mouseX = xpos;
		self->_mouseY = ypos;
		if (self->_eventHandler) {
			self->_eventHandler->onCursorPosChanged();
		}

		for (WindowMouseMovefun l : self->_mouseMoveListeners)
			l(xpos, ypos);
	}
}

void Window::onMouseWheelListeners(GLFWwindow *window, double xoffset, double yoffset) {
	Window *self = static_cast<Window *>(glfwGetWindowUserPointer(window));

	if (self) {
		for (WindowMouseScrollfun l : self->_mouseScrollListeners)
			l(xoffset, yoffset);
	}
}

void Window::clear() const {
	glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT);
}

void Window::throwGlError(int error, const char *description) {
	LOG_ERROR(std::string("GLFW Error (") + std::to_string(error) + ") " + description);
}

void Window::onKeyDown(WindowKeyDownfun listener) {
	_keyDownListeners.push_back(listener);
}

void Window::onKeyUp(WindowKeyUpfun listener) {
	_keyUpListeners.push_back(listener);
}

void Window::onMouseDown(WindowMouseDownfun listener) {
	_mouseDownListeners.push_back(listener);
}

void Window::onMouseMove(WindowMouseMovefun listener) {
	_mouseMoveListeners.push_back(listener);
}

void Window::onMouseUp(WindowMouseUpfun listener) {
	_mouseUpListeners.push_back(listener);
}

void Window::onMouseScroll(WindowMouseScrollfun listener) {
	_mouseScrollListeners.push_back(listener);
}

void Window::onResize(WindowResizefun listener) {
	_resizeListeners.push_back(listener);
}

void Window::onFocus(WindowFocusfun listener) {
	_focusListeners.push_back(listener);
}

void Window::offKeyDown(WindowKeyDownfun listener) {
	auto it = std::find_if(_keyDownListeners.begin(), _keyDownListeners.end(), [&listener](const WindowKeyDownfun &fn) {
		using RawFnPtr = void (*)(int);
		auto *lhs      = fn.target<RawFnPtr>();
		auto *rhs      = listener.target<RawFnPtr>();
		return lhs && rhs && (*lhs == *rhs);
	});

	if (it != _keyDownListeners.end()) {
		_keyDownListeners.erase(it);
	}
}

void Window::offKeyUp(WindowKeyUpfun listener) {
	auto it = std::find_if(_keyUpListeners.begin(), _keyUpListeners.end(), [&listener](const WindowKeyUpfun &fn) {
		using RawFnPtr = void (*)(int);
		auto *lhs      = fn.target<RawFnPtr>();
		auto *rhs      = listener.target<RawFnPtr>();
		return lhs && rhs && (*lhs == *rhs);
	});

	if (it != _keyUpListeners.end()) {
		_keyUpListeners.erase(it);
	}
}

void Window::offMouseDown(WindowMouseDownfun listener) {
	auto it = std::find_if(_mouseDownListeners.begin(), _mouseDownListeners.end(), [&listener](const WindowMouseDownfun &fn) {
		using RawFnPtr = void (*)(int, double, double);
		auto *lhs      = fn.target<RawFnPtr>();
		auto *rhs      = listener.target<RawFnPtr>();
		return lhs && rhs && (*lhs == *rhs);
	});

	if (it != _mouseDownListeners.end()) {
		_mouseDownListeners.erase(it);
	}
}

void Window::offMouseMove(WindowMouseMovefun listener) {
	auto it = std::find_if(_mouseMoveListeners.begin(), _mouseMoveListeners.end(), [&listener](const WindowMouseMovefun &fn) {
		using RawFnPtr = void (*)(double, double);
		auto *lhs      = fn.target<RawFnPtr>();
		auto *rhs      = listener.target<RawFnPtr>();
		return lhs && rhs && (*lhs == *rhs);
	});

	if (it != _mouseMoveListeners.end()) {
		_mouseMoveListeners.erase(it);
	}
}

void Window::offMouseUp(WindowMouseUpfun listener) {
	auto it = std::find_if(_mouseUpListeners.begin(), _mouseUpListeners.end(), [&listener](const WindowMouseUpfun &fn) {
		using RawFnPtr = void (*)(int, double, double);
		auto *lhs      = fn.target<RawFnPtr>();
		auto *rhs      = listener.target<RawFnPtr>();
		return lhs && rhs && (*lhs == *rhs);
	});

	if (it != _mouseUpListeners.end()) {
		_mouseUpListeners.erase(it);
	}
}

void Window::offMouseScroll(WindowMouseScrollfun listener) {
	auto it = std::find_if(_mouseScrollListeners.begin(), _mouseScrollListeners.end(), [&listener](const WindowMouseScrollfun &fn) {
		using RawFnPtr = void (*)(double, double);
		auto *lhs      = fn.target<RawFnPtr>();
		auto *rhs      = listener.target<RawFnPtr>();
		return lhs && rhs && (*lhs == *rhs);
	});

	if (it != _mouseScrollListeners.end()) {
		_mouseScrollListeners.erase(it);
	}
}

void Window::offResize(WindowResizefun listener) {
	auto it = std::find_if(_resizeListeners.begin(), _resizeListeners.end(), [&listener](const WindowResizefun &fn) {
		using RawFnPtr = void (*)(double, double);
		auto *lhs      = fn.target<RawFnPtr>();
		auto *rhs      = listener.target<RawFnPtr>();
		return lhs && rhs && (*lhs == *rhs);
	});

	if (it != _resizeListeners.end()) {
		_resizeListeners.erase(it);
	}
}

void Window::offFocus(WindowFocusfun listener) {
	auto it = std::find_if(_focusListeners.begin(), _focusListeners.end(), [&listener](const WindowFocusfun &fn) {
		using RawFnPtr = void (*)(int);
		auto *lhs      = fn.target<RawFnPtr>();
		auto *rhs      = listener.target<RawFnPtr>();
		return lhs && rhs && (*lhs == *rhs);
	});

	if (it != _focusListeners.end()) {
		_focusListeners.erase(it);
	}
}

} // namespace bl
