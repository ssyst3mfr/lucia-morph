# Building Lucia Morph

Use Windows x64, Visual Studio 2022 or newer with the MSVC C++ desktop workload and Windows SDK, Node.js 22+ and PowerShell. The tree includes the minimal ViceHook SDK declarations, export list, VISE catalogue, MinHook sources, the ExtendedShops API header and the ModMee notices, each with its licence. You do not need a running game or ViceHook.dll to execute the offline checks.

## Local inputs

Use a local 1.0.2.1 game installation and the corresponding [SixNG](https://github.com/holdmysocks/SixNG) index. In SixNG, index the game archives and populate the ped model catalogue. Point SIXNG_INDEX at the directory containing packs.json (entries with stream offsets), ped_models.json (v5 by_model entries with resource and outfits), shops_v1.json and asset_drawables_v2.json. Use the same game copy for both inputs.

```powershell
$env:GAME_DIR = 'D:\Games\GTAVI'
$env:SIXNG_INDEX = 'D:\SixNG\index'
.\menu.cmd
if ($LASTEXITCODE) { throw 'Build failed' }
.\package.ps1
```

1. kit-index.cjs reads the wardrobe metadata in packs.rpf and resolves inherited categories. variants.cjs indexes outfit IDs. layers.cjs follows included garments to restore missing clothing layers. outfit-index.cjs builds the Outfit Maker item and donor tables. Generated numeric tables stay in build/.
2. MSVC builds MinHook, then CheckMenu.exe and runs it against disposable collections. The checks cover repeated applications, head preservation, story and NPC skin previews, clothing layers, rejected changes, the repair of a broken look, input mappings, unique labels, preference round trips, body-profile transfer between donors, Outfit Maker sections, Remove all clothes and mouse hit areas. It also writes build/preview.html, a static render of each menu screen made with the real drawing code.
3. The plugin and banner are in build/. Banner.ps1 can regenerate the artwork on Windows with Georgia, Bahnschrift and Segoe UI. package.ps1 writes a ZIP and checksum under dist/. New builds can differ in timestamps and hashes. Update the version, installer digest and documentation before publishing your own release.

## Runtime checklist

Check both layouts with Win + Space while the menu is visible. Compare the Lucia and NPC skin bases on Vicki and Mandy, rotate the mannequin and verify face, skin, body shape, clothes and tattoos. Apply two different donors in a row and check that the second keeps nothing of the first. In Outfit Maker, try Remove all clothes, Undo, colour swatches and Apply to Lucia, then visit a clothing shop. Restore Lucia, apply another look, restart and wait for automatic resume. ViceHook.log reports the body profile counts and scale for every change. These visual and timing checks require the game.

## Code map

- Menu.cpp handles input, backup, application, verification and startup.
- Preview.hpp owns the mannequin, disposable collections and model streaming references. PreviewClock, PreviewLocation, PreviewPose, PreviewHair and CameraLock handle time, position, pose, hair and the camera while the menu is open.
- ShapeRuntime.hpp reads and writes body controls; ShopWardrobe.hpp and DressObserver.hpp keep the look through shops and the game's own outfit changes. Tone.hpp and SkinMatch.hpp handle skin tone.
- OutfitMaker.hpp, OutfitPreview.hpp, ShopCatalog.hpp and OutfitNames.hpp implement Outfit Maker. ModelSearch.hpp and FavoriteModels.hpp implement search and favourites.
- HeadMerge.hpp builds both preview and player collections. Collection.hpp contains build-specific read access and checks.
- Repair.hpp finds what is missing from a broken look and lists Lucia's own parts; CheckRepair.hpp tests it.
- Studio.hpp draws the whole menu and owns its hit areas. Labels.hpp and LastLook.hpp hold display names and the persisted selection.

The supported build is deliberately pinned. Revalidate the collection layout, function signatures, offsets and input data before supporting any other game build.
