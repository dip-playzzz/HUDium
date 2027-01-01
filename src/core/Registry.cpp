#include "Registry.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>

struct HudiumCanvas {
    std::vector<hudium::Item> items;
    float width = 0, height = 0;
};

namespace hudium {
namespace {

void rect(HudiumCanvas* c, float x, float y, float w, float h, uint32_t argb) {
    if (c && c->items.size() < 256) c->items.push_back({false, x, y, w, h, 0, argb, {}});
}
void text(HudiumCanvas* c, float x, float y, float size, uint32_t argb, const char* utf8) {
    if (c && utf8 && c->items.size() < 256) c->items.push_back({true, x, y, 0, 0, size, argb, utf8});
}
void setBounds(HudiumCanvas* c, float w, float h) {
    if (c) { c->width = w; c->height = h; }
}
const HudiumCanvasOps kOps{rect, text, setBounds};

uint32_t themed(uint32_t argb, const Settings& s) {
    constexpr uint32_t text[] = {0xFFFFFFFF, 0xFF101010, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF};
    constexpr uint32_t bg[] = {0x80000000, 0xC0F0F0F0, 0xFF000000, 0x30FFFFFF, 0x00000000};
    const bool custom = s.theme >= 5;
    if (argb == HUDIUM_COLOR_TEXT) return custom ? s.textColor : text[s.theme];
    if (argb == HUDIUM_COLOR_BG) return custom ? s.bgColor : bg[s.theme];
    return argb;
}

uint32_t fade(uint32_t argb, float opacity) {
    const auto alpha = static_cast<uint32_t>((argb >> 24) * opacity + 0.5f);
    return (argb & 0x00FFFFFFu) | (alpha << 24);
}

}

Registry& Registry::get() {
    static Registry registry;
    return registry;
}

bool Registry::add(const HudiumWidgetDesc* d) {
    if (!d || d->struct_size < sizeof(HudiumWidgetDesc) || !d->id || !*d->id || !d->name || !d->render) return false;
    std::lock_guard lock(mMutex);
    if (find(d->id)) return false;
    auto w = std::make_shared<Widget>();
    w->id = d->id;
    w->name = d->name;
    w->description = d->description ? d->description : "";
    w->priority = d->priority;
    w->interval = d->update_interval_ms;
    w->user = d->user;
    w->render = d->render;
    w->onEnable = d->on_enable;
    w->onDisable = d->on_disable;
    w->settings.x = d->default_x;
    w->settings.y = d->default_y;
    mWidgets.push_back(w);
    std::stable_sort(mWidgets.begin(), mWidgets.end(),
        [](const auto& a, const auto& b) { return a->priority < b->priority; });
    if (w->onEnable) w->onEnable(w->user);
    return true;
}

bool Registry::remove(const std::string& id) {
    std::lock_guard lock(mMutex);
    auto w = find(id);
    if (!w) return false;
    if (w->settings.enabled && w->onDisable) w->onDisable(w->user);
    w->render = nullptr; // an in-progress update() snapshot must not call it again
    std::erase(mWidgets, w);
    return true;
}

void Registry::setEnabled(const std::string& id, bool enabled) {
    std::lock_guard lock(mMutex);
    auto w = find(id);
    if (!w || w->settings.enabled == enabled) return;
    w->settings.enabled = enabled;
    w->dirty = true;
    if (enabled) {
        w->failed = false;
        w->failures = 0;
        if (w->onEnable) w->onEnable(w->user);
    } else if (w->onDisable) {
        w->onDisable(w->user);
    }
}

bool Registry::set(const std::string& id, const std::string& key, const std::string& value) {
    std::lock_guard lock(mMutex);
    auto w = find(id);
    if (!w) return false;
    auto& s = w->settings;
    if (key == "textColor" || key == "bgColor") {
        const std::string hex = !value.empty() && value[0] == '#' ? value.substr(1) : value;
        char* last = nullptr;
        auto color = static_cast<uint32_t>(std::strtoul(hex.c_str(), &last, 16));
        if ((hex.size() != 6 && hex.size() != 8) || *last) return false;
        if (hex.size() == 6) color |= 0xFF000000u;
        (key == "textColor" ? s.textColor : s.bgColor) = color;
        w->dirty = true;
        return true;
    }
    char* end = nullptr;
    const float v = std::strtof(value.c_str(), &end);
    if (end == value.c_str() || !std::isfinite(v)) return false;
    if (key == "x") s.x = std::clamp(v, 0.f, 10000.f);
    else if (key == "y") s.y = std::clamp(v, 0.f, 10000.f);
    else if (key == "scale") s.scale = std::clamp(v, 0.5f, 3.f);
    else if (key == "opacity") s.opacity = std::clamp(v, 0.f, 1.f);
    else if (key == "theme") s.theme = std::clamp(static_cast<int>(v), 0, 5);
    else return false;
    w->dirty = true;
    return true;
}

void Registry::invalidate(const std::string& id) {
    std::lock_guard lock(mMutex);
    if (auto w = find(id)) w->dirty = true;
}

std::shared_ptr<Widget> Registry::find(const std::string& id) {
    std::lock_guard lock(mMutex);
    for (auto& w : mWidgets) if (w->id == id) return w;
    return nullptr;
}

std::vector<std::shared_ptr<Widget>> Registry::all() {
    std::lock_guard lock(mMutex);
    return mWidgets;
}

std::vector<std::shared_ptr<Widget>> Registry::update(uint64_t now) {
    std::lock_guard lock(mMutex);
    std::vector<std::shared_ptr<Widget>> changed;
    for (auto& w : all()) {
        const bool visible = w->settings.enabled && !w->failed;
        if (!visible) {
            if (w->dirty) {
                w->items.clear();
                w->dirty = false;
                changed.push_back(w);
            }
            continue;
        }
        if (!w->render || (!w->dirty && now < w->nextUpdate)) continue;
        const bool forced = w->dirty;
        w->dirty = false;
        w->nextUpdate = now + w->interval;

        HudiumCanvas canvas;
        if (w->render(w->user, &canvas, &kOps) != 0) {
            if (++w->failures >= 3) {
                w->failed = true;
                w->items.clear();
                changed.push_back(w);
                if (onFailure) onFailure(w->id.c_str());
            }
            continue;
        }
        w->failures = 0;
        const auto& s = w->settings;
        for (auto& item : canvas.items) {
            item.x = s.x + item.x * s.scale;
            item.y = s.y + item.y * s.scale;
            item.w *= s.scale;
            item.h *= s.scale;
            item.size *= s.scale;
            item.color = fade(themed(item.color, s), s.opacity);
        }
        const float width = canvas.width * s.scale, height = canvas.height * s.scale;
        if (forced || canvas.items != w->items || width != w->width || height != w->height) {
            w->items = std::move(canvas.items);
            w->width = width;
            w->height = height;
            changed.push_back(w);
        }
    }
    return changed;
}

}
