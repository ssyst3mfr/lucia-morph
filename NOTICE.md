# Credits and scope

Lucia Morph is an independent single-player project by syst3m (@ssyst3mfr). It is unaffiliated with Rockstar Games, Take-Two Interactive, or the authors of the tools below. Game and product names belong to their respective owners.

**Licence.** Since v0.9.0, Lucia Morph is distributed under the GNU General Public License v3.0 or later (see [LICENSE](LICENSE)), because it includes code adapted from GPL-3.0-or-later projects. Versions up to v0.8.1 were MIT. Third-party notices and licences below still apply to their parts.

## KLVS and Z-ROX

The body-control store layout, the skeleton routines used to pose the preview and the skin measurements come from **KLVS and Z-ROX**, through ModMee. Z-ROX is GPL-3.0-or-later and asks every work that uses its code, tables, addresses or method to credit **"KLVS and Z-ROX"**. Its notice is kept in [third_party/modmee/NOTICE-Z-ROX.md](third_party/modmee/NOTICE-Z-ROX.md).

## ModMee Character Editor

`Engine.inc` (the per-actor skin sort), `ShapeRuntime.hpp`, `PreviewPose.hpp` and `SkinMatch.hpp` are adapted from or measured with the ModMee Character Editor (GPL-3.0-or-later). Its licence and notices are in [third_party/modmee](third_party/modmee). ModMee credits SixNG (holdmysocks, GPL-3.0) for the body-control names and the skin overlay data.

## Other projects

- [ViceHook](https://github.com/ACDevkit/vicehook) by Ethan Aldrich. The minimal SDK headers and export definitions in third_party/vicehook are MIT licensed. ViceHook.dll is a separate runtime prerequisite.
- [VISE](https://github.com/letilav0/VISE) by letilav0 (MIT). The model catalogue and references for the 1.0.2.1 wardrobe collection layout and model streaming calls come from VISE. See third_party/vise/LICENSE.
- [Kerosene](https://github.com/ACDevkit/Kerosene) by ACDevkit and contributors (MIT). VISE credits its model list to Kerosene. The Outfit Maker clothing IDs and categories in `ShopCatalog.inc` come from Kerosene's wardrobe catalogue. See third_party/vise/LICENSE-Kerosene.
- [ExtendedShops](https://github.com/iMex6K/ExtendedShops) by iMex6K. Only its public API header is included, unchanged, in third_party/extendedshops, as its author allows. ExtendedShops itself is optional and not distributed.
- [MinHook](https://github.com/TsudaKageyu/minhook) by Tsuda Kageyu (BSD 2-Clause), in third_party/minhook, used to observe the game's own outfit changes and to pose the preview.
- [SixNG](https://github.com/holdmysocks/SixNG) is a separate tool used for local index generation and as a format reference. The JavaScript build tools read local metadata to generate numeric lookup tables. No SixNG binary, game archives, character meshes or game textures are distributed here.
- Native identifiers and signatures were checked against the ViceHook SDK and [ScriptHook VI NativeDB](https://github.com/modpapi/scripthook-vi) (build 1794606036, [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)). The plugin uses a subset of identifiers with local wrapper names.

This project contains no game files, game audio, game animations, meshes or textures.
