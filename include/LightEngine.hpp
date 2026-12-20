#pragma once

#include <atomic>
#include <cstddef>
#include <string>
#include <thread>

#include <RunArgs.hpp>
#include <Timer.hpp>
#include <WindowEventHandler.hpp>
#include <gl/WindowFramebuffer.hpp>
#include <gui/navigation/GuiNavigationType.hpp>
#include <gui/screen/Screen.hpp>
#include <render/AntiAliasing.hpp>
#include <render/DrawContext.hpp>
#include <util/Window.hpp>

namespace bl {

using RenderCallback = std::function<void(DrawContext &, int, int, float)>;
using UpdateCallback = std::function<void(float)>;

class LightEngine : public WindowEventHandler {

  public:
	explicit LightEngine(RunArgs runArgs = RunArgs());

	const std::string runDirectory;

	void                               initialize();
	void                               sync(int targetRate, double &lastTime, Timer &timer);
	bool                               getFullscreen();
	void                               setFullscreen(bool fullscreen);
	bool                               getEnableVsync();
	int                                getFPS();
	int                                getUPS();
	int                                getMaxFPS();
	int                                getMaxUPS();
	void                               setMaxFPS(int fps);
	void                               setMaxUPS(int ups);
	std::string                        getWindowTitle();
	void                               setWindowTitle(std::string title);
	std::shared_ptr<WindowFramebuffer> framebuffer();
	std::shared_ptr<DrawContext>       drawContext();
	bool                               forcesUnicodeFont() const;
	int                                framerateLimit();
	void                               onResolutionChanged();
	bool                               is64Bit();
	std::thread::id                    getThread();
	bool                               isWindowFocused();
	void                               onWindowFocusChanged(bool focused);
	bool                               isCursorEntered();
	void                               onCursorEnterChanged();
	void                               onCursorPosChanged();
	const Window                      &window() const;
	Window                            &window();
	GuiNavigationType                  getNavigationType();
	static void                        onMouseDown(int button, double xpos, double ypos);
	static void                        onMouseUp(int button, double xpos, double ypos);
	void                               stop();
	void                               close();
	void                               run();
	int                                addRenderCallback(RenderCallback cb);
	void                               removeRenderCallback(int i);
	int                                addUpdateCallback(UpdateCallback cb);
	void                               removeTickCallback(int i);
	void                               scheduleStop();
	void                               screen(std::unique_ptr<Screen> screen);
	void                               pushScreen(std::unique_ptr<Screen> screen);
	void                               popScreen();
	Screen                            *screen() const;
	size_t                             screenStackSize() const;
	[[nodiscard]] bool                 isRunning() const noexcept;
	void                               shouldRenderAsync(bool bl);
	double                             timer();
	void                               shaderSource(std::string path);

	AntiAliasing &antiAliasing() {
		return _antiAliasing;
	}
	const AntiAliasing &antiAliasing() const {
		return _antiAliasing;
	}
	void   setAAMode(AAMode mode);
	void   setMSAASamples(int samples);
	AAMode getAAMode() const {
		return _antiAliasing.mode();
	}
	void beginSceneAA(Camera *camera = nullptr);
	void endSceneAA();

	static LightEngine &instance() noexcept;

  private:
	void update(float delta);
	void render(float delta);
	void runUpdateLoop();
	void runSingleThread();
	void runMultiThread();
	void drawDebug(float deltaFPS, float deltaUPS);
	void presentFrame();

	RunArgs                              _runArgs;
	Window                               _window;
	std::shared_ptr<WindowFramebuffer>   _framebuffer;
	std::shared_ptr<DrawContext>         _drawContext;
	std::vector<std::unique_ptr<Screen>> _screenStack;
	AntiAliasing                         _antiAliasing;
	bool                                 _sceneAAActive_ = false;

	const bool         _is64Bit;
	std::atomic<bool>  _running;
	std::atomic<float> _lastUpdateDelta{0.0f};
	bool               checkIs64Bit();
	bool               _windowFocused;
	std::atomic<bool>  _shouldStop;
	bool               _isFullscreen;
	bool               _cursorEntered;
	bool               _renderAsync = false;
	double             _mouseX      = 0.0;
	double             _mouseY      = 0.0;
	int                _targetFPS   = -1;
	int                _targetUPS   = 20;

	int                           _renderCallback = 0;
	int                           _updateCallback = 0;
	std::map<int, RenderCallback> _renderCallbacks;
	std::map<int, UpdateCallback> _updateCallbacks;

	int                 _maxFPS = 0;
	int                 _avgFPS = 0;
	int                 _minFPS = 0;
	int                 _frames = 0;
	static LightEngine *_instance;

  protected:
	Timer _timer;
};

} // namespace bl
