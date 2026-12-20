#pragma once

#include <gui/navigation/NavigationDirection.hpp>

namespace bl {

enum class NavigationAxis {
	HORIZONTAL,
	VERTICAL
};

NavigationAxis      getOther(NavigationAxis axis);
NavigationDirection getPositiveDirection(NavigationAxis axis);
NavigationDirection getNegativeDirection(NavigationAxis axis);
NavigationDirection getDirection(NavigationAxis axis, bool positive);

} // namespace bl
