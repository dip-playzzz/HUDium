#include "core/Registry.hpp"
#include "core/Runtime.hpp"
#include <pl/Mod.hpp>

namespace {

int registerWidget(const HudiumWidgetDesc* d) { return hudium::Registry::get().add(d); }
int unregisterWidget(const char* id) { return id && hudium::Registry::get().remove(id); }
void invalidate(const char* id) { if (id) hudium::Registry::get().invalidate(id); }
const HudiumApiV1 kApi{HUDIUM_API_VERSION, sizeof(HudiumApiV1), registerWidget, unregisterWidget, invalidate};

class HudiumMod {
public:
    static HudiumMod& instance() {
        static HudiumMod mod;
        return mod;
    }
    bool load(pl::mod::ModContext& c) { return bedrocktools::core::Runtime::get().load(c); }
    bool enable(pl::mod::ModContext& c) { return bedrocktools::core::Runtime::get().enable(c); }
    bool disable(pl::mod::ModContext& c) { return bedrocktools::core::Runtime::get().disable(c); }
    bool unload(pl::mod::ModContext& c) { return bedrocktools::core::Runtime::get().unload(c); }
};

}

extern "C" __attribute__((visibility("default"))) const HudiumApiV1* Hudium_GetApi(uint32_t version) {
    return version == HUDIUM_API_VERSION ? &kApi : nullptr;
}

PL_REGISTER_MOD(HudiumMod, HudiumMod::instance())
