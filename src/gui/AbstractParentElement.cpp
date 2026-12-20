#include <gui/AbstractParentElement.hpp>

namespace bl {

AbstractParentElement::AbstractParentElement() = default;

bool AbstractParentElement::dragging() const {
	return _dragging;
}

void AbstractParentElement::dragging(bool dragging) {
	_dragging = dragging;
}

Element *AbstractParentElement::focused() const {
	return _focused;
}

void AbstractParentElement::focused(Element *focused) {
	if (focused != nullptr) {
		focused->focused(false);
	}

	if (focused != nullptr) {
		focused->focused(true);
	}

	_focused = focused;
}

} // namespace bl
