#pragma once

#include <gui/Drawable.hpp>
#include <gui/Element.hpp>
#include <gui/Selectable.hpp>
#include <gui/widget/Widget.hpp>
#include <render/DrawContext.hpp>
#include <text/TextRenderer.hpp>

namespace bl {

class ClickableWidget : public Drawable, public Element, public Widget, public Selectable {
  public:
	ClickableWidget(int x, int y, int width, int height, const std::string &message);
	virtual ~ClickableWidget() = default;

	void render(DrawContext &context, int mouseX, int mouseY, float delta) override;

	virtual void renderWidget(DrawContext &context, int mouseX, int mouseY) = 0;

	static void drawScrollableText(DrawContext &context, TextRenderer &textRenderer, const std::string &text, int startX, int startY, int endX, int endY, int color);
	static void drawScrollableText(DrawContext &context, TextRenderer &textRenderer, const std::string &text, int centerX, int startX, int startY, int endX, int endY, int color);
	void        drawScrollableText(DrawContext &context, TextRenderer &textRenderer, int xMargin, int color);

	virtual void onClick(double mouseX, double mouseY, int button);
	virtual void onRelease(double mouseX, double mouseY, int button);
	virtual void onDrag(double mouseX, double mouseY, int button, double deltaX, double deltaY);

	bool mouseClicked(double mouseX, double mouseY, int button) override;
	bool mouseReleased(double mouseX, double mouseY, int button) override;
	bool mouseDragged(double mouseX, double mouseY, int button, double deltaX, double deltaY) override;

	int                width() const override;
	void               width(int width);
	int                height() const override;
	void               height(int height);
	void               alpha(float alpha);
	void               message(const std::string &message);
	const std::string &message() const;

	bool isFocused() const override;
	bool isPressed() const;
	bool isHovered() const;
	bool isSelected() const;
	bool isMouseOver(double mouseX, double mouseY) override;

	void                      focused(bool focused) override;
	Selectable::SelectionType getType() const override;

	int  x() const override;
	void x(int x) override;
	int  y() const override;
	void y(int y) override;
	int  right() const;
	int  bottom() const;

	void forEachChild(const std::function<void(ClickableWidget *)> &consumer) override;

	void setDimensions(int width, int height);
	void setPosition(int x, int y) override;
	void setDimensionsAndPosition(int width, int height, int x, int y);

	int                                getNavigationOrder() const override;
	void                               setNavigationOrder(int navigationOrder);
	std::shared_ptr<GuiNavigationPath> getFocusedPath() const override;
	std::shared_ptr<GuiNavigationPath> getNavigationPath(const GuiNavigation &navigation) override;

  protected:
	int         _width;
	int         _height;
	int         _x;
	int         _y;
	std::string _message;
	bool        _hovered;
	bool        _active          = true;
	bool        _visible         = true;
	float       _alpha           = 1.0f;
	int         _navigationOrder = 0;
	bool        _focused         = false;
	bool        _pressed         = false;
};

} // namespace bl
