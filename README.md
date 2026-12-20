# Days Gone DLSS · Display Edition

**Original mod by [Bustanity](https://github.com/teemupynnonen/days-gone-dlss).** This is an unofficial modification of [Days Gone DLSS 1.7.2](https://github.com/teemupynnonen/days-gone-dlss/tree/827b966f6f6bb392010b997ed315f2e8be31e477). Copyright © 2026 Bustanity. [Original MIT license and credits](NOTICE.md).

Bustanity implemented the game integration for DLSS Super Resolution, DLAA, Frame Generation up to 6× and Dynamic, and Reflex. The original mod also supplies the motion vectors, depth, HUD-free color, Direct3D 12 presentation bridge and ReShade controls.

Display Edition adds seven controls to the game's Display menu, a native sharpness slider, independent Reflex modes, an F7 panel and specific fixes for the Days Gone RenoDX shaders. It also supplies a UI opacity mask to Streamline and updates the NVIDIA runtimes. This repository contains the changes against the original release. [See the version history](CHANGELOG.md).

**Windows x64 · Days Gone 1.13 on Steam (build 19221447) · v1.7.2-display.3**

Use DLAA at native resolution or DLSS Super Resolution, adjust sharpening and control Frame Generation and NVIDIA Reflex from **Options → Display**. Scroll below the original Apply row. Press **F7** for settings and runtime diagnostics.

## What you need

| Requirement | Standard | RenoDX edition |
| --- | --- | --- |
| [ReShade with full add-on support](https://reshade.me/#download), tested with 6.9.1 | Install separately | Install separately |
| [Days Gone RenoDX by OopyDoopy](https://github.com/OopyDoopy/renodx/releases/tag/snapshot) | Keep it outside active add-on paths | Install separately |
| NVIDIA RTX GPU with a current driver | Required | Required |
| NVIDIA DLSS 310.9.16 and Streamline 2.14.16 runtime files | Included in the release ZIP | Included in the release ZIP |

**Frame Generation** also requires Windows hardware-accelerated GPU scheduling, a compatible driver and Direct3D 12 support on the same GPU. RTX 40 supports 2×. RTX 50 supports Multi Frame Generation, up to 6× where available. Check F7 for the limit reported by Streamline. RTX 20 and 30 users can use the reconstruction options at 1×. Game updates and other storefront builds may change the native menu layout.

**RenoDX users** need exactly one [renodx-daysgone.addon64](https://github.com/OopyDoopy/renodx/releases/download/snapshot/renodx-daysgone.addon64). The snapshot changes over time. The tested version is 0.2026.1214.920 with SHA-256 `4B2D59AE350779DBE8A2A059F19B16297926000787EC8EA51A33859DB6A7405F`. Other revisions may change the shaders. The compatibility build includes a compiled color transform from the credited RenoDX project. It does not supply the RenoDX add-on or presets.

**Motion vectors come from Bustanity’s integration.** The add-on reads the game's depth and encoded object velocity, decodes moving pixels, and computes camera motion from depth and the previous and current camera transforms for the other pixels. Neither edition requires iMMERSE Launchpad, Uplift or a separate effect pack.

## Installation

1. Close the game. In Steam, browse local files. Back up any matching files in `BendGame\Binaries\Win64` outside the game directory. Check for DLLs shared with other mods.
2. Keep a working full add-on ReShade setup. For a new install choose **full add-on support**, select `DaysGone.exe` and **DirectX 10/11/12**. For the RenoDX build also put the Days Gone RenoDX add-on beside the executable or in the configured add-on directory. Preserve existing ReShade settings.
3. Read the runtime terms and licenses in the release ZIP. Extract **one** edition. Copy the nine files inside its `Win64` folder next to `DaysGone.exe`. To preserve existing settings, retain your own `DaysGoneDLSS.ini`. Both versions use the same filename for the mod.
4. Launch through Steam. Open **Options → Display** and scroll down. Changes save automatically. Close menus and overlays before measuring generation.

## Settings and checks

- **NVIDIA DLSS** offers Off (original TAA), DLAA, Quality, Balanced, Performance, Ultra Performance and Custom. Custom Scale adjusts the input dimensions from 33–100%.
- **Frame Generation** offers 1× (off), 2× through 6× and Dynamic on supported systems. It needs DLAA or DLSS and enables Reflex. Reflex also works independently at 1× with Off, On and On + Boost.
- **DLSS Preset** controls reconstruction only. Choose Default or J through M. **Frame Generation Preset B** is a separate driver selection. In NVIDIA App, check Graphics → Days Gone → DLSS Override – Model Presets → Frame Generation, select B if offered, apply and restart. This mod supplies UI opacity and requests UI recomposition. It leaves driver settings to the user. An accepted request or a measured multiplier alone cannot identify the active model.
- **DLSS Sharpness** is a draggable 0–100% slider in one-percent increments. Zero disables RCAS. Texture Bias offsets automatic mip selection by −2.00 to +1.00.
- In gameplay, check the last session in `DaysGoneDLSS.log`, `ReShade.log` and `sl.log` beside the executable. Look for increasing DLSS passes, valid depth and motion, HUD-free color and measured presentations. Opening menus or overlays can pause generation. Restart once if both generation and Reflex were off at launch.
- An exit crash in `nvngx_dlssg.dll` occurred with earlier builds including display.2. A fix is unconfirmed. Keep the three logs if it recurs.

To disable, close the game and move `DaysGoneDLSS.addon64` outside the game. For a complete rollback restore backed-up files, removing only files added by this installation that are unused by other mods. Revert any manual driver override separately.

## Source and credits

This checkout contains our changes, tests, build and packaging scripts and documentation. [Build instructions](BUILD.md) explain how to fetch the original projects outside the checkout. See the [offline guide](docs/Guide.html), [testing notes](docs/TESTING.md) and [runtime terms](docs/Runtime-Terms.txt). GitHub's automatic source archives are for developers. Use the edition ZIPs to play.

Based on [Days Gone DLSS by Bustanity](https://github.com/teemupynnonen/days-gone-dlss/tree/827b966f6f6bb392010b997ed315f2e8be31e477). Credits also go to [OopyDoopy](https://github.com/OopyDoopy/renodx), Carlos Lopez Jr. and [RenoDX](https://github.com/clshortfuse/renodx), ReShade, MinHook and AMD FidelityFX. The game runs on Direct3D 11. NVIDIA RTX, NVIDIA DLSS/NGX, NVIDIA Reflex and Streamline provide reconstruction, frame generation and latency support using a Direct3D 12 presentation bridge for Streamline.

This software contains source code provided by NVIDIA Corporation. The original component licenses accompany the compiled mod. This is an unofficial community project.
