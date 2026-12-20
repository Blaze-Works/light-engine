#include "noise.hpp"
#include <LightEngine.hpp>
#include <input/Keyboard.hpp>
#include <input/Mouse.hpp>
#include <util/PathUtil.hpp>

#include <iostream>
#include <map>
#include <set>

static bl::LightEngine   *g_engine;
static bool               paused;
static bool               grid;
static bool               dragging;
static int                seed;
static std::vector<float> solidVerts;

int   generation  = 0;
int   updateSpeed = 20;
int   width;
int   height;
float xOffset = 0;
float yOffset = 0;
int   prevX   = 0;
int   prevY   = 0;
int   spacing = 5;

struct Position {
	int x;
	int y;

	bool operator<(const Position &other) const {
		if (x != other.x)
			return x < other.x;
		return y < other.y;
	}
};

struct GameOfLife {
	void setCell(int x, int y, bool alive) {
		Position p{x, y};
		if (alive) {
			liveCells.insert(p);
		} else {
			liveCells.erase(p);
		}
	}

	bool isAlive(int x, int y) const {
		return liveCells.find(Position{x, y}) != liveCells.end();
	}

	void update() {
		std::map<Position, int> neighborCounts;

		for (const auto &cell : liveCells) {
			for (int dy = -1; dy <= 1; ++dy) {
				for (int dx = -1; dx <= 1; ++dx) {
					if (dx == 0 && dy == 0)
						continue;

					Position neighbor{cell.x + dx, cell.y + dy};
					neighborCounts[neighbor]++;
				}
			}
		}

		std::set<Position> nextLive;

		for (const auto &entry : neighborCounts) {
			const Position &pos   = entry.first;
			int             count = entry.second;
			bool            alive = liveCells.find(pos) != liveCells.end();

			if (alive) {
				if (count == 2 || count == 3) {
					nextLive.insert(pos);
				}
			} else {
				if (count == 3) {
					nextLive.insert(pos);
				}
			}
		}

		liveCells.swap(nextLive);
		generation++;
	}

	std::set<Position> liveCells;
} gol;

void seedWithPerlin(GameOfLife &gol, int startX, int startY, int width, int height, float scale, float threshold, unsigned int seed) {
	PerlinNoise noise(seed);

	for (int y = startY; y < startY + height; ++y) {
		for (int x = startX; x < startX + width; ++x) {
			float n = noise.Noise(x * scale, y * scale);
			if (n > threshold) {
				gol.setCell(x, y, true);
			}
		}
	}
}

void resize(int w, int h) {
	width  = w / spacing;
	height = h / spacing;
}

int randomSeed() {
	std::random_device                 rd;
	std::mt19937                       gen(rd());
	std::uniform_int_distribution<int> dist(0, 999999);
	return dist(gen);
}

void reset() {
	dragging = false;
	xOffset  = 0;
	yOffset  = 0;
	gol.liveCells.clear();
	generation = 0;
	seedWithPerlin(gol, width / 2 - 50, height / 2 - 50, 100, 100, 0.5f, 0.55f, seed);
}

void init(bl::Window &window) {
	window.onKeyDown([](int key) {
		switch (key) {
		case bl::Keyboard::Esc:
			g_engine->scheduleStop();
			break;
		case bl::Keyboard::Space:
			paused = !paused;
			break;
		case bl::Keyboard::G:
			grid = !grid;
			break;
		case bl::Keyboard::E:
			paused = true;
			gol.update();
			break;
		case bl::Keyboard::R:
			seed = randomSeed();
			reset();
			break;
		case bl::Keyboard::C:
			gol.liveCells.clear();
			break;
		case bl::Keyboard::Left:
			xOffset++;
			break;
		case bl::Keyboard::Up:
			yOffset++;
			break;
		case bl::Keyboard::Right:
			xOffset--;
			break;
		case bl::Keyboard::Down:
			yOffset--;
			break;
		case 61:
			updateSpeed++;
			g_engine->setMaxUPS(updateSpeed);
			break;
		case 45:
			if (updateSpeed <= 1) {
				updateSpeed = 1;
				break;
			}
			updateSpeed--;
			g_engine->setMaxUPS(updateSpeed);
			break;
		}
	});

	bl::WindowMouseMovefun mouseMove = [](double mx, double my) {
		if (!dragging)
			return;

		float dx = prevX - static_cast<float>(mx);
		float dy = prevY - static_cast<float>(my);
		xOffset -= dx / spacing;
		yOffset -= dy / spacing;
		prevX = static_cast<int>(mx);
		prevY = static_cast<int>(my);
	};

	bl::WindowMouseUpfun mouseUp = [](int, double, double) {
		dragging = false;
	};

	window.onMouseMove(mouseMove);
	window.onMouseUp(mouseUp);

	window.onMouseDown([](int b, double mx, double my) {
		if (b == bl::Mouse::Left) {
			int x = mx / spacing - static_cast<int>(xOffset);
			int y = my / spacing - static_cast<int>(yOffset);

			gol.setCell(x, y, !gol.isAlive(x, y));
		} else if (b == bl::Mouse::Right) {
			dragging = true;
			prevX    = static_cast<int>(mx);
			prevY    = static_cast<int>(my);
		}
	});

	resize(window.width(), window.height());
	window.onResize(resize);
}

void rebuildSolidVerts(float x, float y, int s) {
	solidVerts.clear();

	solidVerts.reserve(static_cast<size_t>(gol.liveCells.size()) * 12 / 4);
	for (Position cell : gol.liveCells) {
		if (cell.x + xOffset > width || cell.y + yOffset > height)
			continue;
		float x0 = (cell.x + x) * s;
		float y0 = (cell.y + y) * s;
		float x1 = x0 + s;
		float y1 = y0 + s;

		solidVerts.push_back(x0);
		solidVerts.push_back(y0);
		solidVerts.push_back(x1);
		solidVerts.push_back(y0);
		solidVerts.push_back(x1);
		solidVerts.push_back(y1);

		solidVerts.push_back(x0);
		solidVerts.push_back(y0);
		solidVerts.push_back(x1);
		solidVerts.push_back(y1);
		solidVerts.push_back(x0);
		solidVerts.push_back(y1);
	}
}

void render(bl::DrawContext &ctx, int, int, float) {
	ctx.drawQuad(0, 0, width * spacing, height * spacing, bl::Color::BLACK);

	rebuildSolidVerts(xOffset, yOffset, spacing);
	if (!solidVerts.empty()) {
		ctx.drawSolidBatch(solidVerts.data(), solidVerts.size(), bl::Color::WHITE);
		ctx.flushSolidBatch();
	}

	std::string status = std::string(paused ? "PAUSED" : "RUNNING") + " | seed: " + std::to_string(seed) + " gen: " + std::to_string(generation) + " update speed: " + std::to_string(updateSpeed) + "\n " + " Space pause | R random | C clear | E step | +/- update speed | LMB paint | RMB drag";

	ctx.setTransparent(true);
	ctx.drawDebugText(8.0f, ctx.window()->height() - ctx.getDebugTextHeight(status) - 40.0f, status);
	ctx.setTransparent(false);

	if (!grid)
		return;

	ctx.lineWidth(0.1f);

	for (int x = 0; x < width; x++) {
		ctx.drawVerticalLine(x * spacing, 0, height * spacing, 0x80FFFFFF);
	}

	for (int y = 0; y < height; y++) {
		ctx.drawHorizontalLine(0, width * spacing, y * spacing, 0x80FFFFFF);
	}

	ctx.lineWidth(1);
}

int main(int argc, char *argv[]) {
	bl::RunArgs args;
	args.fromArgs(argc, argv);
	bl::LightEngine engine(args);

	engine.drawContext()->loadDebugFont(bl::PathUtil::resolveResource("fonts/monospace.ttf"));

	engine.initialize();
	g_engine = &engine;

	grid = args.parser.getBool("grid");
	seed = args.parser.getAs<int>("seed", 0);
	init(engine.window());
	reset();

	engine.setAAMode(bl::AAMode::FXAA);
	engine.addRenderCallback(render);
	engine.addUpdateCallback([](float) {
		if (paused)
			return;
		gol.update();
	});

	engine.setMaxUPS(updateSpeed);

	engine.run();

	if (!engine.isRunning()) {
		std::cout << "engine shutdown okay\n";
		return 0;
	}

	return 1;
}
