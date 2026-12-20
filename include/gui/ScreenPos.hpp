#pragma once

#include <gui/navigation/NavigationAxis.hpp>
#include <gui/navigation/NavigationDirection.hpp>

namespace bl {

class ScreenPos {
  public:
	ScreenPos(int x, int y);
	static ScreenPos of(NavigationAxis axis, int sameAxis, int otherAxis);
	ScreenPos        add(const NavigationDirection &direction) const;
	int              getComponent(NavigationAxis axis) const;
	int              x() const;
	int              y() const;

  private:
	int _x;
	int _y;
};

} // namespace bl
