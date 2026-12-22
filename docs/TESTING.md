# Versions and test results

## What to install

| Component | Version used for Display Edition |
| --- | --- |
| Days Gone for Windows x64 | Steam 1.13, build 19221447 |
| ReShade | **6.9.1 with full add-on support**, file version 6.9.1.2251 |
| Days Gone RenoDX, RenoDX edition only | 0.2026.1221.0624 and 0.2026.1214.0920 |
| DLSS Super Resolution and Frame Generation | 310.9.16.0, included in both ZIPs |
| Streamline | 2.14.16.0, included in both ZIPs |

The [Days Gone RenoDX download](https://github.com/OopyDoopy/renodx/releases/tag/snapshot) changes when the author updates the snapshot. The 64-bit file is `renodx-daysgone.addon64`. The installation used for the Display.5 gameplay session had version 0.2026.1221.0624 with SHA-256 `DC72855A72899119096D69CAC40CB121B7142C81179390674525E5EC66C9AE84`. Earlier sessions used 0.2026.1214.0920 with SHA-256 `4B2D59AE350779DBE8A2A059F19B16297926000787EC8EA51A33859DB6A7405F`.

The reference PC used a GeForce RTX 5090, driver **621.47**, Windows build **10.0.26300** and a **3840 × 2160 HDR** display. Those describe the test machine. This fork targets the Steam 1.13 menu layout. Other game builds and ReShade versions have not been verified for this fork.

## Automated coverage

Both Display.6 editions passed all 11 CTest cases. The new cadence test covers high frame rates, steady deadlines, mode changes, slow or uneven delivery, menu resets and late worker wakeups. A separate headless D3D12 test exercised two command queues at 1× and 2×, verified copy ordering and checked shutdown with work outstanding.

### Comparing frame smoothing

Use the same scene, settings and camera path. Keep Reflex On or On + Boost, use 1× or 2× and close the menus. On the Streamline route with a separate presentation queue and unsynchronized presents, the mod estimates displayed FPS from game submissions and the selected multiplier. After 25 steady intervals above 100 FPS it can delay an early frame by up to a requested 2.2 ms. Timer delivery can vary. The feature leaves the FPS target unchanged and cannot eliminate a game or GPU stall.

For comparison, add `smooth_handoff=0` on its own line in `DaysGoneDLSS-diagnostics.ini` beside the add-on. Change it to `smooth_handoff=1` to restore the default. The game checks the file every 30 frames. In `DaysGoneDLSS.log`, compare consecutive `Handoff totals` lines to see activity. They count observed copy completions and timer releases. Use displayed frame intervals from a separate trace for the effect on screen. At 2× the two Present calls can be close together even when displayed frames are evenly spaced.

### Prior builds

Both Display.5 editions passed all ten CTest cases. A separate local shortcut check exercised the panel's input logic. F8 opened and closed the panel, F7 left it alone, Escape closed it and the full ReShade overlay took priority. Live F8 interaction still needs an in-game check.

Both Display.4 editions passed all ten CTest cases. Coverage includes all supported Reflex FPS limits, switching generation modes and rollback if the final pacing option cannot be inserted. The native-widget fixture covers all 101 slider values, unavailable slider classes and rollback if row insertion fails. The settings tests check the saved options. Shader tests cover the standard and RenoDX composites, including transparent, fractional and opaque UI pixels in the R8 mask. The remaining upstream cases cover upscaler settings, ambient occlusion, ray-tracing capture and blue noise.

These checks do not establish which NVIDIA model ran. A successful driver override readback verifies the requested setting. Streamline accepting UI recomposition verifies the request. A presentation ratio measures the delivered multiplier. These are three different observations.

## Game checks

The Display.6 RenoDX edition ran in game with HDR, DLSS Quality (2560 × 1440 to 3840 × 2160), Frame Generation at 2× and Reflex On + Boost. The game log recorded 2.00× presentation and confirmed that the smoothing code held early frames. The tester reported an improvement with some dips still visible. The log measures activity inside the mod. It cannot quantify the change in displayed frame times.

Earlier captures showed recurring dips in Days Gone at both 1× and 2×. This update targets that existing high-FPS pacing issue. It leaves the game’s animation timing unchanged.

Display.4 ran in Days Gone at 1× and 2×. The changes address frame presentation overhead. The mod leaves game animation timing unchanged. To compare pacing above 100 FPS, repeat the same route at 1× and 2× and compare the intervals between displayed frames at identical settings.

- The RenoDX edition of Display.1 with DLSS 310.9.1 and Streamline 2.14.1 measured DLAA at 2× and 3× and Performance at 6×. Display.2 with DLSS 310.9.16 and Streamline 2.14.16 measured 2× at Quality. These observations only apply to those sessions.
- Both Display.3 revision 2 builds passed all nine automated tests. In-game verification of this revision is pending. Preset B was selected in the test PC’s driver profile. The logs do not establish which Frame Generation model ran.
- An exit crash was observed in nvngx_dlssg.dll, including on display.2. The cause and a fix are unconfirmed.
