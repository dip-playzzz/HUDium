#pragma once
namespace hudium::game {
// Hooks the player tick and eglSwapBuffers. Requires libminecraftpe.so to be loaded.
bool install(void (*onFrame)());
}
