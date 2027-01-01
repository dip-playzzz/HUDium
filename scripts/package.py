import json, sys, zipfile

library, output = sys.argv[1], sys.argv[2]
manifest = {
    "type": "preload-native",
    "name": "HUDium",
    "author": "dip-playzzz",
    "description": "Modular HUD framework",
    "version": "0.1.0",
    "minecraft_versions": ["1.26.71*"],
    "entry": "libHUDium.so",
}
with zipfile.ZipFile(output, "w", zipfile.ZIP_DEFLATED) as z:
    z.writestr("manifest.json", json.dumps(manifest, indent=2))
    z.write(library, "libHUDium.so")
