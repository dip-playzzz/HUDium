# HUDium 1.0.0
HUD mod for Minecraft Bedrock 1.26.71 in LeviLauncher (arm64). Not yet tested on a device.

## Features
- HUDium widgets: FPS, Coordinates (on); Clock, Session Timer, Speed, Distance, Custom Text (off)
- Custom text placeholders: {fps} {x} {y} {z}
- Per widget: scale, opacity, themes (5 = custom colors). Four layouts for HUDium widgets.
- Ported from BedrockTools (off by default): ArmorHUD, PotionHUD, Keystrokes (with CPS), Compass

## Not included
Android View edit screen, health bar / hotbar replacement, in-game clock.
Themes and layouts do not affect the four ported modules; they have their own settings.

## Logs
`hudium.log` in the mod config folder. Problems are marked `====crash`.
A killed app (for example low memory) leaves no line.

## Credits
Runtime, SDK and the four ported modules: BedrockTools (MIT), `third_party/bedrocktools/LICENSE`.
Public widget API: `include/hudium/Api.h`.
