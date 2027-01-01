// Built-in widgets use only the public API, the same as third-party mods.
#include "Builtin.hpp"
#include "core/Registry.hpp"
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <mutex>
#include <string>

namespace hudium::widgets {
namespace {

std::atomic<float> px{0}, py{0}, pz{0};
std::atomic_bool havePosition{false};
std::atomic<uint32_t> frames{0};
uint64_t windowStart = 0;
int fps = 0;
std::atomic<float> speed{0}, travelled{0};
std::mutex textMutex;
std::string customText = "HUDium";
const auto sessionStart = std::chrono::steady_clock::now();
float lastX = 0, lastZ = 0;

float textWidth(const char* s, float size) {
    float width = 0;
    for (; *s; ++s) {
        if (std::strchr(" .:il1!|", *s)) width += size * 0.28f;
        else if (std::strchr("mwMW", *s)) width += size * 0.8f;
        else width += size * 0.55f;
    }
    return width;
}

void label(HudiumCanvas* c, const HudiumCanvasOps* ops, const char* text) {
    constexpr float size = 16.f;
    const float width = textWidth(text, size) + 12.f;
    ops->rect(c, 0, 0, width, size + 8, HUDIUM_COLOR_BG);
    ops->text(c, 6, 4, size, HUDIUM_COLOR_TEXT, text);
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

int renderClock(void*, HudiumCanvas* c, const HudiumCanvasOps* ops) {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
    localtime_r(&now, &local);
    char text[16];
    std::strftime(text, sizeof text, "%H:%M", &local);
    label(c, ops, text);
    return 0;
}

int renderSession(void*, HudiumCanvas* c, const HudiumCanvasOps* ops) {
    const auto s = static_cast<long>(std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::steady_clock::now() - sessionStart).count());
    char text[48];
    std::snprintf(text, sizeof text, "Session %02ld:%02ld:%02ld", s / 3600, s / 60 % 60, s % 60);
    label(c, ops, text);
    return 0;
}

int renderSpeed(void*, HudiumCanvas* c, const HudiumCanvasOps* ops) {
    char text[40];
    std::snprintf(text, sizeof text, "Speed: %.1f b/s", speed.load());
    label(c, ops, text);
    return 0;
}

int renderDistance(void*, HudiumCanvas* c, const HudiumCanvasOps* ops) {
    char text[40];
    std::snprintf(text, sizeof text, "Distance: %.0f", travelled.load());
    label(c, ops, text);
    return 0;
}

int renderCustom(void*, HudiumCanvas* c, const HudiumCanvasOps* ops) {
    std::string text;
    {
        std::lock_guard lock(textMutex);
        text = customText;
    }
    const auto replace = [&text](const char* key, const std::string& value) {
        const auto at = text.find(key);
        if (at != std::string::npos) text.replace(at, std::strlen(key), value);
    };
    replace("{fps}", std::to_string(fps));
    replace("{x}", std::to_string(static_cast<int>(std::floor(px.load()))));
    replace("{y}", std::to_string(static_cast<int>(std::floor(py.load()))));
    replace("{z}", std::to_string(static_cast<int>(std::floor(pz.load()))));
    if (!text.empty()) label(c, ops, text.c_str());
    return 0;
}

}

void setCustomText(const char* text) {
    std::lock_guard lock(textMutex);
    customText = std::string(text).substr(0, 80);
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

    const auto addOff = [&d](const char* id, const char* name, float y, uint32_t interval, auto render) {
        d.id = id;
        d.name = name;
        d.description = name;
        d.default_y = y;
        d.update_interval_ms = interval;
        d.render = render;
        if (Registry::get().add(&d)) Registry::get().setEnabled(id, false);
    };
    addOff("hudium.clock", "HUDium Clock", 84, 1000, renderClock);
    addOff("hudium.session", "HUDium Session Timer", 116, 500, renderSession);
    addOff("hudium.speed", "HUDium Speed", 148, 250, renderSpeed);
    addOff("hudium.distance", "HUDium Distance", 180, 500, renderDistance);
    addOff("hudium.text", "HUDium Custom Text", 212, 250, renderCustom);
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
    if (havePosition) {
        const float step = std::hypot(x - lastX, z - lastZ);
        if (step < 10.f) { // larger jumps are teleports or world changes
            travelled = travelled + step;
            speed = step * 20.f;
        }
    }
    lastX = x;
    lastZ = z;
    px = x;
    py = y;
    pz = z;
    havePosition = true;
}

}
