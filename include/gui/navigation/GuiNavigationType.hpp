#pragma once

namespace bl {

enum class GuiNavigationType {
	NONE,
	MOUSE,
	KEYBOARD_ARROW,
	KEYBOARD_TAB
};

bool isMouse(GuiNavigationType type);
bool isKeyboard(GuiNavigationType type);

} // namespace bl
