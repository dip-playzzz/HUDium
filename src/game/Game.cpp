// The only file that touches Minecraft internals.
#include "Game.hpp"
#include "widgets/Builtin.hpp"
#include "Hooks.hpp"
#include <bedrocktools/memory/Signatures.hpp>
#include <bedrocktools/sdk/world/Actor.hpp>
#include <EGL/egl.h>

namespace hudium::game {
namespace {

void (*frameCallback)() = nullptr;
void (*tickOriginal)(void*) = nullptr;
EGLBoolean (*swapOriginal)(EGLDisplay, EGLSurface) = nullptr;
bedrocktools::hooks::Handle tickHook = nullptr, swapHook = nullptr;

void tickDetour(void* actor) {
    tickOriginal(actor);
    if (!actor) return;
    const auto p = reinterpret_cast<bedrocktools::sdk::Player*>(actor)->position();
    widgets::setPosition(p.x, p.y, p.z);
}

EGLBoolean swapDetour(EGLDisplay display, EGLSurface surface) {
    if (frameCallback) frameCallback();
    return swapOriginal(display, surface);
}

}

bool install(void (*onFrame)()) {
    using namespace bedrocktools;
    frameCallback = onFrame;
    if (!swapHook) {
        auto egl = hooks::openLibrary("libEGL.so");
        auto* swap = reinterpret_cast<void*>(hooks::symbol(egl, "eglSwapBuffers"));
        swapHook = hooks::install(swap, reinterpret_cast<void*>(swapDetour), reinterpret_cast<void**>(&swapOriginal));
        hooks::closeLibrary(egl);
    }
    if (!tickHook && memory::resolveAll("libminecraftpe.so")) {
        auto* tick = reinterpret_cast<void*>(memory::resolve(memory::SignatureId::NormalTick));
        tickHook = hooks::install(tick, reinterpret_cast<void*>(tickDetour), reinterpret_cast<void**>(&tickOriginal));
    }
    // Frames alone are enough for the menu and FPS; coordinates need the tick hook.
    return swapHook != nullptr;
}

}
