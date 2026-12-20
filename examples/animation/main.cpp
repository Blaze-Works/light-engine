#include <LightEngine.hpp>
#include <input/Keyboard.hpp>
#include <object/Animation.hpp>
#include <object/camera/PerspectiveCamera.hpp>
#include <object/controls/OrbitControls.hpp>
#include <object/loaders/GLTFLoader.hpp>
#include <render/Renderer3D.hpp>
#include <util/PathUtil.hpp>
#include <util/math/MathUtils.hpp>

#include <iostream>
#include <stdio.h>

static size_t l, n = 0;
static int    speed = 20;

static bl::LightEngine *g_engine;
bl::Renderer3D          renderer;
bl::Scene               scene;
bl::PerspectiveCamera   camera;
bl::OrbitControls      *controls;
bl::GLTFLoader          loader;
bl::GLTFModel           model;
bl::AnimationPlayer     player;
bl::AnimationClip      *clip;

std::shared_ptr<bl::BufferGeometry> geo = std::make_shared<bl::BufferGeometry>(bl::BufferGeometry::plane(40, 40));
std::shared_ptr<bl::Material>       mat = std::make_shared<bl::Material>(bl::Color::DARK_GRAY);

void init(bl::Window &window) {
	float aspect = window.aspectRatio();
	renderer.init();
	g_engine->setAAMode(bl::AAMode::FXAA);

	camera.setAspect(aspect);
	camera.position = {-2, 3, -5};

	scene.background = 0xFF1A1A2E;

	model = loader.load(bl::PathUtil::resolveResource("models/Solider.glb"));
	model.adoptInto(scene);

	if (!model.animations.empty()) {
		clip = &model.animations[0];
		l    = model.animations.size();

		player.looping = false;
		player.setClip(clip);
		player.play();
	}

	auto plane = scene.create<bl::Mesh>(geo, mat);
	plane->rotateX(-PI / 2);

	controls                = new bl::OrbitControls(camera, window);
	controls->target        = {0, 1, 0};
	controls->enableDamping = true;
	controls->update();

	window.onKeyDown([](int key) {
		if (key == bl::Keyboard::Esc)
			g_engine->scheduleStop();
		if (key == bl::Keyboard::Space)
			player.playing = !player.playing;
		if (key == bl::Keyboard::Up && speed < 40)
			speed++;
		if (key == bl::Keyboard::Down && speed > 1)
			speed--;
	});

	window.onResize([&window](int, int) {
		float aspect = window.aspectRatio();
		camera.setAspect(aspect);
	});
}

void update(float) {
	if (l > 0) {
		if (player.time < player.duration())
			return;
		++n;
		n %= l;
		clip = &model.animations[n];
		player.setClip(clip);
		player.play();
	}
}

void render(bl::DrawContext &ctx, double, double, float dt) {
	player.update(dt * speed / 20);
	renderer.render(scene, camera);
	controls->update();

	std::string text = "Animation Clip: " + player.clipName() + "\n" +
	                   "Time: " + std::to_string(player.time) + " Duration: " + std::to_string(player.duration()) + "\n" +
	                   "Speed: " + std::to_string(speed);

	ctx.drawDebugText(20, bl::LightEngine::instance().window().height() - ctx.getDebugTextHeight(text) - 20, text);
}

int main(int argc, char *argv[]) {
	bl::RunArgs args;
	args.fromArgs(argc, argv);

	bl::LightEngine engine(args);
	g_engine = &engine;
	engine.initialize();
	engine.drawContext()->loadDebugFont(bl::PathUtil::resolveResource("fonts/monospace.ttf"));

	init(engine.window());

	engine.addUpdateCallback(update);
	engine.addRenderCallback(render);

	engine.run();

	if (!engine.isRunning()) {
		std::cout << "engine shutdown okay\n";
		return 0;
	}

	return 1;
}
