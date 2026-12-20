# Release history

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
