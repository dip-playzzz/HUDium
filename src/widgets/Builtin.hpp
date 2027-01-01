#pragma once
#include <cstdint>

namespace hudium::widgets {
void registerBuiltin();
void onFrame(uint64_t nowMs);
void setPosition(float x, float y, float z);
void setCustomText(const char* text);
}
