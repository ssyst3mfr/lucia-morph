<p align="center">
  <img src="docs/cover.png" width="100%" alt="Lucia Morph • dev by syst3m — illustrated cover">
</p>

<h1 align="center">Keep Lucia’s face. Change her look.</h1>

<p align="center">Wear any NPC’s body and outfit in GTA VI story mode, with Lucia’s head.<br>Preview it on a live mannequin, tune the skin, then build your own outfits piece by piece.</p>

<p align="center">
  <a href="https://github.com/ssyst3mfr/lucia-morph/releases/download/v0.9.1/LuciaMorph-v0.9.1.zip"><img src="docs/download.svg" width="242" alt="Download Lucia Morph v0.9.1 ZIP"></a>
  <a href="docs/CATALOGUE.md"><img src="docs/browse.svg" width="242" alt="Browse 709 catalogue entries"></a>
  <a href="https://ko-fi.com/ssyst3m" title="You want to support me? Buy me a coffee"><img src="docs/support.svg" width="242" alt="You want to support me? Buy me a coffee"></a>
</p>

<p align="center"><b>Windows x64</b> &nbsp; · &nbsp; GTA VI <b>1.0.2.1</b> &nbsp; · &nbsp; <a href="https://github.com/ACDevkit/vicehook">ViceHook</a> required</p>

<p align="center"><a href="docs/FR.md">Français</a> · <a href="#install">Install</a> · <a href="#controls">Controls</a> · <a href="#troubleshooting">Troubleshooting</a> · <a href="https://github.com/ssyst3mfr/lucia-morph/releases/tag/v0.9.1">Release notes</a></p>

## What’s new in 0.9.1

- **Repair for an invisible Lucia.** If a save loads her without a head, the mod gives her own head and body back and keeps the clothes she still wears. **Restore Lucia** does the same on demand.
- **Her look follows her.** When you play as Jason and Lucia joins you, or when you switch back to her, the mod puts back the last look you applied if the game removed it.

Version 0.9.0 brought:

- **The NPC’s real body.** Every model now gives Lucia its own silhouette and outfit, read on the exact NPC, while Lucia keeps her head and height. The look survives outfit changes, clothing shops and reloads.
- **Outfit Maker.** Browse 5,476 clothing items, accessories and beauty options (21,595 colour variants) by section and category. Click an item to try it on the mannequin, pick a colour from the swatches, then press **Apply to Lucia**.
- **Remove all clothes.** One click removes every garment, including the NPC’s own, so you can start an outfit from a bare body. Head, skin, body shape, hair, makeup and body art stay. **Undo** brings the previous look back.
- **A new menu.** A cleaner layout with mouse support, a live mannequin on the right, search in English or French, favourites, skin tone sliders and a camera toolbar.

## Your first look

On foot as Lucia, press **F4**. The menu opens on the left; the mannequin on the right shows what you will get.

<p align="center">
  <img src="docs/menu-models.png" width="49%" alt="Lucia Morph menu: model list, outfit selector, skin settings and Apply look">
  <img src="docs/menu-outfit-maker.png" width="49%" alt="Outfit Maker: sections, categories, item list, colour swatches and Remove all clothes">
</p>
<p align="center"><sub>Menu layout. In game, the right half shows the live mannequin.</sub></p>

1. Start in **Featured** with **Vicki** (15 outfits) or **Mandy** (9). Use **‹ ›** beside *Outfit 3 of 9* to browse variants.
2. Under **Skin**, choose **Lucia** for Lucia’s own skin or **NPC** for the donor’s. Drag the sliders to adjust the tone, or turn on **Auto match**.
3. Press **Apply look**. Your choice comes back automatically next time you play as Lucia. **Restore Lucia** brings back her original look.
4. Open **Outfit Maker** to change single pieces. **Remove all clothes** gives you a clean base. Items you click only change the mannequin until you press **Apply to Lucia**.

**Looking for something specific?** Press **Ctrl + F** and type *DJ*, *police*, *bikini* or *plage*. Search works in English and French. Press **F** or the star to add a model to **Favorites**.

<details>
<summary><b>Explore all tabs</b> · 709 entries</summary>

| Tab | Rows | Start here |
| --- | ---: | --- |
| [Featured](docs/CATALOGUE.md#recommended) | 2 | Vicki, Mandy |
| [City](docs/CATALOGUE.md#pedestrians) | 186 | Business suit, Mountain biker, Skater |
| [Jobs](docs/CATALOGUE.md#jobs) | 180 | Flight attendant, Beach DJ, Firefighter |
| [Services](docs/CATALOGUE.md#public-services) | 45 | Police officers and patrols |
| [Groups](docs/CATALOGUE.md#groups) | 9 | Cash City, Final Chapter, Guardia |
| [Story](docs/CATALOGUE.md#missions) | 287 | Extras, local events and street scenes |
| Favorites | — | Models you starred |

Some variants look alike, and the game can reject incompatible combinations. [Open the full index](docs/CATALOGUE.md).

</details>

## Install

You need GTA VI **story mode 1.0.2.1** (build `1794606036`) on Windows x64 and a working [ViceHook](https://github.com/ACDevkit/vicehook) installation. Developed with [VODKA](https://github.com/skuza-oss/vodka). Other game builds are blocked. [ExtendedShops](https://github.com/iMex6K/ExtendedShops) is optional: when it is installed, its styles appear in Outfit Maker.

### Download and copy two files

1. Close the game and [download LuciaMorph-v0.9.1.zip](https://github.com/ssyst3mfr/lucia-morph/releases/download/v0.9.1/LuciaMorph-v0.9.1.zip).
2. Extract it. Copy **`MorphMenu.asi`** and **`LuciaMorph.png`** from inside `mods` into the folder that already contains `ViceHook.dll`. Back up old copies before replacing them.
3. Launch story mode, switch to Lucia and step outside. Press <kbd>F4</kbd> or hold <kbd>LB</kbd> and click the right stick.

### One-command PowerShell install

With the game closed, open PowerShell **in any directory**. Change only the final path to the folder containing `ViceHook.dll`. Keep the quotes.

```powershell
& ([scriptblock]::Create((Invoke-WebRequest -UseBasicParsing 'https://raw.githubusercontent.com/ssyst3mfr/lucia-morph/v0.9.1/install.ps1').Content)) -ModsDir 'D:\VODKA\mods'
```

The [installer](https://github.com/ssyst3mfr/lucia-morph/blob/v0.9.1/install.ps1) checks the ZIP’s SHA-256 digest and backs up the old plugin and banner before updating. It keeps your saved look, ViceHook and other plugins.

<details>
<summary><b>Check your folder layout and verify the download</b></summary>

```text
vodka/
└── mods/
    ├── ViceHook.dll         existing runtime
    ├── MorphMenu.asi        Lucia Morph plugin
    ├── LuciaMorph.png       menu banner
    └── LuciaMorph.last      created after the first successful change
```

Run `Get-FileHash .\LuciaMorph-v0.9.1.zip -Algorithm SHA256` in the download directory and compare the result with the [published checksum](https://github.com/ssyst3mfr/lucia-morph/releases/download/v0.9.1/LuciaMorph-v0.9.1.zip.sha256). If they differ, download the release again before installing.

</details>

## Controls

Everything in the menu can be clicked. Drag on the mannequin to move it. Keyboard and controller still work:

| Action | QWERTY | AZERTY | Controller |
|---|---|---|---|
| Open / close | F4 | F4 | LB + right stick click / B |
| Change tab | Q / E | A / E | LB / RB |
| Select model or item | ↑ / ↓ | ↑ / ↓ | D-pad up / down |
| Change outfit or colour | ← / → | ← / → | D-pad left / right |
| Jump a page | PgUp / PgDn | PgUp / PgDn | — |
| Rotate mannequin | Z / X | W / X | — |
| Search | Ctrl + F | Ctrl + F | — |
| Favorite | F | F | — |
| Switch skin base | T | T | — |
| Apply | Enter | Enter | A |
| Back to models (Outfit Maker) | Backspace | Backspace | B |

Keyboard hints follow the foreground window’s Windows input layout. Switch with **Win + Space**.

## Troubleshooting

<details>
<summary><b>F4 does nothing or the banner is missing</b></summary>

Close the ViceHook console. Check for nested mods folders, duplicate ASIs, or another mod using F4. Look in `ViceHook.log` for `Lucia Morph 0.9.1`. Check the game build and that ViceHook supports overlay textures, gamepad input and spawning. Keep `LuciaMorph.png` beside the ASI, or you’ll see a text title.

</details>

<details>
<summary><b>The mannequin is hidden, the outfit is refused or the body looks wrong</b></summary>

The mannequin stands at a fixed spot, and the menu sets the time to noon while it is open. Time, date and pause come back when you close it. If a model fails to load, the mannequin shows its outfit without the NPC’s body profile, and `ViceHook.log` says so. The mod checks every change and restores your previous look if the game refuses it.

**Lucia** skin keeps Lucia’s own skin; **NPC** keeps the donor’s. Compare both for seams and tattoos.

</details>

<details>
<summary><b>My selection disappeared or I want to reset it</b></summary>

Apply a look and wait for confirmation. On the next launch, let Lucia stand on foot for a few seconds before opening the menu. The mods folder must be writable. The last look is shared across saves in that installation.

To reset, press **Restore Lucia**. If the game won’t start, close it and move `LuciaMorph.last` out of the mods folder. If the problem persists, move `MorphMenu.asi` out too.

</details>

<details>
<summary><b>Lucia is invisible, or has no head or body</b></summary>

The save probably kept a look from a mod that is no longer installed, so the game loads Lucia without the parts it can’t find. This can come from any mod that changes characters.

1. Install Lucia Morph 0.9.1 or later and load the save.
2. Stand on foot as Lucia and wait about ten seconds. If her head is missing, the mod puts back only the missing parts and says so on screen.
3. If nothing happens, press **F4**, then **Restore Lucia**.
4. Once she looks right, save to a **new slot** and keep the old one.

If that fails, load a save made before you installed the other mod. Lucia Morph never changes Jason, so it can’t repair him. This repair has only been checked offline: please [report](https://github.com/ssyst3mfr/lucia-morph/issues/new) how it goes, with the `repair` lines from `ViceHook.log`.

</details>

<details>
<summary><b>Update, roll back or uninstall</b></summary>

To update, run the installer from the new release with the game closed. To roll back, restore the previous two files from the `LuciaMorph-backup-…` folder and remove their `.bak` extensions. To uninstall, press **Restore Lucia**, then **save your game** before closing it: the save keeps the look Lucia wears at that moment. Then close the game and remove only `MorphMenu.asi`, `LuciaMorph.png` and any `LuciaMorph.last*` files. Keep shared dependencies.

</details>

[Report a problem](https://github.com/ssyst3mfr/lucia-morph/issues/new) with your game build, keyboard layout, model, outfit, skin mode and the relevant lines from `ViceHook.log`. Remove personal paths first.

## Development and credits

[Build and test](docs/BUILD.md) · [Changelog](CHANGELOG.md) · [GPL-3.0-or-later](LICENSE) · [Credits and dependencies](NOTICE.md)

Body-control layout, preview posing and skin measurements: **KLVS and Z-ROX**, through the ModMee Character Editor (GPL-3.0-or-later). Clothing catalogue: Kerosene (MIT), via VISE. Thanks to ViceHook, VISE, SixNG and MinHook.

<sub>Made by <a href="https://github.com/ssyst3mfr">syst3m</a> for single-player use. Independent fan project, unaffiliated with Rockstar Games or Take-Two Interactive. The cover is AI-generated artwork. The menu images are rendered from the mod’s own drawing code with a placeholder mannequin. In-game results depend on the selected model.</sub>
