#pragma once

#include <functional>
#include <gui/widget/PressableWidget.hpp>

namespace bl {

struct ButtonWidget : public PressableWidget {
	ButtonWidget(int x, int y, int width, int height, const std::string &message, std::function<void(int button)> onPressCallback);
	virtual ~ButtonWidget() = default;

	void onPress(int button) override;
	void renderWidget(DrawContext &context, int mouseX, int mouseY) override;
};

} // namespace bl
