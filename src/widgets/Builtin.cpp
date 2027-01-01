// Built-in widgets use only the public API, the same as third-party mods.
#include "Builtin.hpp"
#include "core/Registry.hpp"
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace hudium::widgets {
namespace {

std::atomic<float> px{0}, py{0}, pz{0};
std::atomic_bool havePosition{false};
std::atomic<uint32_t> frames{0};
uint64_t windowStart = 0;
int fps = 0;

void label(HudiumCanvas* c, const HudiumCanvasOps* ops, const char* text) {
    constexpr float size = 16.f;
    const float width = std::strlen(text) * size * 0.6f + 12.f;
    ops->rect(c, 0, 0, width, size + 8, 0x80000000u);
    ops->text(c, 6, 4, size, 0xFFFFFFFFu, text);
    ops->set_bounds(c, width, size + 8);
}

int renderFps(void*, HudiumCanvas* c, const HudiumCanvasOps* ops) {
    char text[32];
    std::snprintf(text, sizeof text, "FPS: %d", fps);
    label(c, ops, text);
    return 0;
}

int renderCoords(void*, HudiumCanvas* c, const HudiumCanvasOps* ops) {
    if (!havePosition.load()) return 0; // nothing to show outside a world
    char text[96];
    std::snprintf(text, sizeof text, "X: %d  Y: %d  Z: %d",
        static_cast<int>(std::floor(px.load())), static_cast<int>(std::floor(py.load())),
        static_cast<int>(std::floor(pz.load())));
    label(c, ops, text);
    return 0;
}

}

void registerBuiltin() {
    HudiumWidgetDesc d{};
    d.struct_size = sizeof d;
    d.id = "hudium.fps";
    d.name = "HUDium FPS";
    d.description = "Frames per second";
    d.default_x = 20;
    d.default_y = 20;
    d.update_interval_ms = 500;
    d.render = renderFps;
    Registry::get().add(&d);

    d.id = "hudium.coords";
    d.name = "HUDium Coordinates";
    d.description = "Player position";
    d.default_y = 52;
    d.update_interval_ms = 100;
    d.render = renderCoords;
    Registry::get().add(&d);
}

void onFrame(uint64_t now) {
    const auto count = ++frames;
    if (windowStart == 0) windowStart = now;
    const auto elapsed = now - windowStart;
    if (elapsed >= 500) {
        fps = static_cast<int>(count * 1000ull / elapsed);
        frames = 0;
        windowStart = now;
    }
}

void setPosition(float x, float y, float z) {
    px = x;
    py = y;
    pz = z;
    havePosition = true;
}

}
