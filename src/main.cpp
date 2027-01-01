#include "core/Registry.hpp"
#include "game/Game.hpp"
#include "launcher/Launcher.hpp"
#include <pl/Mod.hpp>
#include <cstring>
#include <dlfcn.h>
#include <fcntl.h>
#include <unistd.h>
#include "Hooks.hpp"
#include "core/Diag.hpp"

namespace {

int registerWidget(const HudiumWidgetDesc* d) { return hudium::Registry::get().add(d); }
int unregisterWidget(const char* id) { return id && hudium::Registry::get().remove(id); }
void invalidate(const char* id) { if (id) hudium::Registry::get().invalidate(id); }
const HudiumApiV1 kApi{HUDIUM_API_VERSION, sizeof(HudiumApiV1), registerWidget, unregisterWidget, invalidate};

void* (*dlopenOriginal)(const char*, int) = nullptr;
bool started = false;

void startGame() {
    if (started) return;
    started = true; // set first: install() calls dlopen itself
    started = hudium::game::install(hudium::launcher::frame);
}

void* dlopenDetour(const char* name, int flags) {
    void* handle = dlopenOriginal(name, flags);
    if (handle && name && !(flags & RTLD_NOLOAD) && std::strstr(name, "libminecraftpe.so")) startGame();
    return handle;
}

// Mods can load in helper processes; only act in the game process (same check as GenderMod).
bool gameProcess() {
    char command[256]{};
    const int fd = open("/proc/self/cmdline", O_RDONLY);
    if (fd < 0) return false;
    const auto size = read(fd, command, sizeof(command) - 1);
    close(fd);
    return size > 0 && (std::strncmp(command, "org.levimc.", 11) == 0
        || std::strcmp(command, "com.mojang.minecraftpe") == 0);
}

class HudiumMod {
public:
    static HudiumMod& instance() {
        static HudiumMod mod;
        return mod;
    }
    bool load(pl::mod::ModContext& context) {
        gendermod::diag::init(context.configDir());
        hudium::launcher::start(context.id(), context.configDir());
        return true;
    }
    bool enable(pl::mod::ModContext&) {
        if (!gameProcess()) return true;
        if (void* game = dlopen("libminecraftpe.so", RTLD_NOW | RTLD_NOLOAD)) {
            startGame();
            dlclose(game);
            return true;
        }
        namespace hooks = bedrocktools::hooks;
        auto libdl = hooks::openLibrary("libdl.so");
        auto* symbol = reinterpret_cast<void*>(hooks::symbol(libdl, "dlopen"));
        const bool ok = hooks::install(symbol, reinterpret_cast<void*>(dlopenDetour),
            reinterpret_cast<void**>(&dlopenOriginal)) != nullptr;
        hooks::closeLibrary(libdl);
        return ok;
    }
    bool disable(pl::mod::ModContext&) { return true; }
    bool unload(pl::mod::ModContext&) { return true; }
};

}

extern "C" __attribute__((visibility("default"))) const HudiumApiV1* Hudium_GetApi(uint32_t version) {
    return version == HUDIUM_API_VERSION ? &kApi : nullptr;
}

PL_REGISTER_MOD(HudiumMod, HudiumMod::instance())
