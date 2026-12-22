# Versions and test results

## What to install

| Component | Version used for Display Edition |
| --- | --- |
| Days Gone for Windows x64 | Steam 1.13, build 19221447 |
| ReShade | **6.9.1 with full add-on support**, file version 6.9.1.2251 |
| Days Gone RenoDX, RenoDX edition only | 0.2026.1214.0920, also displayed as 0.2026.1214.920 |
| DLSS Super Resolution and Frame Generation | 310.9.16.0, included in both ZIPs |
| Streamline | 2.14.16.0, included in both ZIPs |

The [Days Gone RenoDX download](https://github.com/OopyDoopy/renodx/releases/tag/snapshot) changes when the author updates the snapshot. The tested 64-bit file is `renodx-daysgone.addon64` with SHA-256 `4B2D59AE350779DBE8A2A059F19B16297926000787EC8EA51A33859DB6A7405F`.

The reference PC used a GeForce RTX 5090, driver **621.47**, Windows build **10.0.26300** and a **3840 × 2160 HDR** display. Those describe the test machine. This fork targets the Steam 1.13 menu layout. Other game builds and ReShade versions have not been verified for this fork.

## Automated coverage

Both Display.5 editions passed all ten CTest cases. A separate local shortcut check exercised the panel's input logic. F8 opened and closed the panel, F7 left it alone, Escape closed it and the full ReShade overlay took priority. Live F8 interaction still needs an in-game check.

Both Display.4 editions passed all ten CTest cases. Coverage includes all supported Reflex FPS limits, switching generation modes and rollback if the final pacing option cannot be inserted. The native-widget fixture covers all 101 slider values, unavailable slider classes and rollback if row insertion fails. The settings tests check the saved options. Shader tests cover the standard and RenoDX composites, including transparent, fractional and opaque UI pixels in the R8 mask. The remaining upstream cases cover upscaler settings, ambient occlusion, ray-tracing capture and blue noise.

These checks do not establish which NVIDIA model ran. A successful driver override readback verifies the requested setting. Streamline accepting UI recomposition verifies the request. A presentation ratio measures the delivered multiplier. These are three different observations.

## Game checks

Display.4 ran in Days Gone at 1× and 2×. The changes address frame presentation overhead. The mod leaves game animation timing unchanged. To compare pacing above 100 FPS, repeat the same route at 1× and 2× and compare the intervals between displayed frames at identical settings.

- The RenoDX edition of Display.1 with DLSS 310.9.1 and Streamline 2.14.1 measured DLAA at 2× and 3× and Performance at 6×. Display.2 with DLSS 310.9.16 and Streamline 2.14.16 measured 2× at Quality. These observations only apply to those sessions.
- Both Display.3 revision 2 builds passed all nine automated tests. In-game verification of this revision is pending. Preset B was selected in the test PC’s driver profile. The logs do not establish which Frame Generation model ran.
- An exit crash was observed in nvngx_dlssg.dll, including on display.2. The cause and a fix are unconfirmed.
