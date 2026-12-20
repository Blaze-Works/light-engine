#include <Timer.hpp>

#include <GLFW/glfw3.h>

namespace bl {

double Timer::getTime() {
	return glfwGetTime();
}

float Timer::getDelta() {
	double time        = this->getTime();
	float  delta       = static_cast<float>(time - _lastLoopTime);
	_lastLoopTime = time;
	_timeCount += delta;
	return delta;
}

void Timer::update() {
	if (_timeCount < 1.0f)
		return;

	_fps = _fpsCount.exchange(0, std::memory_order_relaxed);
	_ups = _upsCount.exchange(0, std::memory_order_relaxed);

	_timeCount -= 1.0f;
}

} // namespace bl
