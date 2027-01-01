#pragma once
#include <filesystem>

namespace hudium::crash {
void install(const std::filesystem::path& configDir);
void report(const char* where, const char* why);
// Marks what HUDium is doing on this thread, so a native crash can be attributed.
struct Scope {
    explicit Scope(const char* step);
    ~Scope();
    const char* previous;
};
}
