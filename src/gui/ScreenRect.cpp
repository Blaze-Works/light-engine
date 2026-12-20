#include <gui/ScreenRect.hpp>

#include <stdexcept>

namespace bl {

const ScreenRect* ScreenRect::_emptyRect = new ScreenRect(0, 0, 0, 0);

ScreenRect::ScreenRect(int sameAxis, int otherAxis, int width, int height): _position(sameAxis, otherAxis), _width(width), _height(height) {}

ScreenRect::ScreenRect(const ScreenPos& position, int width, int height): _position(position), _width(width), _height(height) {}

ScreenRect ScreenRect::empty() {
	return *_emptyRect;
}

ScreenRect ScreenRect::of(NavigationAxis axis, int sameAxisCoord, int otherAxisCoord, int sameAxisLength, int otherAxisLength) {
	ScreenRect* screenRect;
	switch (axis) {
		case NavigationAxis::HORIZONTAL: screenRect = new ScreenRect(sameAxisCoord, otherAxisCoord, sameAxisLength, otherAxisLength);
		case NavigationAxis::VERTICAL:   screenRect = new ScreenRect(otherAxisCoord, sameAxisCoord, otherAxisLength, sameAxisLength);
		default: throw std::runtime_error("Invalid axis");
	}

	return *screenRect;
}

ScreenRect ScreenRect::add(const NavigationDirection& direction) const {
	return ScreenRect(_position.add(direction), _width, _height);
}

int ScreenRect::length(NavigationAxis axis) const {
	int l;
	switch (axis) {
		case NavigationAxis::HORIZONTAL: l = _width;
		case NavigationAxis::VERTICAL:   l = _height;
		default: throw std::runtime_error("Invalid axis");
	}

	return l;
}

int ScreenRect::getBoundingCoordinate(const NavigationDirection& direction) const {
	NavigationAxis navigationAxis = getAxis(direction);
	return isPositive(direction) ? _position.getComponent(navigationAxis) + this->length(navigationAxis) - 1 : _position.getComponent(navigationAxis);
}

ScreenRect ScreenRect::getBorder(const NavigationDirection& direction) const {
	int i = this->getBoundingCoordinate(direction);
	NavigationAxis navigationAxis = getOther(getAxis(direction));
	int j = this->getBoundingCoordinate(getNegativeDirection(navigationAxis));
	int k = this->length(navigationAxis);
	return of(getAxis(direction), i, j, 1, k).add(direction);
}

bool ScreenRect::overlaps(const ScreenRect& other) const {
	return this->overlaps(other, NavigationAxis::HORIZONTAL) && this->overlaps(other, NavigationAxis::VERTICAL);
}

bool ScreenRect::overlaps(const ScreenRect& other, NavigationAxis axis) const {
	int i = this->getBoundingCoordinate(getNegativeDirection(axis));
	int j = other.getBoundingCoordinate(getNegativeDirection(axis));
	int k = this->getBoundingCoordinate(getPositiveDirection(axis));
	int l = other.getBoundingCoordinate(getPositiveDirection(axis));
	return std::max(i, j) <= std::min(k, l);
}

int ScreenRect::center(NavigationAxis axis) const {
	return (this->getBoundingCoordinate(getPositiveDirection(axis)) + this->getBoundingCoordinate(getNegativeDirection(axis))) / 2;
}

std::optional<ScreenRect> ScreenRect::intersection(const ScreenRect& other) const {
	int i = std::max(this->left(),   other.left());
	int j = std::max(this->top(),    other.top());
	int k = std::min(this->right(),  other.right());
	int l = std::min(this->bottom(), other.bottom());
	return (i < k && j < l) ? std::optional<ScreenRect>(ScreenRect(i, j, k - i, l - j)) : std::nullopt;
}

int ScreenRect::top() const {
	return _position.y();
}

int ScreenRect::bottom() const {
	return _position.y() + _height;
}

int ScreenRect::left() const {
	return _position.x();
}

int ScreenRect::right() const {
	return _position.x() + _width;
}

bool ScreenRect::contains(int x, int y) const {
	return x >= this->left() && x < this->right() && y >= this->top() && y < this->bottom();
}

const ScreenPos& ScreenRect::position() const {
	return _position;
}

int ScreenRect::width() const {
	return _width;
}

int ScreenRect::height() const {
	return _height;
}

}
