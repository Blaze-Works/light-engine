#include <LightEngine.hpp>
#include <audio/Sound.hpp>
#include <audio/SoundBuffer.hpp>
#include <input/Keyboard.hpp>
#include <util/PathUtil.hpp>

#include <iostream>
#include <memory>

static std::string msg = "Press Space to play audio";

void init(bl::Window &window) {
	auto sound = std::make_shared<bl::Sound>(bl::PathUtil::resolveResource("sounds/sample-12s.wav"));
	sound->setRelative(true);
	sound->setGain(0.8f);

	window.onKeyDown([sound](int key) {
		if (key == bl::Keyboard::Esc)
			bl::LightEngine::instance().scheduleStop();
		if (key == bl::Keyboard::Space)
			sound->play();
	});
}

void render(bl::DrawContext &context, int, int, float) {
	bl::Window *window = context.window();
	float       w      = window->width();
	float       h      = window->height();

	context.setTransparent(true);
	context.drawCenteredTextWithShadow((float)w / 2, (float)h / 2 - context.getTextHeight(msg) / 2, msg, 0xFFFFFFFF);
	context.setTransparent(false);
}

int main() {
	bl::LightEngine engine;
	engine.initialize();

	engine.drawContext()->loadFont(bl::PathUtil::resolveResource("fonts/segoe.ttf"));
	init(engine.window());

	engine.addRenderCallback(render);

	engine.run();

	if (!engine.isRunning()) {
		std::cout << "engine shutdown okay\n";
		return 0;
	}

	return 0;
}
