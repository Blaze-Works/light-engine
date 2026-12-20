#include <ArgParser.hpp>
#include <LightEngine.hpp>
#include <input/Keyboard.hpp>
#include <object/Scene.hpp>
#include <object/camera/PerspectiveCamera.hpp>
#include <object/loaders/GLTFLoader.hpp>
#include <render/Renderer3D.hpp>
#include <util/PathUtil.hpp>
#include <util/math/MathUtils.hpp>

#include <cmath>
#include <iostream>
#include <string>

float angle = 0;
int   r     = 5;

static bl::LightEngine *g_engine;
bl::Renderer3D          renderer;
bl::Scene               scene;
bl::PerspectiveCamera   camera;
bl::GLTFLoader          loader;

void init(bl::Window &window) {
	float aspect = window.aspectRatio();

	renderer.init();
	g_engine->setAAMode(bl::AAMode::FXAA);

	camera.setAspect(aspect);
	camera.position = {0, r, r};
	camera.lookAt(0, 0, 0);

	scene.background = 0xFF1A1A2E;

	bl::GLTFModel model = loader.load(bl::PathUtil::resolveResource("models/utah_teapot.glb"));
	model.adoptInto(scene);

	window.onKeyUp([](int key) {
		if (key == bl::Keyboard::Esc && g_engine)
			g_engine->scheduleStop();
		if (key == bl::Keyboard::Up && r > 1)
			r--;
		if (key == bl::Keyboard::Down && r < 100)
			r++;
	});

	window.onResize([&window](int, int) {
		float aspect = window.aspectRatio();
		camera.setAspect(aspect);
	});
}

void update(float delta) {
	angle += PI / 8 * delta;
	float px = std::cos(angle) * r;
	float pz = std::sin(angle) * r;

	camera.position = {px, r, pz};
	camera.lookAt(0, 0, 0);
}

void render(bl::DrawContext &ctx, int, int, float) {
	renderer.render(scene, camera);

	std::string text = "Camera radius: " + std::to_string(r);
	ctx.drawDebugText(0, bl::LightEngine::instance().window().height() - ctx.getDebugTextHeight(text) - 20, text);
}

int main(int argc, char *argv[]) {
	bl::RunArgs args;
	args.fromArgs(argc, argv);

	bl::LightEngine engine(args);
	g_engine = &engine;

	engine.drawContext()->loadDebugFont(bl::PathUtil::resolveResource("fonts/monospace.ttf"));
	engine.initialize();

	init(engine.window());
	engine.addUpdateCallback(update);
	engine.addRenderCallback(render);

	engine.run();

	if (!engine.isRunning()) {
		std::cout << "engine shutdown: okay\n";
		return 0;
	}

	return 1;
}
