<p align="center">
  <img src="docs/cover.png" width="100%" alt="Lucia Morph • dev by syst3m — illustrated cover">
</p>

<h1 align="center">Keep Lucia’s face. Change her look.</h1>

<p align="center">Try on NPC outfits and body shapes in GTA VI story mode.<br>Rotate the 3D preview, pick a skin tone and wear your last look again next time.</p>

<p align="center">
  <a href="https://github.com/ssyst3mfr/lucia-morph/releases/download/v0.8.1/LuciaMorph-v0.8.1.zip"><img src="docs/download.svg" width="242" alt="Download Lucia Morph v0.8.1 ZIP"></a>
  <a href="docs/CATALOGUE.md"><img src="docs/browse.svg" width="242" alt="Browse 709 catalogue entries"></a>
</p>

<p align="center"><b>Windows x64</b> &nbsp; · &nbsp; GTA VI <b>1.0.2.1</b> &nbsp; · &nbsp; <a href="https://github.com/ACDevkit/vicehook">ViceHook</a> required</p>

<p align="center"><a href="docs/FR.md">Français</a> · <a href="#install">Install</a> · <a href="#controls">Controls</a> · <a href="#troubleshooting">Troubleshooting</a> · <a href="https://github.com/ssyst3mfr/lucia-morph/releases/tag/v0.8.1">Release notes</a></p>

## Your first look

On foot as Lucia, press **F4** and open **Recommended**. Start with **Vicki** for 15 outfits or **Mandy** for 9. Use the arrows to switch outfits without applying each one. Rotate the model in 45° steps with **Z / X** or **W / X** on AZERTY.

![Illustrated menu guide showing Vicki, the outfit selector and the skin toggle](docs/first-look.svg)

| What stays | What changes | What comes back |
| --- | --- | --- |
| Lucia’s face, hair and makeup stay with your character. | The selected NPC supplies the outfit and body shape. Press **T** to compare Lucia’s skin with the NPC’s. | A confirmed choice returns when you next play as Lucia. Press **R** to restore your original look and clear it. |

**Want a different style?** Try **Jobs → 028 Club DJ**, **Jobs → 125 Yacht captain** or **Pedestrians → 170 Street artist**. The first number is the row in the menu. Use **Page Up / Down** to jump nine rows at a time.

<details>
<summary><b>Explore all six categories</b> · 709 entries</summary>

| Category | Rows | Start here |
| --- | ---: | --- |
| [Recommended](docs/CATALOGUE.md#recommended) | 2 | Vicki, Mandy |
| [Pedestrians](docs/CATALOGUE.md#pedestrians) | 186 | Business suit, Mountain biker, Skater |
| [Jobs](docs/CATALOGUE.md#jobs) | 180 | Flight attendant, Beach DJ, Firefighter |
| [Public Services](docs/CATALOGUE.md#public-services) | 45 | Police officers and patrols |
| [Groups](docs/CATALOGUE.md#groups) | 9 | Cash City, Final Chapter, Guardia |
| [Missions](docs/CATALOGUE.md#missions) | 287 | Extras, local events and street scenes |

**707 entries have numbered outfits.** Motocross and Psychic only offer **Auto**. Some variants look alike, and the game can reject incompatible combinations. [Open the full index](docs/CATALOGUE.md) and use **Ctrl + F** to find a name.

</details>

## Install

You need GTA VI **story mode 1.0.2.1** (build `1794606036`) on Windows x64 and a working [ViceHook](https://github.com/ACDevkit/vicehook) installation. Developed with [VODKA](https://github.com/skuza-oss/vodka). Other game builds are blocked. The ZIP includes the mod and its banner. You only need SixNG to build from source.

### Download and copy two files

1. Close the game and [download LuciaMorph-v0.8.1.zip](https://github.com/ssyst3mfr/lucia-morph/releases/download/v0.8.1/LuciaMorph-v0.8.1.zip). Choose the release ZIP under **Assets** if you’re on the release page.
2. Extract it. Copy **`MorphMenu.asi`** and **`LuciaMorph.png`** from inside `mods` into the folder that already contains `ViceHook.dll`. Back up old copies before replacing them.
3. Launch story mode, switch to Lucia and step outside. Press <kbd>F4</kbd> or hold <kbd>LB</kbd> and click the right stick.

### One-command PowerShell install

With the game closed, open PowerShell **in any directory**. Change only the final path to the folder containing `ViceHook.dll`. Keep the quotes.

```powershell
& ([scriptblock]::Create((Invoke-WebRequest -UseBasicParsing 'https://raw.githubusercontent.com/ssyst3mfr/lucia-morph/v0.8.1/install.ps1').Content)) -ModsDir 'D:\VODKA\mods'
```

The [installer](https://github.com/ssyst3mfr/lucia-morph/blob/v0.8.1/install.ps1) checks the ZIP’s SHA-256 digest and backs up the old plugin and banner before updating. It preserves your saved look, ViceHook and other plugins.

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

Run `Get-FileHash .\LuciaMorph-v0.8.1.zip -Algorithm SHA256` in the download directory and compare the result with the [published checksum](https://github.com/ssyst3mfr/lucia-morph/releases/download/v0.8.1/LuciaMorph-v0.8.1.zip.sha256). If they differ, download the release again before installing.

</details>

## Controls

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

<details>
<summary><b>Show keyboard positions</b> · QWERTY and AZERTY</summary>

![Keyboard positions for QWERTY and AZERTY](docs/keys.svg)

</details>

## Troubleshooting

<details>
<summary><b>F4 does nothing or the banner is missing</b></summary>

Close the ViceHook console. Check for nested mods folders, duplicate ASIs, or another mod using F4. If you also use Leonida Undead, assign it a different menu key. Check `ViceHook.log` for `Lucia Morph 0.8.1`. Verify the game build and that ViceHook supports overlay textures, gamepad input and spawning. Keep `LuciaMorph.png` beside the ASI or you’ll see a text title.

</details>

<details>
<summary><b>The preview is hidden, the outfit is refused or the skin looks wrong</b></summary>

The temporary actor stands in the game world. Move into daylight and turn away from walls. If the preview fails, **Enter** can attempt a direct application. The mod checks for required clothing and attempts to restore your look if verification fails.

**Lucia’s skin** replaces compatible body skin pieces. **NPC skin** keeps the donor pieces. Switch with **T** to compare seams, proportions and tattoos. Press **←** on outfit 01 to try **Auto**, which uses the game’s default spawn choice and can vary between sessions.

</details>

<details>
<summary><b>My selection disappeared or I want to reset it</b></summary>

Apply a numbered outfit and wait for confirmation. On the next launch, let Lucia stand on foot for about four seconds before opening the menu. Opening it early skips automatic application for that session. The mods folder must be writable. The last look is shared across saves in that installation.

To reset, press **R** or **Y** in the menu. If the game won’t start, close it and move `LuciaMorph.last` out of the mods folder. Move `MorphMenu.asi` out too if the problem persists.

</details>

<details>
<summary><b>Update, roll back or uninstall</b></summary>

Use the installer from the new release with the game closed to update. To roll back, restore the previous two files from the `LuciaMorph-backup-…` folder and remove their `.bak` extensions. To uninstall, press **R**, close the game and remove only `MorphMenu.asi`, `LuciaMorph.png` and any remaining `LuciaMorph.last`. Keep shared dependencies.

</details>

[Report a problem](https://github.com/ssyst3mfr/lucia-morph/issues/new) with your game build, keyboard layout, category, row number, outfit, skin mode and relevant lines from `ViceHook.log`. Remove personal paths first.

## Development

[Build and test](docs/BUILD.md) · [Changelog](CHANGELOG.md) · [MIT license](LICENSE) · [Credits and dependencies](NOTICE.md)

<sub>Made by <a href="https://github.com/ssyst3mfr">syst3m</a> for single-player use. Independent fan project, unaffiliated with Rockstar Games or Take-Two Interactive. The cover is AI-generated artwork and the menu guide is a diagram. In-game results depend on the selected model.</sub>
