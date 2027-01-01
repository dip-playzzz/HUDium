/* HUDium public widget API, version 1. Plain C ABI so other mods can use any compiler. */
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HUDIUM_API_VERSION 1u

/* Use these as colors to follow the user's theme. */
#define HUDIUM_COLOR_TEXT 0x00000001u
#define HUDIUM_COLOR_BG 0x00000002u

typedef struct HudiumCanvas HudiumCanvas;

/* Coordinates are relative to the widget's top-left corner, before scaling. Colors are 0xAARRGGBB. */
typedef struct HudiumCanvasOps {
    void (*rect)(HudiumCanvas*, float x, float y, float w, float h, uint32_t argb);
    void (*text)(HudiumCanvas*, float x, float y, float size, uint32_t argb, const char* utf8);
    void (*set_bounds)(HudiumCanvas*, float w, float h);
} HudiumCanvasOps;

typedef struct HudiumWidgetDesc {
    uint32_t struct_size;        /* sizeof(HudiumWidgetDesc) */
    const char* id;              /* unique, e.g. "author.widget" */
    const char* name;
    const char* description;
    float default_x, default_y;
    uint32_t update_interval_ms; /* 0 = every frame */
    int32_t priority;            /* higher draws on top */
    void* user;
    /* Draw the widget. Return 0 on success. Three failures in a row disable the widget.
       Must not throw C++ exceptions. */
    int (*render)(void* user, HudiumCanvas*, const HudiumCanvasOps*);
    void (*on_enable)(void* user);  /* may be NULL */
    void (*on_disable)(void* user); /* may be NULL */
} HudiumWidgetDesc;

typedef struct HudiumApiV1 {
    uint32_t version;
    uint32_t struct_size;
    int (*register_widget)(const HudiumWidgetDesc*); /* 1 on success */
    int (*unregister_widget)(const char* id);        /* 1 on success */
    void (*invalidate)(const char* id);              /* redraw on the next frame */
} HudiumApiV1;

/* Exported by libHUDium.so as "Hudium_GetApi". Returns NULL for unsupported versions. */
typedef const HudiumApiV1* (*HudiumGetApiFn)(uint32_t version);

#ifdef __cplusplus
}
#endif
