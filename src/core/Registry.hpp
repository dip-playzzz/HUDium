#pragma once
#include <hudium/Api.h>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace hudium {

struct Item {
    bool isText{};
    float x{}, y{}, w{}, h{}, size{};
    uint32_t color{};
    std::string text;
    bool operator==(const Item&) const = default;
};

struct Settings {
    bool enabled = true;
    float x = 0, y = 0, scale = 1, opacity = 1;
    int theme = 0; // 0 dark, 1 light, 2 AMOLED, 3 glass, 4 minimal, 5 custom
    uint32_t textColor = 0xFFFFFFFF, bgColor = 0x80000000;
};

struct Widget {
    std::string id, name, description;
    int32_t priority{};
    uint32_t interval{};
    void* user{};
    decltype(HudiumWidgetDesc::render) render{};
    decltype(HudiumWidgetDesc::on_enable) onEnable{};
    decltype(HudiumWidgetDesc::on_disable) onDisable{};
    Settings settings;
    std::vector<Item> items; // final screen-space output
    float width{}, height{};
    uint64_t nextUpdate{};
    int failures{};
    bool dirty = true;
    bool failed = false;
};

class Registry {
public:
    static Registry& get();
    bool add(const HudiumWidgetDesc* desc);
    bool remove(const std::string& id);
    void setEnabled(const std::string& id, bool enabled);
    void (*onFailure)(const char* id) = nullptr;
    // key: x, y, scale, opacity, theme, textColor, bgColor. Bad values are ignored.
    bool set(const std::string& id, const std::string& key, const std::string& value);
    void invalidate(const std::string& id);
    // Runs due widgets; returns those whose output changed.
    std::vector<std::shared_ptr<Widget>> update(uint64_t nowMs);
    std::shared_ptr<Widget> find(const std::string& id);
    std::vector<std::shared_ptr<Widget>> all();
    // Recursive: widgets may call the API from inside their callbacks.
    std::recursive_mutex& mutex() { return mMutex; }

private:
    std::vector<std::shared_ptr<Widget>> mWidgets;
    std::recursive_mutex mMutex;
};

}
