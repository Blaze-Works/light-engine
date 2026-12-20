#pragma once

namespace bl {

struct WindowEventHandler {
	virtual ~WindowEventHandler() = default;

	virtual void onWindowFocusChanged(bool /*focused*/) {
	}
	virtual void onResolutionChanged() {
	}
	virtual void onCursorEnterChanged() {
	}
	virtual void onCursorPosChanged() {
	}
};

} // namespace bl
