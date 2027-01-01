# HUDium 0.1.0

Modular HUD framework for Minecraft Bedrock 1.26.71 in LeviLauncher (arm64).

Milestone 1: widget registry, public C API (`include/hudium/Api.h`), FPS and Coordinates widgets,
enable/scale/opacity settings, drag in the launcher HUD editor, saved positions.

Not yet: layout profiles, themes, per-world config, other widgets.
**Not yet tested on a device.**

## Build
Push to GitHub; download `HUDium-mcmod` from the Actions run and import it in LeviLauncher.

## Third-party widgets
Find `libHUDium.so` with `dlopen(..., RTLD_NOLOAD)`, get `Hudium_GetApi(1)` and call `register_widget`.
See `src/widgets/Builtin.cpp`. Unregister before your mod unloads.
A crash inside a widget still crashes the game.

## Credits
Signature scanner, hooks and SDK headers: BedrockTools (MIT), see `third_party/bedrocktools/LICENSE`.
