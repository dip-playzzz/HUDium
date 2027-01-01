#pragma once
#include <filesystem>
#include <string>

namespace hudium::launcher {
void start(const std::string& modId, const std::filesystem::path& configDir);
void frame();
}
