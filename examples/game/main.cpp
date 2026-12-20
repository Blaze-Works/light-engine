#include <LightEngine.hpp>
#include <gui/widget/ButtonWidget.hpp>
#include <input/Keyboard.hpp>
#include <object/camera/PerspectiveCamera.hpp>
#include <object/controls/PointerlockControls.hpp>
#include <object/loaders/GLTFLoader.hpp>
#include <render/Renderer3D.hpp>
#include <util/PathUtil.hpp>

#include <iostream>
#include <unordered_map>

bl::LightEngine *g_engine;
static bool      isPlaying = false;
static bool      isPaused;

bl::Renderer3D           renderer;
bl::Scene                scene;
bl::PerspectiveCamera    camera;
bl::GLTFLoader           loader;
bl::PointerlockControls *controls;

auto geo = std::make_shared<bl::BufferGeometry>(bl::BufferGeometry::box(1, 1, 1));
auto mat = std::make_shared<bl::Material>(0xFF4CAF50);

std::unordered_map<int, bool> keys;

class PauseScreen : public bl::Screen {
  public:
	PauseScreen()
	    : Screen("Pause") {
	}

	void init() override {
		this->addDrawableChild<bl::ButtonWidget>((this->width() / 2) - 160, 80, 320, 60, "Resume", [this](int) {
			isPaused = false;
			this->close();
			controls->lock();
		});

		this->addDrawableChild<bl::ButtonWidget>((this->width() / 2) - 160, 150, 320, 60, "Quit", [this](int) {
			this->engine->scheduleStop();
		});
	}

	void render(bl::DrawContext &ctx, int x, int y, float d) override {
		ctx.drawQuad(0, 0, this->width(), this->height(), 0x80000000);
		Screen::render(ctx, x, y, d);
	}
};

class StartScreen : public bl::Screen {
  public:
	StartScreen()
	    : Screen("Start") {
	}

	void init() override {
		this->addDrawableChild<bl::ButtonWidget>((this->width() / 2) - 160, 150, 320, 60, "Start", [this](int) {
			isPlaying = true;
			this->close();
			controls->lock();
		});

		this->addDrawableChild<bl::ButtonWidget>((this->width() / 2) - 160, 220, 320, 60, "Quit", [this](int) {
			this->engine->scheduleStop();
		});
	}
};

void init(bl::Window &window) {
	float aspect = window.aspectRatio();

	renderer.init();
	g_engine->setAAMode(bl::AAMode::FXAA);

	camera.setAspect(aspect);
	camera.position = {0, 0, 0};

	scene.background = 0xFF1A1A2E;

	auto model = loader.load(bl::PathUtil::resolveResource("models/collision-world.glb"));
	model.adoptInto(scene);
	auto cube      = scene.create<bl::Mesh>(geo, mat);
	cube->position = {2, 3, 5};
	camera.lookAt(cube->position);

	controls = new bl::PointerlockControls(camera, window);
	controls->connect();

	g_engine->screen(std::make_unique<StartScreen>());

	window.onKeyDown([](int key) {
		if (key == bl::Keyboard::Esc) {
			isPaused = !isPaused;
			if (isPaused) {
				controls->unlock();
				g_engine->screen(std::make_unique<PauseScreen>());
			} else {
				controls->lock();
				g_engine->screen(nullptr);
			}
		} else
			keys[key] = 1;
	});

	window.onKeyUp([](int key) {
		keys[key] = 0;
	});

	window.onFocus([](int focused) {
		if (isPlaying && focused) {
			if (isPaused)
				controls->unlock();
			else
				controls->lock();
		}
	});

	window.onResize([&window](int, int) {
		float aspect = window.aspectRatio();
		camera.setAspect(aspect);
	});
}

void update(float) {
	controls->isLocked = !isPaused && isPlaying;
}

void render(bl::DrawContext &ctx, int, int, float) {
	bl::Window *window = ctx.window();
	int         h      = window->height();

	if (isPlaying) {
		renderer.render(scene, camera);
	}

	std::string text = "Camera Position: X: " + std::to_string(camera.position.x) + " Y: " + std::to_string(camera.position.y) + " Z: " + std::to_string(camera.position.z) +
	                   "\nCamera Rotation: X: " + std::to_string(camera.euler().x) + " Y: " + std::to_string(camera.euler().y) + " Z: " + std::to_string(camera.euler().z);
	ctx.drawDebugText(0, h - ctx.getDebugTextHeight(text) - 20, text);
}

int main(int argc, char *argv[]) {
	bl::RunArgs args;
	args.fromArgs(argc, argv);

	bl::LightEngine engine(args);
	g_engine = &engine;

	engine.initialize();
	engine.drawContext()->loadFont(bl::PathUtil::resolveResource("fonts/segoe.ttf"));
	engine.drawContext()->loadDebugFont(bl::PathUtil::resolveResource("fonts/monospace.ttf"));

	bl::Window window = engine.window();
	window.title("Game");
	init(engine.window());

	engine.shouldRenderAsync(true);
	engine.addUpdateCallback(update);
	engine.addRenderCallback(render);

	engine.run();

	if (!engine.isRunning()) {
		std::cout << "engine shutdown okay\n";
		return 0;
	}

	return 1;
}
