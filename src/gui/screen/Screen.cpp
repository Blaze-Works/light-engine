#include <LightEngine.hpp>
#include <gui/navigation/GuiNavigation.hpp>
#include <gui/navigation/NavigationDirection.hpp>
#include <gui/screen/Screen.hpp>

#include <algorithm>
#include <memory>

namespace bl {

Screen::Screen(std::string title)
    : _title(std::move(title)) {
}

const std::string &Screen::title() const {
	return _title;
}

void Screen::render(DrawContext &context, int mouseX, int mouseY, float delta) {
	for (Drawable *drawable : _drawables) {
		drawable->render(context, mouseX, mouseY, delta);
	}
}

void Screen::init(LightEngine &engine, int width, int height) {
	this->engine = &engine;
	_width       = width;
	_height      = height;

	if (!_screenInitialized) {
		this->init();
		this->setInitialFocus();
	} else {
		this->refreshWidgetPositions();
	}

	_screenInitialized = true;
}

std::vector<Element *> Screen::children() {
	return _children;
}

void Screen::removed() {
}

void Screen::onDisplayed() {
}

bool Screen::shouldPause() const {
	return true;
}

void Screen::resize(int width, int height) {
	_width  = width;
	_height = height;
	this->refreshWidgetPositions();
}

bool Screen::isMouseOver(double mouseX, double mouseY) {
	return this->getNavigationFocus().contains(mouseX, mouseY);
}

ScreenRect Screen::getNavigationFocus() const {
	return ScreenRect(0, 0, _width, _height);
}

void Screen::init() {
}

void Screen::update(float /*delta*/) {
}

void Screen::refreshWidgetPositions() {
	this->clearAndInit();
}

void Screen::clearAndInit() {
	this->blur();
	this->focused(nullptr);
	this->clearChildren();
	this->init();
	this->setInitialFocus();
}

void Screen::setInitialFocus() {
	if (isKeyboard(this->engine->getNavigationType())) {
		GuiNavigationTab                   tab(true);
		std::shared_ptr<GuiNavigationPath> guiNavigationPath = this->getNavigationPath(tab);
		if (guiNavigationPath != nullptr) {
			this->switchFocus(guiNavigationPath);
		}
	}
}

void Screen::setInitialFocus(Element *element) {
	if (!element)
		return;
	std::shared_ptr<GuiNavigationPath> path = GuiNavigationPath::of(this, element->getNavigationPath(GuiNavigationDown()));
	if (path) {
		this->switchFocus(path);
	}
}

bool Screen::keyPressed(int keyCode, int scanCode, int modifiers) {
	if (keyCode == 256 && this->shouldCloseOnEsc()) {
		this->close();
		return true;
	}

	if (ParentElement::keyPressed(keyCode, scanCode, modifiers)) {
		return true;
	}

	std::shared_ptr<GuiNavigation> navigation = getGuiNavigation(keyCode);

	if (navigation != nullptr) {
		std::shared_ptr<GuiNavigationPath> path = this->getNavigationPath(*navigation);
		if (!path && dynamic_cast<GuiNavigationTab *>(navigation.get()) != nullptr) {
			this->blur();
			path = this->getNavigationPath(*navigation);
		}

		if (path)
			this->switchFocus(path);
	}

	return false;
}

std::shared_ptr<GuiNavigation> Screen::getGuiNavigation(int keyCode) {
	std::shared_ptr<GuiNavigation> navigation;

	switch (keyCode) {
	case 258:
		navigation = getTabNavigation();
		break;
	default:
		navigation = nullptr;
		break;
	case 262:
		navigation = getArrowNavigation(NavigationDirection::RIGHT);
		break;
	case 263:
		navigation = getArrowNavigation(NavigationDirection::LEFT);
		break;
	case 264:
		navigation = getArrowNavigation(NavigationDirection::DOWN);
		break;
	case 265:
		navigation = getArrowNavigation(NavigationDirection::UP);
	}

	return navigation;
}

std::shared_ptr<GuiNavigationTab> Screen::getTabNavigation() {
	return std::make_shared<GuiNavigationTab>(true);
}

std::shared_ptr<GuiNavigationArrow> Screen::getArrowNavigation(const NavigationDirection &direction) {
	return std::make_shared<GuiNavigationArrow>(direction);
}

int Screen::getNavigationOrder() const {
	return 0;
}

void Screen::blur() {
	std::shared_ptr<GuiNavigationPath> path = this->getFocusedPath();
	if (path) {
		path->focused(false);
	}
}

void Screen::switchFocus(const std::shared_ptr<GuiNavigationPath> &path) {
	this->blur();
	if (path) {
		path->focused(true);
	}
}

bool Screen::shouldCloseOnEsc() const {
	return true;
}

void Screen::close() {
	this->engine->popScreen();
}

void Screen::insertText(const std::string & /*text*/, bool /*overrideText*/) {
}

void Screen::remove(Element *child) {
	if (!child)
		return;

	auto drawable   = dynamic_cast<Drawable *>(child);
	auto selectable = dynamic_cast<Selectable *>(child);

	if (drawable)
		_drawables.erase(std::remove(_drawables.begin(), _drawables.end(), drawable), _drawables.end());
	if (selectable)
		_selectables.erase(std::remove(_selectables.begin(), _selectables.end(), selectable), _selectables.end());
	_children.erase(std::remove(_children.begin(), _children.end(), child), _children.end());

	_owned.erase(std::remove_if(_owned.begin(), _owned.end(), [child](const std::unique_ptr<Element> &ptr) { return ptr.get() == child; }), _owned.end());
}

void Screen::clearChildren() {
	_drawables.clear();
	_children.clear();
	_selectables.clear();
	_owned.clear();
}

} // namespace bl
