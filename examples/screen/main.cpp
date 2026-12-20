#include <LightEngine.hpp>
#include <gui/widget/ButtonWidget.hpp>
#include <input/Keyboard.hpp>
#include <texture/TextureUtil.hpp>
#include <util/PathUtil.hpp>

#include <iostream>
#include <memory>

class PauseScreen : public bl::Screen {
  public:
	PauseScreen() : Screen("Pause") {
	}

	void init() override {
		this->addDrawableChild<bl::ButtonWidget>(350, 200, 160, 40, "Resume", [this](int) {
			this->close();
		});
	}

	void render(bl::DrawContext &ctx, int x, int y, float d) override {
		ctx.drawQuad(0, 0, this->engine->window().width(), this->engine->window().height(), 0x80000000);
		ctx.drawText(0, 0, "qwertyuiop", 0xFFFFFFFF);
		Screen::render(ctx, x, y, d);
	}
};

class TitleScreen : public bl::Screen {
  public:
	TitleScreen() : Screen("Title") {
	}

	void init() override {
		this->addDrawableChild<bl::ButtonWidget>(150, 150, 160, 40, "Open Pause", [this](int) {
			this->engine->pushScreen(std::make_unique<PauseScreen>());
		});

		this->addDrawableChild<bl::ButtonWidget>(150, 200, 160, 40, "Quit", [this](int) {
			this->engine->scheduleStop();
		});
	}
};

int main() {
	bl::LightEngine engine;
	engine.initialize();

	engine.drawContext()->loadFont(bl::PathUtil::resolveResource("fonts/segoe.ttf"));
	engine.screen(std::make_unique<TitleScreen>());

	engine.window().onKeyUp([](int key) {
		if (key == bl::Keyboard::Esc)
			bl::LightEngine::instance().scheduleStop();
	});

	engine.run();

	if (!engine.isRunning()) {
		std::cout << "engine shutdown ok\n";
		return 0;
	}

	return 1;
}
