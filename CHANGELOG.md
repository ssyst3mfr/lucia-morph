# Lucia Morph v0.9.0

**Every NPC now gives Lucia its real body, and a new Outfit Maker lets you build looks piece by piece.** The menu has been redesigned around a live mannequin and works with the mouse.

## What changed

**The NPC's real body.** The body profile is read on the exact NPC model once it has settled, then fitted onto Lucia's own profile, so a second donor keeps nothing of the first. Lucia keeps her head and her height (scale 0.942). The look survives the game's outfit changes, clothing shops and a script reload. ViceHook.log reports how many body controls were found, how many differ from Lucia and the scale reached.

**Outfit Maker.** 21,595 catalogued pieces are grouped into 5,476 items with colour variants, sorted into Clothing, Accessories and Body & beauty. Clicking an item only changes the mannequin; Apply to Lucia changes your character. ExtendedShops styles appear when that mod is installed.

**Remove all clothes and Undo.** One click removes every garment and accessory, including the NPC's own, while the head, skin, body shape, hair, makeup, nails, tattoos and piercings stay. Undo restores the look from before the last Outfit Maker change.

**A redesigned menu.** Dark theme with clear hover, selected and disabled states, mouse support everywhere, seven tabs (Featured, City, Jobs, Services, Groups, Story, Favorites), search in English and French, favourites, outfit stepper, Lucia or NPC skin base with centred tone sliders and Auto match, a camera toolbar, and colour swatches in Outfit Maker. The mannequin stands at a fixed spot at noon; time, date and pause come back when the menu closes.

**Licence.** Lucia Morph now includes code adapted from the ModMee Character Editor and is distributed under GPL-3.0-or-later. Body-control layout, preview posing and skin measurements are credited to KLVS and Z-ROX. See NOTICE.md.

## Install or update

Close the game. With ViceHook installed, run this from any PowerShell directory. Replace only `D:\VODKA\mods` with the full path of the folder containing `ViceHook.dll`.

```powershell
& ([scriptblock]::Create((Invoke-WebRequest -UseBasicParsing 'https://raw.githubusercontent.com/ssyst3mfr/lucia-morph/v0.9.0/install.ps1').Content)) -ModsDir 'D:\VODKA\mods'
```

For manual installation, extract **LuciaMorph-v0.9.0.zip** and copy the two files inside its mods folder next to ViceHook.dll. Your saved look is kept.

## Test status

Offline checks pass: 33 test groups covering body-profile transfer, scale, Outfit Maker sections, Remove all clothes, mouse hit areas and saved looks. In game, the body transfer was checked on Mandy, Vicki and several pedestrians (48 of 48 body controls, scale 0.942). The new menu layout and Remove all clothes were built after that test and have not yet been checked in game; shop purchases and Auto variants were not retested. Use [Issues](https://github.com/ssyst3mfr/lucia-morph/issues) for feedback.

# Lucia Morph v0.8.1

**English is now the default language throughout the in-game menu.** This update covers the six categories, all 707 catalogue entries, skin options, button prompts, 3D preview status, notifications and error messages. Vicki and Mandy are under **Recommended**.

Keyboard layout detection is independent of the menu language. Use **Q/E** and **Z/X** on QWERTY or **A/E** and **W/X** on AZERTY. Controller bindings and the saved look format are unchanged. The [French guide](https://github.com/ssyst3mfr/lucia-morph/blob/v0.8.1/docs/FR.md) remains available.

## Install or update

Close the game. With ViceHook installed, run this from any PowerShell directory. Replace only `D:\VODKA\mods` with the full path of the folder containing `ViceHook.dll`.

```powershell
& ([scriptblock]::Create((Invoke-WebRequest -UseBasicParsing 'https://raw.githubusercontent.com/ssyst3mfr/lucia-morph/v0.8.1/install.ps1').Content)) -ModsDir 'D:\VODKA\mods'
```

For manual installation, extract **LuciaMorph-v0.8.1.zip** and copy the two files inside its mods folder next to ViceHook.dll. Keep your existing LuciaMorph.last to resume your previous selection. Launch GTA VI story mode 1.0.2.1, switch to Lucia and press F4 on foot.

[Full controls and troubleshooting](https://github.com/ssyst3mfr/lucia-morph/tree/v0.8.1#controls)

# Lucia Morph v0.8.0

First public release by **syst3m** for GTA VI story mode 1.0.2.1 on Windows x64. The interface is in French.

[Installation and controls](https://github.com/ssyst3mfr/lucia-morph#install) · [Guide en français](https://github.com/ssyst3mfr/lucia-morph/blob/main/docs/FR.md)

## What changed

**A preview that follows your selection.** The original preview used a temporary character’s head. The preview now reads the active character’s facial items and uses the same outfit assembly code as the final application. Pressing T invalidates the previous preview and rebuilds it with the selected skin mode. An untouched copy of the donor outfit is retained for confirmation, so the preview’s modified skin does not get applied a second time.

**Two skin options.** Early tests showed that a skin tone setting could be accepted by the game while the body retained its original colour. The default mode replaces compatible upper and lower skin pieces and the matching extra slot when present. The alternative preserves the donor skin. Compare both for tattoos and outfit fit.

**Outfit variants and clothing layers.** Browse 707 entries in six groups, including Vicki’s 15 outfits and Mandy’s 9. Move left from the first outfit for Auto. The build pipeline follows included clothing layers. This addresses missing pieces such as the layers under Vicki’s outfit 13. The mod checks the result before displaying or confirming a change and tries to restore the previous appearance if live verification fails.

**Keyboard layout support.** QWERTY uses Q/E and Z/X. AZERTY uses A/E and W/X. Hints follow the active Windows keyboard layout, with controller navigation retained. The monochrome menu includes a custom banner, readable French labels and a rotatable preview.

**Automatic resume.** After a successful change, the plugin stores the model, variant and skin choice. It waits for Lucia on foot before restoring the selection. R or Y in the menu restores the original look and clears the saved choice.

## Installation

Close the game. Open PowerShell **in any directory**. Replace only `D:\VODKA\mods` at the end of the command with the full path to the folder containing `ViceHook.dll`. Keep the quotes around the path.

```powershell
& ([scriptblock]::Create((Invoke-WebRequest -UseBasicParsing 'https://raw.githubusercontent.com/ssyst3mfr/lucia-morph/v0.8.0/install.ps1').Content)) -ModsDir 'D:\VODKA\mods'
```

Alternatively, download **LuciaMorph-v0.8.0.zip** below and copy the two files from its mods directory next to ViceHook.dll. Keep only one MorphMenu.asi. The .sha256 file contains the archive digest.

## Test status and limitations

Offline tests passed for merge logic, skin modes, clothing layers, keyboard mappings, catalogue labels and save/restore. The installer was exercised on Windows PowerShell 5.1 and PowerShell 7. The updated preview and automatic keyboard switching still need in-game confirmation.

The preview uses a temporary actor in the world. Walls and lighting can affect visibility. Some models have incompatible parts, and Auto can choose another outfit on restart. The skin toggle currently requires the keyboard. Use [Issues](https://github.com/ssyst3mfr/lucia-morph/issues) for feedback.
