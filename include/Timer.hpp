#pragma once

#include <atomic>

namespace bl {

class Timer {
  private:
	double _lastLoopTime;
	float  _timeCount = 0.0f;

	std::atomic<int> _fpsCount{0};
	std::atomic<int> _upsCount{0};
	std::atomic<int> _fps{0};
	std::atomic<int> _ups{0};

  public:
	Timer() : _lastLoopTime(getTime()) {
	}
	double getTime();
	float  getDelta();
	void   updateFPS() {
        _fpsCount.fetch_add(1, std::memory_order_relaxed);
	}
	void updateUPS() {
		_upsCount.fetch_add(1, std::memory_order_relaxed);
	}
	void update();
	int  getFPS() {
        return _fps.load(std::memory_order_relaxed);
	}
	int getUPS() {
		return _ups.load(std::memory_order_relaxed);
	}
	double lastLoopTime() {
		return _lastLoopTime;
	}
};

} // namespace bl
