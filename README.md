# HUDium

A customizable HUD mod for Minecraft Bedrock in LeviLauncher.

## Features
- FPS, Coordinates, Clock, Session Timer, Speed, Distance
- Custom Text with {fps} {x} {y} {z}
- ArmorHUD, PotionHUD (list or tiles), Keystrokes with CPS, Compass
- Elytra Angle: view angle and durability while an elytra is equipped
- Public C API for third-party widgets (`include/hudium/Api.h`)

## System Requirements
- Android ARM64, LeviLauncher
- Minecraft Bedrock 1.26.71
- BedrockTools is not required

## Installation
1. Download `HUDium.mcmod` from Releases.
2. Import it in LeviLauncher and enable it.

## Settings
Enable modules in the mod menu and drag them in the HUD editor.
HUDium's own widgets have themes, scale, opacity and four layouts.

## Troubleshooting
- Disable BedrockTools and duplicate HUD mods.
- Check `hudium.log` in the mod config folder for `====crash` lines.

## Known limits
- No Android View edit screen and no health bar or hotbar replacement.
- Themes and layouts do not apply to ArmorHUD, PotionHUD, Keystrokes, Compass or Elytra Angle.

## Credits
Runtime, SDK, ArmorHUD, PotionHUD, Keystrokes and Compass come from
[BedrockTools](https://github.com/QYCottage/BedrockTools) (MIT), see `third_party/bedrocktools/LICENSE`.

## Contact
Open an issue on GitHub.

## License
MIT, see `LICENSE`.
