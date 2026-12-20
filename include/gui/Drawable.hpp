#pragma once

namespace bl {

class DrawContext;

struct Drawable {
	virtual ~Drawable()                                                            = default;
	virtual void render(DrawContext &context, int mouseX, int mouseY, float delta) = 0;
};

} // namespace bl
