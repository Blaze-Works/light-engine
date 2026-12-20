#include <gui/widget/ButtonWidget.hpp>
#include <input/Mouse.hpp>

namespace bl {

ButtonWidget::ButtonWidget(int x, int y, int width, int height, const std::string &message, std::function<void(int button)> onPressCallback)
    : PressableWidget(x, y, width, height, message) {
	_onPressCallback = onPressCallback;
}

void ButtonWidget::onPress(int button) {
	if (_onPressCallback)
		_onPressCallback(button);
}

void ButtonWidget::renderWidget(DrawContext &context, int mouseX, int mouseY) {
	PressableWidget::renderWidget(context, mouseX, mouseY);
	if (isHovered()) {
		context.drawQuad(x(), y(), width(), height(), 0x08FFFFFF);
	}
}

} // namespace bl
