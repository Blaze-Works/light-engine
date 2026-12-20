#include <object/controls/PointerlockControls.hpp>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/matrix_decompose.hpp>
#include <glm/gtx/quaternion.hpp>

namespace bl {

static const float PI_2 = PI / 2.0f;

PointerlockControls::PointerlockControls(Object3D &camera, Window &window) : object(camera), window(window) {
	glm::vec3 initialEuler = this->object.euler();
	_yaw              = initialEuler.y;
	_pitch            = initialEuler.x;
}

void PointerlockControls::onMove(double x, double y) {
	if (!this->isLocked)
		return;

	if (!_hasPreviousMove) {
		_prevX           = x;
		_prevY           = y;
		_hasPreviousMove = true;
		return;
	}

	double dx = x - _prevX;
	double dy = y - _prevY;

	_yaw -= static_cast<float>(dx * 0.002);
	_pitch -= static_cast<float>(dy * 0.002);
	_pitch = MathUtils::clamp(_pitch, PI_2 - this->maxPolarAngle, PI_2 - this->minPolarAngle);

	glm::quat yawRotation   = glm::angleAxis(_yaw, glm::vec3(0.0f, 1.0f, 0.0f));
	glm::quat pitchRotation = glm::angleAxis(_pitch, glm::vec3(1.0f, 0.0f, 0.0f));
	this->object.setRotationFromQuaternion(glm::normalize(yawRotation * pitchRotation));

	_prevX = x;
	_prevY = y;
}

void PointerlockControls::connect() {
	this->window.onMouseMove(this->mouseMove);
	this->window.onFocus(this->focusChange);
}
void PointerlockControls::disconnect() {
	this->window.offMouseMove(this->mouseMove);
	this->window.offFocus(this->focusChange);
}

void PointerlockControls::lock() {
	if (this->isLocked)
		return;

	_hasPreviousMove = false;
	this->window.lockPointer();
	this->isLocked = true;
	for (auto l : this->lockListeners)
		l();
}

void PointerlockControls::unlock() {
	if (!this->isLocked)
		return;

	this->window.releasePointer();
	this->isLocked        = false;
	_hasPreviousMove = false;
	for (auto l : this->unlockListeners)
		l();
}

void PointerlockControls::onLock(Lockfun listener) {
	this->lockListeners.push_back(listener);
}

void PointerlockControls::onUnlock(Unlockfun listener) {
	this->unlockListeners.push_back(listener);
}

void PointerlockControls::offLock(Lockfun listener) {
	auto it = std::find_if(this->lockListeners.begin(), this->lockListeners.end(), [&listener](const Lockfun &fn) {
		using RawFnPtr = void(*);
		auto *lhs      = fn.target<RawFnPtr>();
		auto *rhs      = listener.target<RawFnPtr>();
		return lhs && rhs && (*lhs == *rhs);
	});

	if (it != this->lockListeners.end()) {
		this->lockListeners.erase(it);
	}
}

void PointerlockControls::offUnlock(Unlockfun listener) {
	auto it = std::find_if(this->unlockListeners.begin(), this->unlockListeners.end(), [&listener](const Unlockfun &fn) {
		using RawFnPtr = void(*);
		auto *lhs      = fn.target<RawFnPtr>();
		auto *rhs      = listener.target<RawFnPtr>();
		return lhs && rhs && (*lhs == *rhs);
	});

	if (it != this->unlockListeners.end()) {
		this->unlockListeners.erase(it);
	}
}

} // namespace bl
