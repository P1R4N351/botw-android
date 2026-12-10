# Vendored Eden Duo code

Everything below this directory is other projects' code, copied at the commits named here and compiled into
`libduo_host.so` for the Breath of the Wild and the Tears of the Kingdom builds (`../CMakeLists.txt`; each build links
its own game's title module). Paths are kept as upstream has them, so a file here can be compared with its upstream
copy directly.

| Directory | From | Commit | Licence |
|---|---|---|---|
| `emu/` | [Eden Duo](https://github.com/igawa6/eden-duo) | `9ebc508f2ccf938487217857918a82f42c9c0304` | GPL-3.0-or-later (`emu/LICENSE.txt`; per-file SPDX tags, texts in `emu/LICENSES/`) |
| `companions/` | [P1R4N351/eden-duo-companions](https://github.com/P1R4N351/eden-duo-companions) branch `codex/map-markers` (on `totk-companion`), a fork of [Eden Duo Companions](https://github.com/igawa6/eden-duo-companions): upstream `2169928d2f301aa7bb3b13777ca8a94d0e73961d` plus the Tears of the Kingdom companion (13 commits) | `9a913bcab709a4bbf989a2ad3ebf496aad1430e5` | GPL-3.0 (`companions/LICENSE`); `native/modules/totk_reader/` MIT (`totk_reader/LICENSE.MIT`) |
| `third_party/nlohmann/` | [nlohmann/json](https://github.com/nlohmann/json) `v3.12.0` (`single_include/nlohmann`), the version Eden Duo pins in `cpmfile.json` | tag `v3.12.0` | MIT (`LICENSE.MIT`) |
| `third_party/ankerl/` | [unordered_dense](https://github.com/martinus/unordered_dense) (`include/ankerl`), the commit Eden Duo pins | `7b55cab841` | MIT (`LICENSE`) |
| `third_party/zstd/` | [zstd](https://github.com/facebook/zstd) `lib/`: `zstd.h`, `zstd_errors.h`, `common/`, `decompress/` (without `huf_decompress_amd64.S`: built with `ZSTD_DISABLE_ASM`), the commit Eden Duo pins in `cpmfile.json` (taken from its CPM cache) | `33618c8` | BSD / GPLv2 dual, BSD taken (`LICENSE`: the text of zstd v1.5.7, `f8745da`) |

## What was taken

`emu/`:
- `src/core/mods/`: the dual-screen runtime, all `*.h` and `*.cpp` **except** `mod_re_tools.cpp` and `mod_console.cpp`
  (developer tools, compiled out with `EDEN_DSMOD_BUILD_DEV_TOOLS=0`), `mod_module.cpp`, `mod_romfs_sources.cpp`,
  `mod_sysfont_source.cpp`, `mod_user_source.cpp`, `mod_load_plan.cpp` and `mod_launch_gate.cpp` (emulator-side loaders;
  `../port_module.cpp` and `../port_sources.cpp` stand in for the first four, the last two have no user here);
  `modules/dsmod_module_sdk.h` and its README.
- `src/video_core/dsmod/aux_routing.h`, `texture_readback.h`; `src/core/frontend/framebuffer_layout.h`;
  `src/video_core/textures/astc.{h,cpp}`; `src/common/cityhash.{h,cpp}`.
- Self-contained headers the above include: `src/common/{common_types,swap,common_funcs,scope_exit,math_util,alignment,
  atomic_ops,dsmod_dev_tools,device_power_state}.h`, `src/core/file_sys/vfs/vfs_types.h`.
- `externals/bc_decoder/` (MPL-2.0) and `externals/stb/` (public domain).
- `LICENSE.txt` and the licence texts its files name (`LICENSES/`).

Every other emulator header the runtime includes (`core/core.h`, `core/memory.h`, the kernel, the VFS, ...) is **not**
Eden's: `../shim/` holds the port's stand-ins at the same include paths.

`companions/`:
- `native/modules/01007EF00011E000.cpp`, `01007EF00011E000_actions.h` and every `botw_*.h` that is not a test fixture
  (the Breath of the Wild module; no `*_test.cpp`).
- `packages/BreathOfTheWild/`: `README.md` and `dualscreen/` whole (`manifest.json`, the two per-build data files,
  `ASSETS.provenance.json`, `assets/*.png`, `load-plans/`). The APK packs `dualscreen/` without `load-plans/`
  (`android/build_release.py`); the load plans are not used yet.
- The Tears of the Kingdom module: `native/modules/0100F2C0115B6000.cpp`, `totk_layer.{h,cpp}` (Link's map layer, the
  game's CalcMapLayer rule), `totk_romfs.{h,cpp}`, `totk_reader/` whole
  (MIT: TotK Native's reader, `companion_snapshot.c`, `companion.h` and `companion_state.h` byte for byte the copies in
  `../../runtime/`, which `tests/test_companion_state.py` checks, plus `game_version.h`, `totk_gamedata.*`,
  `totk_reader_ro.*`, `totk_shrines.*`, its README and licence), `wonder_assets.{h,cpp}`, `wonder_font.{h,cpp}` and
  `third_party/stb_truetype.h` (the font and texture decoders it shares with the Super Mario Bros. Wonder module).
- `native/modules/totk_native_actions.h`: the module's item-action table, which only this port fills
  (`../port_module.cpp` binds it to the runtime's DuoPort ABI 3 functions; Eden's loader never does).
- `packages/TearsOfTheKingdom/`: `README.md` and `dualscreen/` whole (`manifest.json`, `ASSETS.provenance.json`,
  `assets/*.png`, `map_tiles.txt` and `totk_font.txt`: names of the player's game files the module reads). The APK
  packs `dualscreen/`.
- `tools/totk/` (`gen_manifest.py`, `gen_map_tiles.py`): the generators of that package's `manifest.json` and
  `map_tiles.txt`, the form in which the package is edited. Not built, not shipped.

Which module a build links, and the sources it needs besides its own file, are set in `../CMakeLists.txt` by
`DUO_TITLE` (`games/games.toml` `title_id` and `duo.module`, passed by `android/Makefile`).

The commit above is on a fork that must be public, with that branch pushed, before any APK built from it is released:
the notice (`../NOTICE.txt`) names it as where the vendored companion code comes from. `build_release.py --check-source
<apk>` fetches it (and Eden Duo's commit and the APK's own) and fails until it is public.

## Local changes

Vendored files are unmodified except:

| File | Change | Why |
|---|---|---|
| `emu/src/core/mods/mod_assets.cpp` | Two `#if !DUO_PORT` ... `#endif // !DUO_PORT` pairs around `OpenPrivateRomFS`, `ModRuntime::RegisterAssetSources` and `ModRuntime::OpenGameRomFS`. No line inside them is changed. | Those three functions open the emulator's content (loader, NCA, PatchManager, system NAND). The port's versions, over its own RomFS reader, are in `../port_sources.cpp`. |
| `companions/native/modules/botw_map_view.h`, `companions/native/modules/01007EF00011E000.cpp` | `map_rotate_chosen` and `prefer_map_view` added to `botw_map_view.h` (one commented block); in the module, the two reads of the minimap's view (`botw::map_view(*h,s.view.cone_pane)`, the 100 ms pass and the 30 Hz camera pass) go through `prefer_map_view(..., map_rotate_chosen(*h))`. Nothing else changes. | Owner's request (2026-11-17): the second screen's minimap is north up by default in both games, and the player chooses (flag `map_rotate`, the package row below; the app's *Second screen map* sets it at start). Upstream mirrors the game's own minimap option. The game's two native states both carry the camera's yaw (`N_MapSR_00` - `P_Light_00`), so each choice is rewritten as that option's native state, and everything that turns with the view (map, arrow, cone, N badge, the pins and quest marks on the disc, the shrine compass) follows it. Not verified on a device or in the desktop host yet. Re-apply after an update: search for `map_rotate`. |
| `companions/packages/BreathOfTheWild/dualscreen/manifest.json` | Ready page widget 87 (the *Area unavailable* label under the disc): its `need_bind` `!botw.ready.area.valid` becomes `local.never.area_unavailable`, a name nothing publishes, so the label never shows. One value in one widget; no widget is added, removed or moved (the TotK generator addresses BotW's widgets by index). | Owner's rule (2026-11-17): what both games' pages have in common behaves the same, and the TotK page shows no caption while the area is unknown. The area name itself (widgets 164, 165) is unchanged. Re-apply after an update: search for `Area unavailable`. |
| `companions/packages/BreathOfTheWild/dualscreen/manifest.json` | The minimap's setting: a top-level `settings` entry (flag `map_rotate`, *Minimap*: *North up* (default 0) / *Rotate with camera*; runtime 17, persisted by the runtime unless a host decides it: in these apps `duo_host.cpp` `ApplyMapPreference` sets it from the app's *Second screen map* at every start, keeps it out of the persisted set and adds a note under the row saying a change there lasts until the game closes), an `open_settings` page action to `@settings`, and `"on_hold": "open_settings"` on Ready widget 4 (the disc's frame). One key on one widget; no widget is added, removed or moved, and no bind changes (the module publishes the chosen turn under its own names). Tears of the Kingdom's package has the same row, flag and hold (`tools/totk/gen_manifest.py` `MAP_SETTING`). | As the module change above. Re-apply after an update: search for `map_rotate` and `open_settings`. |
| `companions/native/modules/botw_champion_toggle.h` (new), `companions/native/modules/botw_ready_panes.h`, `companions/native/modules/01007EF00011E000.cpp`, `companions/native/modules/01007EF00011E000_actions.h` | The left panel's setting and its Champion powers switches, every line marked `champion_toggle`: `botw_champion_toggle.h` (ours, GPL-3.0-or-later) reads the flag `left_mode` and carries out a switch as one write batch (the power's key item byte `+0x24` through the pause-menu manager's cached item, 1.6.0 only, checked live against the pouch snapshot; three ops, every one with its expected bytes); `ReadyPanes` gains `powers` (the left pager stays on the Champions page); the module publishes `botw.ready.left.mode` / `.powers` / `.dots`, the switches (`botw.ready.champion_slot.N.switch.*`, `botw.ready.champions.all_on.on`, `.note`, `botw.ready.champion.N.original`), shows the Champions page in Powers even before a power is obtained, and exports `eden_dsmod_get_write_extensions`; the actions `botw.champion.toggle` (slot * 2 + on) and `botw.champion.all_on`, Powers only. Nothing else changes; Quest details is upstream's pager. | Owner's request (2026-11-18): the same left-panel option in both games, and with Powers each power's On/Off switch. Upstream has neither the option nor a writer. In these apps the write extension is given the runtime's guarded write (`../port_module.cpp`, DuoPort ABI 4); in Eden Duo it is Eden's own write batch. Not verified on a device (`../../android/BOTW.md` lists the checks), so not offered: `ChampionToggle::Verified` is false (no write is requested, no On/Off shown, "Switches not available yet") until those checks pass; when offered, changes apply only in the pause menu. Re-apply after an update: search for `champion_toggle`. |
| `companions/packages/BreathOfTheWild/dualscreen/manifest.json` | The left panel: a second `settings` row (flag `left_mode`, *Left panel*: *Quest details* (default 0) / *Champion powers*), `"on_hold": "open_settings"` on Ready widgets 163 and 169 (the left pager's swipe areas), `need_bind` `botw.ready.left.dots` on the current-page dots 205-207 and `&& botw.ready.left.dots == 1` in the derived gates `pp_ready_underlay_194` / `195` / `196` (the dimmed dots), and, appended after widget 989, the switches (four forms per Champions row of the four-row layout, a tap area for the two tappable ones), *Turn all on* and the line under the panel, with their derived gates (`cp4_N_*`, `cp_all_on`, `cp_note`) and actions (`champion_power_N_0/1`, `champion_power_all_on`). No widget is removed or moved (indices 0-989 are upstream's; the TotK generator reads 0-863 and sets the same keys on its own). | As above. Re-apply after an update: search for `left_mode`, `champion_power` and `botw.ready.left.dots`. |
| `companions/packages/BreathOfTheWild/dualscreen/manifest.json` | Map page widget 203 (`full_map_206`, the state line of the card a tapped landmark opens, bound to `botw.map.ui.inspect.status`: *Discovered*, *Travel gate activated*, *Completed* for a shrine): upstream draws it nowhere (`need_bind` `botw.uiux.never`, at 596, 822). Here it shows under the name: `need_bind` `pp_map_inspect` (the card's own gate), `rect` [816, 756], `wrap_width` 384, `max_lines` 1, colour `#C8FFFCC6` (the warp confirm's state line). One widget; no widget is added, removed or moved. | Owner's request (2026-12-10): both games' maps show the shrines found and their state; Tears of the Kingdom's Map page has the same card with the same line (`tools/totk/gen_manifest.py` `SHRINE_CARD`, `STATE_LINE`), so both read the same. Re-apply after an update: search for `full_map_206`. |
| `companions/packages/BreathOfTheWild/README.md` | A section *TotK Native's local changes* naming the two settings rows, the switches and the map card's state line. | So the package's own README says what this copy does differently. |
| `third_party/ankerl/unordered_dense.h` | Eden Duo's own patch `.patch/unordered-dense/0001-avoid-memset-when-clearing-an-empty-table.patch` applied. | To match what Eden Duo builds with. |

To update: copy the same file set from the new commits, re-apply the first change (the markers are greppable:
`DUO_PORT`), the BotW manifest's *Area unavailable* gate, its map card's state line (`full_map_206`) and the BotW `map_rotate`
changes (module and manifest), the left panel (`champion_toggle`, the manifest's `left_mode` keys and appended widgets, the README section), update
the commit ids here, in `../NOTICE.txt` and in `THIRD_PARTY_NOTICES.md`, and run the desktop host test for both titles
(`../test/README.md`). A change to the runtime's `companion_snapshot.c`, `companion.h` or `companion_state.h` goes to
the companions' `totk_reader/` too, and the vendored copy is then updated with it (the byte-identity test fails until
both agree).
