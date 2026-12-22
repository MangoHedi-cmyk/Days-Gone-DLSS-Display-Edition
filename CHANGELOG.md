# Release history

Display Edition extends [Bustanity’s Days Gone DLSS 1.7.2](https://github.com/teemupynnonen/days-gone-dlss/tree/827b966f6f6bb392010b997ed315f2e8be31e477). That release already supported DLSS Super Resolution, DLAA, DLSS Frame Generation up to 6× and Dynamic, Reflex, game-derived motion vectors and ReShade settings. The entries below cover the changes made for this edition.

## 1.7.2-display.6

- Added experimental smoothing for the uneven frame pacing players can encounter in Days Gone above 100 FPS, even with Frame Generation off. With Reflex at 1× or 2×, the presentation queue can briefly hold early frames during steady gameplay.
- Added timing counters to the existing render checks and a live diagnostic switch. The current FPS limit, graphics settings, F8 shortcut and 3× through 6× modes stay unchanged.

## 1.7.2-display.5

- Press F8 to open or close the NVIDIA panel. This leaves F7 available for MSI Afterburner.
- Kept the Reflex FPS limit and the frame pacing changes from Display.4.

## 1.7.2-display.4

- Added an optional Reflex FPS limit to Display and F7. It defaults to Off. The three Reflex choices are Off, On and On + Boost. Frame Generation requires at least On.
- Skipped the redundant presentation wait when copying and presenting share a queue. Separate queues keep their synchronization.
- Stopped writing the extra scene and HUD textures at 1× in both DLAA and Super Resolution. Generated frames keep the full-resolution UI mask.
- Tested menu changes, saved rates and rollback when the last option cannot be added.

## 1.7.2-display.3 revision 2

- Identified Display Edition as an unofficial fork of Bustanity’s mod. Credited MangoHedi-cmyk for project direction and OpenAI Codex for implementation assistance in the documentation and in-game Credits panel.
- Simplified installation for both editions. The published requirements use ReShade 6.9.1 with full add-on support and the Days Gone versions listed in the [test notes](docs/TESTING.md).

## 1.7.2-display.3 packaging revision 1

- Added the original author and upstream project link to the start of the README, installation instructions and guide. Included the original copyright notices in the repository. The mod binaries and settings are unchanged.

## 1.7.2-display.3

- Added full-resolution UI opacity for DLAA and Super Resolution. Streamline receives depth, motion, color without the HUD, and a single-channel UI mask. Frame Generation requests UI recomposition for the enhanced interface path.
- Added checks for transparent, partially transparent and opaque UI output.
- Added the original NVIDIA runtime terms and credits to both runtime packages. Both require a separate installation of full add-on ReShade. The RenoDX edition also requires the matching Days Gone RenoDX add-on.
- Separated our integration code and documentation from externally fetched build inputs. No driver settings are written by the mod.

## 1.7.2-display.2

- Updated both DLSS libraries to 310.9.16 and the five Streamline libraries to 2.14.16.
- Changed sharpness to a native draggable 0–100% slider and added tests for all 101 values.
- Split Standard and RenoDX support into separate compiled targets.

## 1.7.2-display.1

- Added seven controls to the Steam 1.13 Display page and independent Reflex modes.
- Added recognition of RenoDX replacement shaders and an HDR integration for the tested profile.
- Added menu suspension and measurements of presentations per rendered frame.
