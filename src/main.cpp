#include "App.hpp"
#include "Log.hpp"

#include <cstring>
#include <exception>
#include <string>

int main(int argc, char** argv) {
    bool screenshot = false;
    std::string screenshotDir = "screenshots";
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--screenshot") == 0) {
            screenshot = true;
            if (i + 1 < argc) {
                screenshotDir = argv[++i];
            }
        }
    }

    try {
        uno::logInfo("启动 UNO");
        uno::App app(screenshot, screenshotDir);
        return app.run();
    } catch (const std::exception& ex) {
        uno::logError(ex.what());
        return 1;
    }
}
