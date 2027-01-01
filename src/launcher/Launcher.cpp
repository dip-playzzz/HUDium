// The only file that talks to LeviLauncher's mod menu, drawing and HUD editor.
#include "Launcher.hpp"
#include "core/Registry.hpp"
#include "widgets/Builtin.hpp"
#include "crash/Crash.hpp"
#include <pl/ModMenu.hpp>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <mutex>
#include <set>

namespace hudium::launcher {
namespace {

std::string owner;
std::filesystem::path file;
nlohmann::json saved = nlohmann::json::object();
std::set<std::string> known;
int layout = 0; // 0 default, 1 PvP, 2 survival, 3 building
bool ready = false;
std::string layoutKey(const std::string& id) { return layout ? std::to_string(layout) + "/" + id : id; }
bool savePending = false;
uint64_t saveAt = 0;
std::mutex saveMutex; // menu callbacks and frames run on different threads

uint64_t nowMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

void store(const Widget& w) {
    const auto& s = w.settings;
    std::lock_guard lock(saveMutex);
    saved[layoutKey(w.id)] = {{"enabled", s.enabled}, {"x", s.x}, {"y", s.y}, {"scale", s.scale},
        {"opacity", s.opacity}, {"theme", s.theme}, {"textColor", s.textColor}, {"bgColor", s.bgColor}};
    savePending = true;
    saveAt = nowMs() + 500; // dragging sends many changes
}

void writeFile() {
    std::error_code ec;
    std::filesystem::create_directories(file.parent_path(), ec);
    auto temp = file;
    temp += ".tmp";
    {
        std::ofstream out(temp, std::ios::trunc);
        out << nlohmann::json{{"version", 1}, {"widgets", saved}}.dump(2);
        if (!out) return;
    }
    std::filesystem::rename(temp, file, ec);
}

void load() {
    std::ifstream in(file);
    if (!in) return;
    auto root = nlohmann::json::parse(in, nullptr, false);
    if (root.is_object() && root.value("widgets", nlohmann::json()).is_object()) {
        saved = root["widgets"];
        return;
    }
    in.close();
    std::error_code ec; // keep the broken file for inspection, start from defaults
    auto broken = file;
    broken += ".broken";
    std::filesystem::rename(file, broken, ec);
}

void restore(Widget& w) {
    nlohmann::json entry;
    {
        std::lock_guard lock(saveMutex);
        entry = saved.value(layoutKey(w.id), nlohmann::json());
    }
    if (!entry.is_object()) return;
    const auto* it = &entry;
    for (const char* key : {"x", "y", "scale", "opacity", "theme"}) {
        const auto v = it->find(key);
        if (v != it->end() && v->is_number()) Registry::get().set(w.id, key, std::to_string(v->get<float>()));
    }
    for (const char* key : {"textColor", "bgColor"}) {
        const auto v = it->find(key);
        if (v == it->end() || !v->is_number_unsigned()) continue;
        char hex[12];
        std::snprintf(hex, sizeof hex, "#%08X", v->get<uint32_t>());
        Registry::get().set(w.id, key, hex);
    }
    const auto e = it->find("enabled");
    if (e != it->end() && e->is_boolean()) Registry::get().setEnabled(w.id, e->get<bool>());
}

void onToggle(std::string_view id, bool enabled) {
    auto& registry = Registry::get();
    std::lock_guard lock(registry.mutex());
    const std::string key(id);
    registry.setEnabled(key, enabled);
    if (auto w = registry.find(key)) store(*w);
}

void onConfig(std::string_view id, std::string_view name, std::string_view value) {
    auto& registry = Registry::get();
    std::lock_guard lock(registry.mutex());
    const std::string key(id);
    const std::string field = name == "hudPosX" ? "x" : name == "hudPosY" ? "y" : std::string(name);
    if (!registry.set(key, field, std::string(value))) return;
    if (auto w = registry.find(key)) store(*w);
}

void onGlobal(std::string_view, std::string_view name, std::string_view value) {
    const std::string text(value);
    if (name == "text") {
        widgets::setCustomText(text.c_str());
        Registry::get().invalidate("hudium.text");
    } else if (name == "layout") {
        const int next = std::clamp(std::atoi(text.c_str()), 0, 3);
        {
            std::lock_guard lock(saveMutex);
            layout = next;
        }
        for (auto& w : Registry::get().all()) restore(*w);
    } else {
        return;
    }
    std::lock_guard lock(saveMutex);
    saved["_global"][std::string(name)] = text;
    savePending = true;
    saveAt = nowMs() + 500;
}

void announceGlobal() {
    std::string text = "HUDium {fps}";
    {
        std::lock_guard lock(saveMutex);
        const auto g = saved.value("_global", nlohmann::json::object());
        if (g.is_object()) {
            if (g.contains("text") && g["text"].is_string()) text = g["text"].get<std::string>();
            if (g.contains("layout") && g["layout"].is_string()) layout = std::clamp(std::atoi(g["layout"].get<std::string>().c_str()), 0, 3);
        }
    }
    widgets::setCustomText(text.c_str());
    pl::modmenu::ModuleBuilder builder("hudium.settings", "HUDium Settings");
    builder.description("Layout: 0 Default, 1 PvP, 2 Survival, 3 Building. Applies to HUDium widgets.")
        .modId(owner)
        .defaultEnabled(true)
        .hideInHudEditor(true)
        .onConfigChanged(onGlobal)
        .config("layout", "Layout", pl::modmenu::ConfigType::SliderInt, std::to_string(layout), "0", "3")
        .config("text", "Custom text", pl::modmenu::ConfigType::Text, text);
    builder.registerModule();
}

void announce(Widget& w) {
    restore(w);
    pl::modmenu::ModuleBuilder builder(w.id, w.name);
    builder.description(w.description)
        .modId(owner)
        .defaultEnabled(w.settings.enabled)
        .onToggle(onToggle)
        .onConfigChanged(onConfig)
        .config("scale", "Scale", pl::modmenu::ConfigType::SliderFloat, std::to_string(w.settings.scale), "0.5", "3.0")
        .config("opacity", "Opacity", pl::modmenu::ConfigType::SliderFloat, std::to_string(w.settings.opacity), "0.0", "1.0")
        .config("theme", "Theme (0 Dark, 1 Light, 2 AMOLED, 3 Glass, 4 Minimal, 5 Custom)",
            pl::modmenu::ConfigType::SliderInt, std::to_string(w.settings.theme), "0", "5")
        .config("textColor", "Custom text color", pl::modmenu::ConfigType::Color, "#FFFFFFFF")
        .config("bgColor", "Custom background", pl::modmenu::ConfigType::Color, "#80000000");
    if (builder.registerModule()) known.insert(w.id);
}

void submit(const Widget& w) {
    std::vector<pl::modmenu::DrawCommand> commands;
    for (const auto& item : w.items) {
        pl::modmenu::DrawCommand c;
        c.type = item.isText ? pl::modmenu::DrawCommandType::Text : pl::modmenu::DrawCommandType::RectFilled;
        c.x = item.x;
        c.y = item.isText ? item.y + item.size * 0.8f : item.y;
        c.w = item.w;
        c.h = item.h;
        c.size = item.size;
        c.color = item.color;
        c.text = item.text;
        commands.push_back(std::move(c));
    }
    pl::modmenu::submitDrawCommands(w.id, commands);

    std::vector<pl::modmenu::HudEditorElement> elements;
    if (!w.items.empty()) {
        pl::modmenu::HudEditorElement e;
        e.elementId = w.id;
        e.displayName = w.name;
        e.x = w.settings.x;
        e.y = w.settings.y;
        e.width = w.width;
        e.height = w.height;
        e.gridSize = 8;
        e.snapFlags = pl::modmenu::HudSnapGrid | pl::modmenu::HudSnapElements | pl::modmenu::HudSnapScreenCenter;
        elements.push_back(std::move(e));
    }
    pl::modmenu::submitHudEditorElements(w.id, elements);
}

}

void start(const std::string& modId, const std::filesystem::path& configDir) {
    owner = modId;
    file = configDir / "hudium.json";
    load();
    widgets::registerBuiltin();
    Registry::get().onFailure = [](const char* id) { crash::report(id, "widget failed 3 times and was disabled"); };
    announceGlobal();
    ready = true;
}

void frame() {
    if (!ready) return;
    const auto now = nowMs();
    widgets::onFrame(now);
    auto& registry = Registry::get();

    // Pick up widgets registered or removed by other mods since the last frame.
    std::set<std::string> live;
    for (auto& w : registry.all()) {
        live.insert(w->id);
        if (!known.count(w->id)) announce(*w);
    }
    for (auto it = known.begin(); it != known.end();) {
        if (live.count(*it)) { ++it; continue; }
        pl::modmenu::submitDrawCommands(*it, {});
        pl::modmenu::submitHudEditorElements(*it, {});
        pl::modmenu::unregisterModule(*it);
        it = known.erase(it);
    }

    for (auto& w : registry.update(now)) submit(*w);

    std::lock_guard lock(saveMutex);
    if (savePending && now >= saveAt) {
        writeFile();
        savePending = false;
    }
}

}
