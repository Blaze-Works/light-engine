#include <gui/widget/PressableWidget.hpp>

namespace bl {

PressableWidget::PressableWidget(int x, int y, int width, int height, const std::string& message): ClickableWidget(x, y, width, height, message) {}

void PressableWidget::onClick(double, double, int) {}

void PressableWidget::renderWidget(DrawContext& context, int , int) {
	int i = _active ? 0xFFD8D8D8 : 0xFFFFFFFF;
	this->drawMessage(context, *context.textRenderer, i);
	context.drawQuad(x(), y(), width(), height(), 0XFF080808);
}

void PressableWidget::onRelease(double mouseX, double mouseY, int button) {
	if (!_active || !_visible) return;
	bool releasedInside = mouseX >= x() && mouseY >= y() && mouseX < x() + width() && mouseY <y() + height();
	if (releasedInside) {
		this->onPress(button);
	}
}

void PressableWidget::drawMessage(DrawContext& context, TextRenderer& textRenderer, int color) {
	this->drawScrollableText(context, textRenderer, 2, color);
}

} // namespace bl
