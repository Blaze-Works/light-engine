#include <LightEngine.hpp>

#include <iostream>

int main() {
	bl::LightEngine engine;
	engine.initialize();
	engine.run();

	if (!engine.isRunning()) {
		std::cout << "engine shutdown okay\n";
		return 0;
	}

	return 1;
}
