#include <gui/ScreenPos.hpp>

#include <stdexcept>

namespace bl {

ScreenPos::ScreenPos(int x, int y)
    : _x(x), _y(y) {
}

ScreenPos ScreenPos::of(NavigationAxis axis, int sameAxis, int otherAxis) {
	ScreenPos *screenPos;
	switch (axis) {
	case NavigationAxis::HORIZONTAL:
		screenPos = new ScreenPos(sameAxis, otherAxis);
		break;
	case NavigationAxis::VERTICAL:
		screenPos = new ScreenPos(otherAxis, sameAxis);
		break;
	default:
		throw std::runtime_error("Invalid axis");
	}

	return *screenPos;
}

ScreenPos ScreenPos::add(const NavigationDirection &direction) const {
	ScreenPos *screenPos;
	switch (direction) {
	case NavigationDirection::DOWN:
		screenPos = new ScreenPos(_x, _y + 1);
		break;
	case NavigationDirection::UP:
		screenPos = new ScreenPos(_x, _y - 1);
		break;
	case NavigationDirection::LEFT:
		screenPos = new ScreenPos(_x - 1, _y);
		break;
	case NavigationDirection::RIGHT:
		screenPos = new ScreenPos(_x + 1, _y);
		break;
	default:
		throw std::runtime_error("Invalid direction");
	}

	return *screenPos;
}

int ScreenPos::getComponent(NavigationAxis axis) const {
	int pos;
	switch (axis) {
	case NavigationAxis::HORIZONTAL:
		pos = _x;
		break;
	case NavigationAxis::VERTICAL:
		pos = _y;
		break;
	default:
		throw std::runtime_error("Invalid axis");
	}

	return pos;
}

int ScreenPos::x() const {
	return _x;
}

int ScreenPos::y() const {
	return _y;
}

} // namespace bl
