#include <LightEngine.hpp>
#include <audio/AudioDevice.hpp>
#include <gl/ShaderLoader.hpp>
#include <gl/ShaderPrograms.hpp>
#include <input/Keyboard.hpp>
#include <input/Mouse.hpp>
#include <texture/TextureUtil.hpp>
#include <util/Logger.hpp>
#include <util/PathUtil.hpp>
#include <util/math/MathUtils.hpp>

#include <exception>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>

namespace bl {

LightEngine            *LightEngine::_instance = nullptr;
static std::vector<int> fpsHistory;
float                   alphaBuffer;

LightEngine::LightEngine(RunArgs runArgs)
    : runDirectory(runArgs.directories.runDir),
      _runArgs(std::move(runArgs)),
      _window(this, _runArgs.windowSettings, "Untitled"),
      _is64Bit(this->checkIs64Bit()),
      _running(true),
      _windowFocused(false),
      _shouldStop(false),
      _isFullscreen(runArgs.windowSettings.fullscreen),
      _timer() {
	_instance = this;

	_drawContext = std::make_shared<DrawContext>(&_window);
	_framebuffer = std::make_shared<WindowFramebuffer>(_window.framebufferWidth(), _window.framebufferHeight());

	_window.framerateLimit(this->getMaxFPS());
	_window.phase("Startup");
	_window.logOnGlError();
	_window.phase("Post startup");
	PathUtil::setResourceDir(_runArgs.directories.resourceDir);
}

void LightEngine::initialize() {
	this->shaderSource(PathUtil::resolveResource(std::string("./shaders")));
	try {
		ShaderPrograms::init();
	} catch (std::runtime_error &ex) {
		LOG_ERROR(std::string("Failed to initialize: ") + ex.what());
		exit(-1);
	}

	if (!AudioDevice::getInstance().init()) {
		LOG_WARN("AudioDevice failed to initialize");
	}

	_antiAliasing.resize(_window.framebufferWidth(), _window.framebufferHeight());
	_drawContext->init();
	_framebuffer->initFbo(_window.framebufferWidth(), _window.framebufferHeight());
	_window.onMouseDown(&LightEngine::onMouseDown);
	_window.onMouseUp(&LightEngine::onMouseUp);
	this->onWindowFocusChanged(true);
}

void LightEngine::sync(int targetRate, double &lastTime, Timer &timer) {
	double now           = timer.getTime();
	float  targetTime    = 1.0f / targetRate;
	double timeRemaining = targetTime - (now - lastTime);

	while (timeRemaining > 0.002) {
		std::this_thread::sleep_for(std::chrono::milliseconds(1));
		now           = timer.getTime();
		timeRemaining = targetTime - (now - lastTime);
	}

	while (timeRemaining > 0.0) {
		std::this_thread::yield();
		now           = timer.getTime();
		timeRemaining = targetTime - (now - lastTime);
	}

	lastTime = timer.getTime();
}

bool LightEngine::getFullscreen() {
	return _isFullscreen;
}

void LightEngine::setFullscreen(bool fullscreen) {
	_isFullscreen = fullscreen;
}

bool LightEngine::getEnableVsync() {
	return _window.isVsyncEnabled();
}

int LightEngine::getFPS() {
	return _timer.getFPS();
}

int LightEngine::getUPS() {
	return _timer.getUPS();
}

int LightEngine::getMaxFPS() {
	return _targetFPS;
}

int LightEngine::getMaxUPS() {
	return _targetUPS;
}

void LightEngine::setMaxFPS(int fps) {
	_targetFPS = fps;
}

void LightEngine::setMaxUPS(int ups) {
	_targetUPS = ups;
}

void LightEngine::shouldRenderAsync(bool bl) {
	_renderAsync = bl;
}

std::string LightEngine::getWindowTitle() {
	return _window.title();
}

void LightEngine::setWindowTitle(std::string title) {
	_window.title(std::move(title));
}

std::shared_ptr<WindowFramebuffer> LightEngine::framebuffer() {
	return _framebuffer;
}

std::shared_ptr<DrawContext> LightEngine::drawContext() {
	return _drawContext;
}

bool LightEngine::forcesUnicodeFont() const {
	return false;
}

int LightEngine::framerateLimit() {
	return _targetFPS;
}

void LightEngine::onResolutionChanged() {
	int i = _window.calculateScaleFactor(2, this->forcesUnicodeFont());
	_window.scaleFactor(i);
	_framebuffer->resize(_window.framebufferWidth(), _window.framebufferHeight());
	_antiAliasing.resize(_window.framebufferWidth(), _window.framebufferHeight());

	for (auto &screen : _screenStack) {
		screen->resize(_framebuffer->width(), _framebuffer->height());
	}
}

bool LightEngine::is64Bit() {
	return _is64Bit;
}

std::thread::id LightEngine::getThread() {
	return std::this_thread::get_id();
}

bool LightEngine::isWindowFocused() {
	return _windowFocused;
}

void LightEngine::onWindowFocusChanged(bool focused) {
	_windowFocused = focused;
}

bool LightEngine::isCursorEntered() {
	return _cursorEntered;
}

void LightEngine::onCursorEnterChanged() {
	_cursorEntered = _window.cursorEnterState();
}

void LightEngine::onCursorPosChanged() {
	_mouseX = _window.mouseX();
	_mouseY = _window.mouseY();
}

const Window &LightEngine::window() const {
	return _window;
}

Window &LightEngine::window() {
	return _window;
}

GuiNavigationType LightEngine::getNavigationType() {
	return GuiNavigationType::NONE;
}

void LightEngine::stop() {
	LOG_INFO("Stopping LightEngine...");
	if (!_screenStack.empty()) {
		_screenStack.back()->removed();
		_screenStack.pop_back();
	}
	_running = false;
	this->close();
}

void LightEngine::close() {
	AudioDevice::getInstance().shutdown();
	try {
		_framebuffer->terminate();
	} catch (std::exception ex) {
		LOG_ERROR(std::string("Failed to terminate framebuffer: ") + ex.what());
		throw ex;
	}

	_window.close();
}

void LightEngine::setAAMode(AAMode mode) {
	_antiAliasing.resize(_window.framebufferWidth(), _window.framebufferHeight());
	_antiAliasing.setMode(mode);
}

void LightEngine::setMSAASamples(int samples) {
	_antiAliasing.setMSAASamples(samples);
}

void LightEngine::beginSceneAA(Camera *camera) {
	if (_antiAliasing.mode() == AAMode::None)
		return;
	_antiAliasing.begin(camera);
	_sceneAAActive_ = true;
}

void LightEngine::endSceneAA() {
	if (!_sceneAAActive_)
		return;
	_antiAliasing.end(_window.width(), _window.height());
	_sceneAAActive_ = false;
}

void LightEngine::presentFrame() {
	const int    dstW = _window.width();
	const int    dstH = _window.height();
	const AAMode mode = _antiAliasing.mode();

	if (mode == AAMode::None) {
		_framebuffer->drawFramebufferToScreen();
		return;
	}

	if (mode == AAMode::FXAA || mode == AAMode::MSAA_FXAA) {
		_antiAliasing.presentColorTexture(_framebuffer->getTexture(), _framebuffer->width(), _framebuffer->height(), dstW, dstH);
		return;
	}

	if (_sceneAAActive_) {
		this->endSceneAA();
	}
	_framebuffer->drawFramebufferToScreen();
}

void LightEngine::run() {
	if (_renderAsync)
		this->runMultiThread();
	else
		this->runSingleThread();
}

void LightEngine::runSingleThread() {
	float  delta;
	float  accumulator = 0.0f;
	float  interval    = 1.0f;
	double lastTime;

	this->onResolutionChanged();

	try {
		interval = 1.0f / static_cast<float>(_targetUPS > 0 ? _targetUPS : 1);

		while (_running && !_window.shouldClose()) {
			delta = _timer.getDelta();
			if (delta > 0.25f)
				delta = 0.25f;
			accumulator += delta;
			lastTime = _timer.getTime();

			while (accumulator >= interval) {
				this->update(1 / (float)_timer.getUPS());
				_timer.updateUPS();
				accumulator -= interval;
			}

			_window.pollEvents();

			Keyboard::update(_window.handle());
			Mouse::update(_window.handle());

			try {
				this->render(delta);
			} catch (const std::exception &ex) {
				throw std::runtime_error(std::string("Render Exception: ") + ex.what());
			}

			_timer.updateFPS();
			_timer.update();
			_window.swapBuffers();
			if (!_window.isVsyncEnabled())
				this->sync(_targetFPS, lastTime, _timer);
			if (_shouldStop)
				this->stop();
		}
	} catch (const std::exception &ex) {
		throw std::runtime_error(std::string("Thrown Exception: ") + ex.what());
	}
}

void LightEngine::runMultiThread() {
	double lastTime;
	this->onResolutionChanged();

	std::thread updateThread(&LightEngine::runUpdateLoop, this);

	try {
		while (_running && !_window.shouldClose()) {
			lastTime = _timer.getTime();
			_window.pollEvents();
			Keyboard::update(_window.handle());
			Mouse::update(_window.handle());

			try {
				this->render(_timer.getDelta());
			} catch (const std::exception &ex) {
				_running = false;
				if (updateThread.joinable())
					updateThread.join();
				throw std::runtime_error(std::string("Render Exception: ") + ex.what());
			}

			_timer.updateFPS();
			_timer.update();
			_window.swapBuffers();

			if (!_window.isVsyncEnabled())
				this->sync(_targetFPS, lastTime, _timer);
			if (_shouldStop)
				_running = false;
		}
	} catch (const std::exception &ex) {
		_running = false;
		if (updateThread.joinable())
			updateThread.join();
		throw std::runtime_error(std::string("Thrown Exception: ") + ex.what());
	}

	_running = false;
	if (updateThread.joinable())
		updateThread.join();
	this->stop();
}

void LightEngine::runUpdateLoop() {
	Timer  updateTimer;
	int    updateRate          = _targetUPS > 0 ? _targetUPS : 1;
	double localLastUpdateTime = updateTimer.getTime();

	try {
		while (_running) {
			this->update(updateTimer.getDelta());
			_timer.updateUPS();
			this->sync(updateRate, localLastUpdateTime, updateTimer);
		}
	} catch (const std::exception &ex) {
	}
}

void LightEngine::update(float delta) {
	_lastUpdateDelta.store(delta, std::memory_order_relaxed);

	for (auto &cb : _updateCallbacks)
		cb.second(delta);

	if (_screenStack.empty())
		return;

	for (auto it = _screenStack.rbegin(); it != _screenStack.rend(); ++it) {
		Screen *screen = it->get();
		if (!screen)
			continue;

		screen->update(delta);
		if (screen->shouldPause())
			break;
	}
}

void LightEngine::render(float delta) {
	if (!_framebuffer->isValid())
		return;
	if (_framebuffer->width() < 1 || _framebuffer->height() < 1)
		return;

	_window.phase("Render");
	_drawContext->setProjection(_framebuffer->width(), _framebuffer->height());

	try {
		_framebuffer->beginWrite(true);
		for (auto &cb : _renderCallbacks)
			cb.second(*_drawContext.get(), _mouseX, _mouseY, delta);
		for (auto &screen : _screenStack)
			screen->render(*_drawContext.get(), _mouseX, _mouseY, delta);
		if (_runArgs.useDebug)
			this->drawDebug(delta, _lastUpdateDelta.load(std::memory_order_relaxed));
		_drawContext->flushAllBatches();
		_framebuffer->endWrite();
	} catch (const std::exception &ex) {
		LOG_ERROR(std::string("Framebuffer render failed") + ex.what());
		return;
	}

	this->presentFrame();
	_drawContext->setProjection(_window.width(), _window.height());
	_frames++;
	std::this_thread::yield();
	_window.phase("Post render");
}

void LightEngine::drawDebug(float deltaFPS, float deltaUPS) {
	int fps  = _timer.getFPS();
	int ups  = _timer.getUPS();
	int time = static_cast<int>(_timer.getTime());

	std::string posStr     = "X: " + std::to_string(static_cast<int>(_mouseX)) + " Y: " + std::to_string(static_cast<int>(_mouseY));
	float       textWidth  = _drawContext->getDebugTextWidth(posStr);
	float       textHeight = _drawContext->getDebugTextHeight(posStr);
	int         w          = _window.width();
	int         h          = _window.height();

	int _x;
	int _y;

	if (fpsHistory.empty() || fpsHistory.back() != fps) {
		fpsHistory.push_back(fps);
		if (fpsHistory.size() > 500) {
			fpsHistory.erase(fpsHistory.begin());
		}

		int sum = 0;
		for (int val : fpsHistory)
			sum += val;
		_avgFPS = sum / fpsHistory.size();
	}

	if (_frames % 500 == 0 && fps > 0) {
		_maxFPS = fps;
		_minFPS = fps;
	} else if (fps > 0) {
		_maxFPS = std::max(_maxFPS, fps);
		_minFPS = (_minFPS == 0) ? fps : std::min(_minFPS, fps);
	}

	_drawContext->setTransparent(true);
	_drawContext->drawDebugText(5, 5,
	                                 "Context: " + _window.context() +
	                                     "\nFPS: " + std::to_string(fps) + " | UPS: " + std::to_string(ups) +
	                                     "\nMax FPS: " + std::to_string(_maxFPS) + " | Avg FPS: " + std::to_string(_avgFPS) + " | Min FPS: " + std::to_string(_minFPS) +
	                                     "\nFrames Count: " + std::to_string(_frames) + "\nRun Time: " + std::to_string(time) + " | Delta FPS: " + std::to_string(deltaFPS) + " | Delta UPS: " + std::to_string(deltaUPS));

	_x = MathUtils::clamp((int)_mouseX, 0, (int)(w - textWidth + 6));
	_y = MathUtils::clamp((int)_mouseY, 0, (int)(h - textHeight + 6));

	if (this->isCursorEntered()) {
		_drawContext->drawQuad(_x + 6, _y + 6, textWidth + 4, textHeight + 4, 0x55000000);
		_drawContext->drawDebugText(_x + 8, _y + 8, posStr);
	}
	_drawContext->setTransparent(false);
}

int LightEngine::addRenderCallback(RenderCallback cb) {
	_renderCallbacks[_renderCallback++] = std::move(cb);
	return _renderCallback;
}

void LightEngine::removeRenderCallback(int i) {
	_renderCallbacks.erase(i);
}

int LightEngine::addUpdateCallback(UpdateCallback cb) {
	_updateCallbacks[_updateCallback++] = std::move(cb);
	return _updateCallback;
}

void LightEngine::removeTickCallback(int i) {
	_updateCallbacks.erase(i);
}

void LightEngine::screen(std::unique_ptr<Screen> screen) {
	while (!_screenStack.empty()) {
		_screenStack.back()->removed();
		_screenStack.pop_back();
	}

	if (screen)
		this->pushScreen(std::move(screen));
}

void LightEngine::pushScreen(std::unique_ptr<Screen> screen) {
	if (!screen)
		return;

	if (!_screenStack.empty()) {
		_screenStack.back()->blur();
	}

	Screen *raw = screen.get();
	_screenStack.push_back(std::move(screen));
	raw->init(*this, _window.width(), _window.height());
	raw->onDisplayed();
}

void LightEngine::popScreen() {
	if (_screenStack.empty())
		return;

	_screenStack.back()->removed();
	_screenStack.pop_back();

	if (!_screenStack.empty()) {
		Screen *top = _screenStack.back().get();
		top->resize(_window.width(), _window.height());
		top->onDisplayed();
	}
}

Screen *LightEngine::screen() const {
	if (_screenStack.empty())
		return nullptr;
	return _screenStack.back().get();
}

size_t LightEngine::screenStackSize() const {
	return _screenStack.size();
}

void LightEngine::onMouseDown(int button, double xpos, double ypos) {
	LightEngine &engine = LightEngine::instance();
	engine._mouseX       = xpos;
	engine._mouseY       = ypos;
	if (!engine._screenStack.empty()) {
		engine._screenStack.back()->mouseClicked(xpos, ypos, button);
	}
}

void LightEngine::onMouseUp(int button, double xpos, double ypos) {
	LightEngine &engine = LightEngine::instance();
	engine._mouseX       = xpos;
	engine._mouseY       = ypos;
	if (!engine._screenStack.empty()) {
		engine._screenStack.back()->mouseReleased(xpos, ypos, button);
	}
}

void LightEngine::scheduleStop() {
	_shouldStop = true;
}

bool LightEngine::isRunning() const noexcept {
	return _running;
}

double LightEngine::timer() {
	return _timer.getTime();
}

void LightEngine::shaderSource(std::string path) {
	ShaderLoader::setShaderSource(path);
}

LightEngine &LightEngine::instance() noexcept {
	return *_instance;
}

bool LightEngine::checkIs64Bit() {
	return sizeof(void *) == 8;
}

} // namespace bl
