#include <gui/navigation/GuiNavigation.hpp>

namespace bl {

GuiNavigationArrow::GuiNavigationArrow(const NavigationDirection &direction)
    : _direction(direction) {
}

GuiNavigationTab::GuiNavigationTab(bool forward)
    : _forward(forward) {
}

const NavigationDirection &GuiNavigationTab::direction() const {
	static NavigationDirection dir = NavigationDirection::DOWN;
	return dir;
}

const NavigationDirection &GuiNavigationDown::direction() const {
	static NavigationDirection dir = NavigationDirection::DOWN;
	return dir;
}

} // namespace bl
