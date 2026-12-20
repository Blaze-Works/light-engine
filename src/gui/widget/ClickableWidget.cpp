#include <LightEngine.hpp>
#include <gui/widget/ClickableWidget.hpp>
#include <util/math/MathUtils.hpp>

#include <algorithm>
#include <cmath>

namespace bl {

ClickableWidget::ClickableWidget(int x, int y, int width, int height, const std::string &message)
    : _width(width), _height(height), _x(x), _y(y), _message(message), _hovered(false), _pressed(false) {
}

int ClickableWidget::height() const {
	return _height;
}

void ClickableWidget::render(DrawContext &context, int mouseX, int mouseY, float) {
	if (!_visible)
		return;
	_hovered = this->isMouseOver(mouseX, mouseY);
	renderWidget(context, mouseX, mouseY);
}

void ClickableWidget::drawScrollableText(DrawContext &context, TextRenderer &textRenderer, const std::string &text, int startX, int startY, int endX, int endY, int color) {
	drawScrollableText(context, textRenderer, text, (startX + endX) / 2, startX, startY, endX, endY, color);
}

void ClickableWidget::drawScrollableText(DrawContext &context, TextRenderer &textRenderer, const std::string &text, int centerX, int startX, int startY, int endX, int endY, int color) {
	int i = textRenderer.width(text);
	int q = startY + endY;
	int j = (q - 9) / 2 + 1;
	int k = endX - startX;
	int l;
	if (i > k) {
		l        = i - k;
		double d = LightEngine::instance().timer();
		double e = std::max((double)l * 0.5, 3.0);
		double f = std::sin(1.5707963267948966 * std::cos(6.283185307179586 * d / e)) / 2.0 + 0.5;
		double g = MathUtils::clamp((float)f, 0.0f, (float)l);
		context.drawText(startX - (int)g, j, text, color);
	} else {
		l = (int)MathUtils::clamp((float)centerX, startX + (float)i / 2, endX - (float)i / 2);
		context.drawText(l - (float)textRenderer.width(text) / 2, j, text, color);
	}
}

void ClickableWidget::drawScrollableText(DrawContext &context, TextRenderer &textRenderer, int xMargin, int color) {
	int i = x() + xMargin;
	int j = x() + width() - xMargin;
	drawScrollableText(context, textRenderer, message(), i, y(), j, y() + height(), color);
}

void ClickableWidget::onClick(double, double, int) {
}
void ClickableWidget::onRelease(double, double, int) {
}
void ClickableWidget::onDrag(double, double, int, double, double) {
}

bool ClickableWidget::mouseClicked(double mouseX, double mouseY, int button) {
	if (_active && _visible) {
		bool clicked = mouseX >= (double)x() && mouseY >= (double)y() && mouseX < (double)(x() + width()) && mouseY < (double)(y() + height());
		if (clicked) {
			_pressed = true;
			onClick(mouseX, mouseY, button);
			return true;
		}
	}
	return false;
}

bool ClickableWidget::mouseReleased(double mouseX, double mouseY, int button) {
	if (_pressed) {
		_pressed = false;
		onRelease(mouseX, mouseY, button);
		return true;
	}
	return false;
}

bool ClickableWidget::mouseDragged(double mouseX, double mouseY, int button, double deltaX, double deltaY) {
	if (_pressed) {
		onDrag(mouseX, mouseY, button, deltaX, deltaY);
		return true;
	}
	return false;
}

bool ClickableWidget::isPressed() const {
	return _pressed;
}

int ClickableWidget::width() const {
	return _width;
}
void ClickableWidget::width(int w) {
	_width = w;
}
void ClickableWidget::height(int h) {
	_height = h;
}
void ClickableWidget::alpha(float a) {
	_alpha = a;
}
void ClickableWidget::message(const std::string &m) {
	_message = m;
}
const std::string &ClickableWidget::message() const {
	return _message;
}

bool ClickableWidget::isFocused() const {
	return _focused;
}
bool ClickableWidget::isHovered() const {
	return _hovered;
}
bool ClickableWidget::isSelected() const {
	return isHovered() || isFocused();
}
bool ClickableWidget::isMouseOver(double mouseX, double mouseY) {
	return mouseX >= x() && mouseY >= y() && mouseX < x() + _width && mouseY < y() + _height;
}

void ClickableWidget::focused(bool f) {
	_focused = f;
}
Selectable::SelectionType ClickableWidget::getType() const {
	return isFocused() ? Selectable::SelectionType::FOCUSED : (isHovered() ? Selectable::SelectionType::HOVERED : Selectable::SelectionType::NONE);
}

int ClickableWidget::x() const {
	return _x;
}
void ClickableWidget::x(int x) {
	_x = x;
}
int ClickableWidget::y() const {
	return _y;
}
void ClickableWidget::y(int y) {
	_y = y;
}
int ClickableWidget::right() const {
	return x() + width();
}
int ClickableWidget::bottom() const {
	return x() + height();
}

void ClickableWidget::forEachChild(const std::function<void(ClickableWidget *)> &consumer) {
	consumer(this);
}

void ClickableWidget::setDimensions(int w, int h) {
	width(w);
	height(h);
}
void ClickableWidget::setPosition(int _x, int _y) {
	x(_x);
	y(_y);
}
void ClickableWidget::setDimensionsAndPosition(int w, int h, int x, int y) {
	setDimensions(w, h);
	setPosition(x, y);
}

int ClickableWidget::getNavigationOrder() const {
	return _navigationOrder;
}
void ClickableWidget::setNavigationOrder(int n) {
	_navigationOrder = n;
}

std::shared_ptr<GuiNavigationPath> ClickableWidget::getFocusedPath() const {
	return Element::getFocusedPath();
}
std::shared_ptr<GuiNavigationPath> ClickableWidget::getNavigationPath(const GuiNavigation &) {
	return nullptr;
}

} // namespace bl
