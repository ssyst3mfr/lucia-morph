# Building Lucia Morph

Use Windows x64, Visual Studio 2022 or newer with the MSVC C++ desktop workload and Windows SDK, Node.js 22+ and PowerShell. The tree includes the minimal ViceHook SDK declarations, export list and VISE catalogue with attribution. You do not need a running game or ViceHook.dll to execute the offline checks.

## Local inputs

Use a local 1.0.2.1 game installation and the corresponding [SixNG](https://github.com/holdmysocks/SixNG) index. In SixNG, index the game archives and populate the ped model catalogue. Point SIXNG_INDEX at the directory containing both packs.json (entries with stream offsets) and ped_models.json (v5 by_model entries with resource and outfits). Use the same game copy for both inputs.

```powershell
$env:GAME_DIR = 'D:\Games\GTAVI'
$env:SIXNG_INDEX = 'D:\SixNG\index'
.\menu.cmd
if ($LASTEXITCODE) { throw 'Build failed' }
.\package.ps1
```

1. kit-index.cjs reads the wardrobe metadata in packs.rpf and resolves inherited categories. variants.cjs indexes outfit IDs. layers.cjs follows included garments to restore missing clothing layers. Generated numeric tables stay in build/.
2. MSVC builds CheckMenu.exe and runs it against disposable collections. The checks cover repeated applications, head preservation, story and NPC skin previews, clothing layers, rejected changes, input mappings, unique labels and preference round trips.
3. The plugin and banner are in build/. Banner.ps1 can regenerate the artwork on Windows with Georgia, Bahnschrift and Segoe UI. package.ps1 writes a ZIP and checksum under dist/. New builds can differ in timestamps and hashes. Update the version, installer digest and documentation before publishing your own release.

## Runtime checklist

Check both layouts with Win + Space while the menu is visible. Compare T on Vicki and Mandy, rotate the preview and verify face, skin, clothes and tattoos. Try Vicki outfit 13, Auto, an immediate Enter while loading and a cancelled preview. Restore with R. Apply another outfit, restart and wait for automatic resume. Check ViceHook.log for preview verification and restoration. These visual and timing checks require the game.

## Code map

- Menu.cpp handles input, backup, application, verification and startup.
- Preview.hpp owns the staging actor, disposable collections and model streaming references.
- HeadMerge.hpp builds both preview and player collections. Collection.hpp contains build-specific read access and checks.
- Studio.hpp, Labels.hpp and LastLook.hpp implement the overlay, display names and persisted selection.

The supported build is deliberately pinned. Revalidate the collection layout, function signatures, offsets and input data before supporting any other game build.
