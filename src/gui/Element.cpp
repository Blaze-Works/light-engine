#include <gui/Element.hpp>

namespace bl {

std::shared_ptr<GuiNavigationPath> Element::getFocusedPath() const {
	return nullptr;
}

ScreenRect Element::getNavigationFocus() const {
	return ScreenRect::empty();
}

} // namespace bl
