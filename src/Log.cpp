#include "Log.hpp"

#include <iostream>

namespace uno {

void logInfo(const std::string& message) {
    std::cout << "[Info]: " << message << std::endl;
}

void logWarn(const std::string& message) {
    std::cout << "\033[1;33m[Warning]: " << message << "\033[0m" << std::endl;
}

void logError(const std::string& message) {
    std::cerr << "\033[7;41m[Error]: " << message << "\033[0m" << std::endl;
}

}  // namespace uno
