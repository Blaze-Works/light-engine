#include <LightEngine.hpp>
#include <input/Keyboard.hpp>
#include <texture/TextureUtil.hpp>
#include <util/PathUtil.hpp>

#include <iostream>

std::shared_ptr<bl::Texture> tex;

void init() {
	bl::Texture t = bl::TextureUtil::loadTexture(bl::PathUtil::resolveResource("textures/image.png"));
	tex           = std::make_shared<bl::Texture>(t);
}

void render(bl::DrawContext &ctx, int, int, float) {
	ctx.drawTexture(*tex, 0, 0, 0xFFFFFFFF);
}

int main() {
	bl::LightEngine engine;
	engine.initialize();

	init();
	engine.addRenderCallback(render);

	engine.window().onKeyUp([](int key) {
		if (key == bl::Keyboard::Esc)
			bl::LightEngine::instance().scheduleStop();
	});

	engine.run();

	if (engine.isRunning()) {
		std::cout << "engine shutdown okay\n";
		return 0;
	}

	return 1;
}
