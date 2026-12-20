#include <LightEngine.hpp>
#include <audio/Sound.hpp>
#include <glm/ext/vector_float2.hpp>
#include <input/Keyboard.hpp>
#include <util/Clock.hpp>
#include <util/PathUtil.hpp>
#include <util/Time.hpp>
#include <util/math/MathUtils.hpp>

#include <cmath>
#include <iostream>
#include <memory>
#include <random>

class Box {
  public:
	glm::vec2 pos = glm::vec2(0.0f, 0.0f);
	float     w;
	float     h;
	int       argb = 0xFFFFFFFF;
	bool      isCircle;

	Box(float x, float y, float w, float h, bool isCircle = false) {
		this->pos      = glm::vec2(x, y);
		this->w        = w;
		this->h        = h;
		this->isCircle = isCircle;
	}

	glm::vec2 getPos() {
		return pos;
	}

	void move(float x, float y) {
		this->pos += glm::vec2(x, y);
	}

	void setPos(float x, float y) {
		this->pos = glm::vec2(x, y);
	}

	float getX() {
		return this->pos.x;
	}

	float getY() {
		return this->pos.y;
	}

	void setX(float x) {
		this->pos.x = x;
	}

	void setY(float y) {
		this->pos.y = y;
	}

	void draw(bl::DrawContext *context) {
		if (this->isCircle)
			context->drawCircle(this->pos.x, this->pos.y, this->w, 5000, this->argb, true);
		else
			context->drawQuad(this->pos.x - (this->w / 2), this->pos.y - (this->h / 2), this->w, this->h, this->argb);
	}
};

static int                        x         = 200;
static bool                       isPlaying = false;
static float                      ballSpeed;
static int                        ballRadius = 5;
static float                      ballAngle  = 0.0f;
static Box                       *ball;
static Box                       *pad1;
static Box                       *pad2;
static std::string                pauseMsg    = "Press Space to start";
static float                      paddleSpeed = 80;
static float                      leftPaddleSpeed;
static float                      rightPaddleSpeed;
static bl::Clock                 *AITimer;
static bl::Time                   AITime = bl::Time::seconds(0.1);
static std::unique_ptr<bl::Sound> ballSound;

int randInt() {
	std::random_device                 rd;
	std::mt19937                       gen(rd());
	std::uniform_int_distribution<int> distrib(0, 1000);
	return distrib(gen);
}

void reset(bl::Window &window) {
	int   w = window.width();
	int   h = window.height();
	float y = (float)h / 2 - 75;

	ball      = new Box((float)w / 2 - 15, (float)h / 2 - 15, 10, 10, true);
	pad1      = new Box(x, y, 30, 180);
	pad2      = new Box(w - x - 30, y, 30, 180);
	ballSpeed = 70;
}

void init(bl::Window &window) {
	AITimer = new bl::Clock();

	if (!ballSound) {
		ballSound = std::make_unique<bl::Sound>();
		if (!ballSound->load(bl::PathUtil::resolveResource("sounds/ball.wav")))
			ballSound.reset();
		else {
			ballSound->setRelative(true);
			ballSound->setGain(0.8f);
		}
	}

	window.onKeyDown([&window](int key) {
		if (key == bl::Keyboard::Esc)
			bl::LightEngine::instance().scheduleStop();
		if (!isPlaying && key == bl::Keyboard::Space) {
			reset(window);
			isPlaying = true;
		}
		if (key == bl::Keyboard::Up && (pad1->getY() - 210.f / 2 > 5.f))
			leftPaddleSpeed = -paddleSpeed;
		if (key == bl::Keyboard::Down && (pad1->getY() + 210.f / 2 < window.height() - 5.f))
			leftPaddleSpeed = paddleSpeed;
	});

	window.onKeyUp([](int) {
		leftPaddleSpeed = 0;
	});

	window.onResize([](int w, int) {
		pad2->setX(w - x - 30);
	});

	do {
		ballAngle = (float)(randInt() * 2 * PI / 360);
	} while (std::abs(std::cos(ballAngle)) < 0.7f);
}

void update(bl::Window &window, float deltaTime) {
	float factor = ballSpeed * deltaTime;

	// Move the player's paddle
	if (((leftPaddleSpeed < 0.f) && (pad1->getY() - 210.f / 2 > 5.f)) || ((leftPaddleSpeed > 0.f) && (pad1->getY() + 210.f / 2 < window.height() - 5.f))) {
		pad1->move(0.f, leftPaddleSpeed * deltaTime);
	}

	// Move the computer's paddle
	if (((rightPaddleSpeed < 0.f) && (pad2->getY() - 210.f / 2 > 5.f)) || ((rightPaddleSpeed > 0.f) && (pad2->getY() + 210.f / 2 < window.height() - 5.f))) {
		pad2->move(0.f, rightPaddleSpeed * deltaTime);
	}

	// Update the computer's paddle direction according to the ball position
	if (AITimer->getElapsedTime().asMicroseconds() > AITime.asMicroseconds()) {
		AITimer->restart();
		if (ball->getY() + ballRadius > pad2->getY() + 180.f / 2)
			rightPaddleSpeed = paddleSpeed * ballSpeed / 20;
		else if (ball->getY() - ballRadius < pad2->getY() - 180.f / 2)
			rightPaddleSpeed = -paddleSpeed * ballSpeed / 20;
		else
			rightPaddleSpeed = 0.f;
	}

	ball->move((float)(std::cos(ballAngle) * factor), (float)(std::sin(ballAngle) * factor));

	// Check collisions between the ball and the screen
	if (ball->getX() - ballRadius < 0.f) {
		isPlaying = false;
		pauseMsg  = "You lost!\nPress space to restart or\nescape to exit";
	}

	if (ball->getX() + ballRadius > window.width()) {
		isPlaying = false;
		pauseMsg  = "You won!\nPress space to restart or\nescape to exit";
	}

	if (ball->getY() - ballRadius < 0.f) {
		if (ballSound)
			ballSound->play();
		ballSpeed *= 1.05;
		ballAngle = -ballAngle;
		ball->setPos(ball->getX(), ballRadius + 0.1f);
	}

	if (ball->getY() + ballRadius > window.height()) {
		if (ballSound)
			ballSound->play();
		ballSpeed *= 1.05;
		ballAngle = -ballAngle;
		ball->setPos(ball->getX(), window.height() - ballRadius - 0.1f);
	}

	// Check the collisions between the ball and the paddles
	// Left Paddle
	if (ball->getX() - ballRadius < pad1->getX() + (float)30.f / 2 && ball->getX() - ballRadius > pad1->getX() && ball->getY() + ballRadius >= pad1->getY() - (float)180.f / 2 && ball->getY() - ballRadius <= pad1->getY() + (float)180.f / 2) {
		if (ball->getY() > pad1->getY())
			ballAngle = (float)(PI - ballAngle + (randInt() % 20) * PI / 180);
		else
			ballAngle = (float)(PI - ballAngle - (randInt() % 20) * PI / 180);

		if (ballSound)
			ballSound->play();
		ballSpeed *= 1.05;
		ball->setPos(pad1->getX() + ballRadius + (float)30.f / 2 + 0.1f, ball->getY());
	}

	// Right Paddle
	if (ball->getX() + ballRadius > pad2->getX() - (float)30.f / 2 && ball->getX() + ballRadius < pad2->getX() && ball->getY() + ballRadius >= pad2->getY() - (float)180.f / 2 && ball->getY() - ballRadius <= pad2->getY() + (float)180.f / 2) {
		if (ball->getY() > pad2->getY())
			ballAngle = (float)(PI - ballAngle + (randInt() % 20) * PI / 180);
		else
			ballAngle = (float)(PI - ballAngle - (randInt() % 20) * PI / 180);

		if (ballSound)
			ballSound->play();
		ballSpeed *= 1.05;
		ball->setPos(pad2->getX() - ballRadius - (float)30.f / 2 - 0.1f, ball->getY());
	}
}

void render(bl::DrawContext &context, int, int, float) {
	bl::Window *window = context.window();
	float       w      = window->width();
	float       h      = window->height();

	context.setTransparent(true);
	if (isPlaying) {
		ball->draw(&context);
		pad1->draw(&context);
		pad2->draw(&context);
	} else {
		context.drawCenteredTextWithShadow((float)w / 2, (float)h / 2 - context.getTextHeight(pauseMsg) / 2, pauseMsg, 0xFFFFFFFF);
	}
	context.setTransparent(false);
}

int main() {
	bl::LightEngine engine;
	engine.initialize();

	engine.drawContext()->loadFont(bl::PathUtil::resolveResource("fonts/segoe.ttf"));
	bl::Window &window = engine.window();
	window.title("Pong");
	init(window);

	engine.addRenderCallback(render);
	engine.addUpdateCallback([&window](float delta) {
		if (isPlaying)
			update(window, delta);
	});

	engine.run();

	if (!engine.isRunning()) {
		std::cout << "engine shutdown ok\n";
		return 0;
	}

	return 1;
}
