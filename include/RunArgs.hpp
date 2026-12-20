#pragma once

#include <string>

#include <ArgParser.hpp>
#include <WindowSettings.hpp>

namespace bl {
;

struct DirectorySet {
	std::string runDir;
	std::string resourceDir;
	std::string assetDir;
	std::string assetIndex;

	DirectorySet(std::string workingDirectory           = ".",
	             std::string resourcesDirectory         = "./resources/",
	             std::string absoluteResourcesDirectory = "./resources/");
};

struct RunArgs {
	WindowSettings windowSettings;
	DirectorySet   directories;
	bool           useDebug;
	int            overrideWidth;
	int            overrideHeight;
	ArgParser      parser;

	RunArgs(WindowSettings windowSettings = WindowSettings(),
	        DirectorySet directories = DirectorySet(), bool useDebug = false,
	        int overrideWidth = 0, int overrideHeight = 0);

	void fromArgs(int argc, char **argv);
};

} // namespace bl
