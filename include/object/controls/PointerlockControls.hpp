#pragma once

#include <object/Object3D.hpp>
#include <util/Window.hpp>
#include <util/math/MathUtils.hpp>

namespace bl {

using Lockfun   = std::function<void()>;
using Unlockfun = std::function<void()>;

class PointerlockControls {
  public:
	PointerlockControls(Object3D &camera, Window &window);
	~PointerlockControls() {
		dispose();
	}

	void connect();
	void disconnect();
	void dispose() {
		disconnect();
	};
	void direction(glm::vec3 v);
	void lock();
	void unlock();

	void onLock(Lockfun);
	void onUnlock(Unlockfun);
	void offLock(Lockfun);
	void offUnlock(Unlockfun);

	WindowMouseMovefun mouseMove = [this](double x, double y) {
		onMove(x, y);
	};

	WindowFocusfun focusChange = [this](int focused) {
		if (!isLocked)
			return;
		if (focused) {
			this->lock();
		} else {
			this->unlock();
		}
	};

	Object3D &object;
	Window   &window;
	float     minPolarAngle = 0;
	float     maxPolarAngle = (float)PI;

	bool      isLocked = false;
	glm::vec3 euler;

  private:
	void onMove(double dx, double dy);

	double _prevX           = 0.0;
	double _prevY           = 0.0;
	bool   _hasPreviousMove = false;
	float  _yaw             = 0.0f;
	float  _pitch           = 0.0f;

	std::vector<Lockfun>   lockListeners;
	std::vector<Unlockfun> unlockListeners;
};

} // namespace bl