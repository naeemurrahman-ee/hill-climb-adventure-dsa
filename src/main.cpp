// Hill Climb Adventure - entry point.
//   HillClimbAdventure.exe                 normal play
//   HillClimbAdventure.exe --selftest      run the DSA unit tests and exit
//   HillClimbAdventure.exe --capture <dir> scripted render pass that saves PNGs + report
//   --no-audio / --no-vsync                optional switches for troubleshooting
#include "Game.h"
#include "SelfTest.h"

#include <filesystem>
#include <iostream>
#include <string>

namespace {

std::filesystem::path executableDirectory(const char* argv0) {
    std::error_code ec;
    std::filesystem::path p = argv0 ? std::filesystem::path(argv0) : std::filesystem::path(".");
    std::filesystem::path abs = std::filesystem::absolute(p, ec);
    if (ec) abs = p;
    std::filesystem::path dir = abs.parent_path();
    if (dir.empty()) dir = std::filesystem::current_path(ec);
    return dir;
}

} // namespace

int main(int argc, char** argv) {
    bool selfTest = false;
    hca::GameOptions options;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--selftest") {
            selfTest = true;
        } else if (arg == "--no-audio") {
            options.enableAudio = false;
        } else if (arg == "--no-vsync") {
            options.enableVsync = false;
        } else if (arg == "--capture" && i + 1 < argc) {
            options.captureDir = argv[++i];
        } else if (arg == "--profile" && i + 1 < argc) {
            options.profileDir = argv[++i];
        }
    }

    if (selfTest) {
        std::string report;
        const bool ok = hca::runSelfTests(&report);
        std::cout << report << "\n";
        return ok ? 0 : 1;
    }

    try {
        const std::filesystem::path exeDir = executableDirectory(argc > 0 ? argv[0] : nullptr);
        hca::Game game(exeDir, options);
        return game.run();
    } catch (const std::exception& ex) {
        std::cerr << "Fatal error: " << ex.what() << "\n";
        return 1;
    } catch (...) {
        std::cerr << "Fatal unknown error\n";
        return 1;
    }
}
