<p align="center"><img src="docs/LuciaMorph.png" alt="Lucia Morph — dev by syst3m" width="100%"></p>

# Lucia Morph

**Keep Lucia’s face while you try on NPC outfits and body shapes in GTA VI story mode.** Browse 707 catalogue entries in six groups, rotate a 3D preview, and choose between Lucia’s skin and the model’s own skin. Your last confirmed choice returns the next time you play as Lucia.

[Download v0.8.0](https://github.com/ssyst3mfr/lucia-morph/releases/download/v0.8.0/LuciaMorph-v0.8.0.zip) · [Guide français](docs/FR.md) · [Release notes](CHANGELOG.md) · [Report a problem](https://github.com/ssyst3mfr/lucia-morph/issues)

| Compatibility | Requirements |
|---|---|
| Platform | Windows x64, single-player story mode |
| Game | GTA VI 1.0.2.1, build ID `1794606036` |
| Loader | Working [ViceHook](https://github.com/ACDevkit/vicehook) installation with its overlay, textures, gamepad and spawn APIs. Developed with [VODKA](https://github.com/skuza-oss/vodka). |
| Interface | French menu and model labels, automatic QWERTY / AZERTY hints, Xbox-style controls |

The game, loader and ViceHook are separate prerequisites. SixNG and development tools are only used when building from source. Other game builds are blocked because wardrobe collections and streaming functions depend on this version.

## Install

Close the game. Open PowerShell **in any directory**. Replace only `D:\VODKA\mods` at the end of the command with the full path to the folder containing `ViceHook.dll`. Keep the quotes around the path.

```powershell
& ([scriptblock]::Create((Invoke-WebRequest -UseBasicParsing 'https://raw.githubusercontent.com/ssyst3mfr/lucia-morph/v0.8.0/install.ps1').Content)) -ModsDir 'D:\VODKA\mods'
```

This downloads and runs the [versioned installer](https://github.com/ssyst3mfr/lucia-morph/blob/v0.8.0/install.ps1). It checks the ZIP against an embedded SHA-256 digest and copies two files. Existing copies are backed up in a `LuciaMorph-backup-…` folder with .bak extensions. Your selection, ViceHook and other plugins stay in place.

### Manual installation

1. Download [LuciaMorph-v0.8.0.zip](https://github.com/ssyst3mfr/lucia-morph/releases/download/v0.8.0/LuciaMorph-v0.8.0.zip) from **Releases**. GitHub’s source archives are for developers.
2. Extract the ZIP. Copy the two files **inside** its `mods` folder next to `ViceHook.dll`. Replace old versions after making a backup. Keep just one copy of the plugin.
3. Launch story mode. Switch to Lucia, leave your vehicle and press **F4**. Start with **Recommandé → Vicki** or **Mandy**.

```text
vodka/
└── mods/
    ├── ViceHook.dll         existing runtime
    ├── MorphMenu.asi        Lucia Morph plugin
    ├── LuciaMorph.png       menu banner
    └── LuciaMorph.last      created after the first successful change
```

## Controls

![Keyboard positions for QWERTY and AZERTY](docs/keys.svg)

| Action | QWERTY | AZERTY | Controller |
|---|---|---|---|
| Open | F4 | F4 | LB + right stick click |
| Close | F4 / Esc | F4 / Esc | B |
| Change group | Q / E | A / E | LB / RB |
| Select model | ↑ / ↓ | ↑ / ↓ | D-pad up / down |
| Change outfit | ← / → | ← / → | D-pad left / right |
| Jump nine rows | PgUp / PgDn | PgUp / PgDn | — |
| Rotate preview | Z / X | W / X | X, one direction |
| Switch skin | T | T | — |
| Apply | Enter | Enter | A |
| Restore and forget | R | R | Y in menu |

The keyboard hints follow the foreground window’s Windows input layout. Switch with **Win + Space**. Physical key positions stay the same between QWERTY and AZERTY.

## How it works

- **Browse** — Favorites, passers-by, professions, public services, groups and mission characters. Readable French labels replace internal identifiers. A number distinguishes similar entries. 707 is the catalogue size, including entries that can be unavailable or incompatible.
- **Preview** — The mod builds a temporary actor in the game world and checks the combined outfit before displaying it. The preview and application use the same head, clothing-layer and skin assembly routine. Rotation moves the preview in 45° steps. The camera, walls and lighting can affect visibility.
- **Compare skin modes** — **Peau de Lucia** replaces compatible body skin pieces with Lucia’s story pieces while retaining donor clothing and shape presets. **Peau du PNJ** keeps donor body pieces. Press **T** to rebuild the preview. Skin-specific tattoos, proportions and seams may vary. The preview uses the active character’s facial items, hair and makeup.
- **Choose a variant** — Vicki has 15 indexed outfits and Mandy has 9. Move left from the first to select **Auto**. Auto uses the spawned outfit, which can vary between sessions.
- **Apply** — The plugin saves the original appearance, completes known missing clothing layers and checks the result. A failed post-apply check triggers a restore attempt. A failed preview can still use direct application. Some outfits will be refused.
- **Resume** — The plugin writes a model key, outfit key and skin mode only after verification. It waits for Lucia’s head to be present on foot for about four seconds. Opening the menu early cancels auto-apply for this launch. The setting is shared across saves in that installation. **R / Y** clears it.

## Troubleshooting

| Symptom | What to check |
|---|---|
| F4 does nothing | Close the ViceHook console. Check for another F4 binding, nested mods folders or duplicate ASIs. Look for `Lucia Morph 0.8.0` in `ViceHook.log`. |
| Plugin fails to load | Check the game build and ViceHook exports. Update the runtime from its own project if needed. Other builds use different memory layouts. |
| Banner missing | Place `LuciaMorph.png` next to `MorphMenu.asi`. The plugin falls back to a text title. |
| Preview blank or obscured | Move outside, turn away from walls and try another outfit. Enter can attempt direct application. |
| Skin mismatch, lost tattoos or incompatible pieces | Press T to compare modes. Try a different outfit or Auto. Restore with R if clothing looks wrong. |
| Resume does not run | Wait on foot with Lucia before opening F4. Check that the mods directory is writable. Reapply a numbered outfit after updating. |
| Wrong keys shown | Check the Windows input language for the game window with Win + Space. |
| Installer rejects ZIP | Stop and compare the file with the release checksum. Download the matching release again. |
| Startup problem after a change | Close the game and move `LuciaMorph.last` out of mods. If necessary, move `MorphMenu.asi` out too. |

**Uninstall** — Restore Lucia with R, close the game and remove `MorphMenu.asi`, `LuciaMorph.png` and any remaining `LuciaMorph.last`. Keep shared dependencies. To roll back, restore the previous two files from the backup folder and remove their .bak extensions.

**Report an issue** with the build, keyboard layout, category, label, outfit number, skin mode and a short relevant excerpt from `ViceHook.log`. Redact personal paths. Do not upload game archives.

## Development

[Build and test](docs/BUILD.md) · [MIT license](LICENSE) · [Dependencies and attribution](NOTICE.md)

Original mod by **syst3m**. Independent fan project, unaffiliated with Rockstar Games or Take-Two Interactive.
