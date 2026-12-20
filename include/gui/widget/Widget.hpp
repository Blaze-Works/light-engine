#pragma once

#include <functional>
#include <gui/ScreenRect.hpp>

namespace bl {

class ClickableWidget;

struct Widget {
	virtual ~Widget()                 = default;
	virtual void       x(int x)       = 0;
	virtual void       y(int y)       = 0;
	virtual int        x() const      = 0;
	virtual int        y() const      = 0;
	virtual int        width() const  = 0;
	virtual int        height() const = 0;
	virtual ScreenRect getNavigationFocus() const {
		return ScreenRect(x(), y(), width(), height());
	}
	virtual void setPosition(int _x, int _y) {
		x(_x);
		y(_y);
	}
	virtual void forEachChild(const std::function<void(ClickableWidget *)> &consumer) = 0;
};

} // namespace bl
