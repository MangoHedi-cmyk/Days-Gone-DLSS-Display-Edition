# Verification notes

## Automated coverage

Both configurations include the nine CTest cases. The native-widget fixture covers all 101 slider values, unavailable slider classes and rollback if row insertion fails. The settings tests check the saved options. Shader tests cover the standard and RenoDX composites, including transparent, fractional and opaque UI pixels in the R8 mask. The remaining upstream cases cover upscaler settings, ambient occlusion, ray-tracing capture and blue noise.

These checks do not establish which NVIDIA model ran. A successful driver override readback verifies the requested setting. Streamline accepting UI recomposition verifies the request. A presentation ratio measures the delivered multiplier. These are three different observations.

## Game checks

The reference configuration is the Steam 1.13 build, RTX 5090, 3840×2160 HDR, ReShade 6.9.1 with full add-on support and Days Gone RenoDX 0.2026.1214.920.

- Earlier Display builds measured DLAA at 2× and 3× and Performance at 6×. Display.2 with the newer runtimes measured 2× at Quality. These observations only apply to those sessions.
- An exit crash was observed in nvngx_dlssg.dll, including on display.2. The cause and a fix are unconfirmed.
- For display.3, test each edition separately. Start a new session and check the edition banner. Move the native slider by mouse and keyboard or controller. Leave Display, re-open it and restart to check persistence. Confirm that game TAA is available with DLSS disabled.
- In gameplay, close overlays. Compare native DLAA with Quality at 1× and 2×, then try the higher supported ratios. Check text edges, transparent HUD, moving foliage, camera cuts and HDR brightness. Review the log for UI recomposition, resource availability and presentations. Check for an orderly exit and record any crash.
- Keep logs local until personal paths and identifiers have been removed. Do not commit logs, dumps, compiled files or original third-party sources to this checkout.
