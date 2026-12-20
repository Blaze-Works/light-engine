#pragma once

#include <WindowEventHandler.hpp>
#include <WindowSettings.hpp>

#include <GLFW/glfw3.h>
#include <functional>
#include <string>
#include <vector>

namespace bl {

using WindowKeyDownfun     = std::function<void(int keycode)>;
using WindowKeyUpfun       = std::function<void(int keycode)>;
using WindowMouseScrollfun = std::function<void(double xoffset, double yoffset)>;
using WindowMouseDownfun   = std::function<void(int button, double xpos, double ypos)>;
using WindowMouseMovefun   = std::function<void(double xpos, double ypos)>;
using WindowMouseUpfun     = std::function<void(int, double xpos, double ypos)>;
using WindowResizefun      = std::function<void(int width, int height)>;
using WindowFocusfun       = std::function<void(int focus)>;

class Window {

  public:
	Window(WindowEventHandler *eventHandler, WindowSettings settings, const std::string &title);
	~Window();

	static bool isOpenGLContextAlive();

	void        phase(const std::string phase);
	void        pos(int x, int y);
	void        setIconFromFile();
	void        setIconFromResource();
	void        setIcon();
	void        logGLError(int error, const char **description);
	void        logOnGlError();
	void        close();
	void        lockPointer();
	void        releasePointer();
	void        framerateLimit(int framerateLimit);
	const std::string& title();
	const std::string& context() const;
	void        title(const std::string &title);
	GLFWwindow *handle() const;
	int         framebufferWidth();
	int         framebufferHeight();
	void        framebufferWidth(int framebufferWidth);
	void        framebufferHeight(int framebufferHeight);
	int         width();
	int         height();
	int         scaledWidth();
	int         scaledHeight();
	int         x();
	int         y();
	float       aspectRatio();
	bool        cursorEnterState();
	double      mouseX();
	double      mouseY();
	bool        shouldClose() const;
	void        limitDisplayFPS(int fps);
	void        pollEvents();
	void        swapBuffers();
	void        updateFullscreen(bool vsync);
	bool        isVsyncEnabled();
	void        scaleFactor(double scaleFactor);
	int         calculateScaleFactor(int guiScale, bool forceUnicode);
	void        vsync(bool vsync);

	void onKeyDown(WindowKeyDownfun callback);
	void onKeyUp(WindowKeyUpfun callback);
	void onMouseDown(WindowMouseDownfun callback);
	void onMouseMove(WindowMouseMovefun callback);
	void onMouseUp(WindowMouseUpfun callback);
	void onMouseScroll(WindowMouseScrollfun callback);
	void onResize(WindowResizefun callback);
	void onFocus(WindowFocusfun callback);
	void offKeyDown(WindowKeyDownfun callback);
	void offKeyUp(WindowKeyUpfun callback);
	void offMouseDown(WindowMouseDownfun callback);
	void offMouseMove(WindowMouseMovefun callback);
	void offMouseUp(WindowMouseUpfun callback);
	void offMouseScroll(WindowMouseScrollfun callback);
	void offResize(WindowResizefun callback);
	void offFocus(WindowFocusfun callback);

	double getScaleFactor();
	void   clear() const;

  private:
	GLFWwindow         *_handle;
	WindowEventHandler *_eventHandler;
	std::string         _title;
	std::string         _context;
	int                 _x;
	int                 _y;
	int                 _width;
	int                 _height;
	int                 _framebufferWidth;
	int                 _framebufferHeight;
	double              _mouseX;
	double              _mouseY;
	std::string         _phase;
	int                 _framerateLimit;
	bool                _vsync;
	bool                _fullscreen;
	bool                _currentFullscreen;
	int                 _scaledWidth;
	int                 _scaledHeight;
	int                 _windowedX;
	int                 _windowedY;
	int                 _windowedWidth;
	int                 _windowedHeight;
	bool                _minimized;
	bool                _cursorEntered;
	static bool         _openGLContextAlive;

	void setupCallbacks();
	void throwOnGlError();
	void updateFramebufferSize();
	void updateWindowRegion();

	std::vector<WindowKeyDownfun>     _keyDownListeners;
	std::vector<WindowKeyUpfun>       _keyUpListeners;
	std::vector<WindowMouseScrollfun> _mouseScrollListeners;
	std::vector<WindowMouseDownfun>   _mouseDownListeners;
	std::vector<WindowMouseMovefun>   _mouseMoveListeners;
	std::vector<WindowMouseUpfun>     _mouseUpListeners;
	std::vector<WindowResizefun>      _resizeListeners;
	std::vector<WindowFocusfun>       _focusListeners;

	static void onFramebufferSizeChanged(GLFWwindow *handle, int width, int height);
	static void onWindowPosChanged(GLFWwindow *handle, int x, int y);
	static void onWindowSizeChanged(GLFWwindow *handle, int widtg, int height);
	static void onWindowFocusChanged(GLFWwindow *handle, int focused);
	static void onCursorEnterChanged(GLFWwindow *handle, int entered);
	static void onCursorPosChanged(GLFWwindow *handle, double mouseX, double mouseY);
	static void onMinimizeChanged(GLFWwindow *handle, int minimized);
	static void onMouseButtonListeners(GLFWwindow *handle, int button, int action, int mods);
	static void onKeyListeners(GLFWwindow *handle, int key, int scancose, int action, int mods);
	static void onMouseMoveListeners(GLFWwindow *handle, double xpos, double ypos);
	static void onMouseWheelListeners(GLFWwindow *handle, double xoffset, double yoffset);

	static double _lastDrawTime;
	static void   throwGlError(int error, const char *description);
	static void   keyCallback(GLFWwindow *window, int key, int scancode, int action, int mods);
};

} // namespace bl
