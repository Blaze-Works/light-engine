#pragma once

#include <gui/navigation/NavigationDirection.hpp>

namespace bl {

struct GuiNavigation {
	virtual ~GuiNavigation() = default;
};

class GuiNavigationArrow : public GuiNavigation {
public:
	explicit GuiNavigationArrow(const NavigationDirection& direction);
	const NavigationDirection& direction() const { return _direction; };

private:
	NavigationDirection _direction;
};

class GuiNavigationTab : public GuiNavigation {
public:
	explicit GuiNavigationTab(bool forward);
	const NavigationDirection& direction() const;
	bool forward() const { return _forward; };

private:
	bool _forward;
};

struct GuiNavigationDown : public GuiNavigation {
	GuiNavigationDown() = default;
	const NavigationDirection& direction() const;
};

} // namespace bl
