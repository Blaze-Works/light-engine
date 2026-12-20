#include <RunArgs.hpp>

namespace bl {

DirectorySet::DirectorySet(std::string runDir,
                           std::string resourcesDir,
                           std::string assetDir)
    : runDir(std::move(runDir)),
      resourceDir(std::move(resourcesDir)),
      assetDir(std::move(assetDir)) {
}

RunArgs::RunArgs(WindowSettings windowSettings,
                 DirectorySet   directories,
                 bool           useDebug,
                 int            overrideWidth,
                 int            overrideHeight)
    : windowSettings(std::move(windowSettings)),
      directories(std::move(directories)),
      useDebug(useDebug),
      overrideWidth(overrideWidth),
      overrideHeight(overrideHeight),
      parser() {
}

void RunArgs::fromArgs(int argc, char **argv) {
	parser.addOption("help", "h", "Show help")
	    .addOption("width", "w", "Adjust the window's width", true, false, "800")
	    .addOption("height", "h", "Adjust the wimdow's height", true, false, "600")
	    .addOption("fwidth", "fw", "", true, false, "0")
	    .addOption("fheight", "fh", "", true, false, "0")
	    .addOption("fullscreen", "f", "Fullscreen")
	    .addOption("debug", "d", "Debug Menu");

	parser.parse(argc, argv);

	useDebug                  = parser.getBool("debug");
	windowSettings.fullscreen = parser.getBool("fullscreen");
	windowSettings.width      = parser.getAs<std::size_t>("width", 800);
	windowSettings.height     = parser.getAs<std::size_t>("height", 600);
}

} // namespace bl
