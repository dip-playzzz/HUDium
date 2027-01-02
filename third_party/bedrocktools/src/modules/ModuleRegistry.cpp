#include "ModuleRegistry.hpp"
#include "hud/armorhud.hpp"
#include "hud/potionhud.hpp"
#include "hud/keystrokes.hpp"
#include "hud/compass.hpp"
#include "crash/Crash.hpp"

ModuleRegistry& ModuleRegistry::get() {
    static ModuleRegistry registry;
    return registry;
}

Module* ModuleRegistry::find(std::string_view id) const {
    const auto it = mById.find(id);
    return it == mById.end() ? nullptr : it->second;
}

const std::vector<Module*>& ModuleRegistry::modules() const {
    return mView;
}

void ModuleRegistry::initialize() {
    if (mInitialized) return;
    for (auto* module : mView) module->onInit();
    mInitialized = true;
}

void ModuleRegistry::onFrame() {
    for (auto* module : mView) {
        if (!module->enabled) continue;
        hudium::crash::Scope scope(module->name);
        try { module->onFrame(); }
        catch (...) { hudium::crash::report(module->name, "exception in onFrame"); module->setMasterEnabled(false); }
    }
}

bool ModuleRegistry::onMouseEvent(int button, bool isDown) {
    bool consumed = false;
    for (auto* module : mView) if (module->onMouseEvent(button, isDown)) consumed = true;
    return consumed;
}

void ModuleRegistry::setKeybindBlocked(bool blocked) {
    mKeybindBlocked = blocked;
}

bool ModuleRegistry::keybindBlocked() const {
    return mKeybindBlocked;
}

void registerAllModules() {
    auto& registry = ModuleRegistry::get();
    if (!registry.modules().empty()) return;
    registry.emplace<ArmorHudModule>();
    registry.emplace<PotionHudModule>();
    registry.emplace<KeystrokesModule>();
    registry.emplace<CompassModule>();
    registry.emplace<ElytraModule>();
}
