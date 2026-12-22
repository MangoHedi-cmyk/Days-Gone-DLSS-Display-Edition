# Days Gone DLSS · Display Edition

An unofficial fork of [**Bustanity’s Days Gone DLSS 1.7.2**](https://github.com/teemupynnonen/days-gone-dlss/tree/827b966f6f6bb392010b997ed315f2e8be31e477), developed under the direction of [**MangoHedi-cmyk**](https://github.com/MangoHedi-cmyk) with implementation assistance from [**OpenAI Codex**](https://github.com/codex).

Bustanity built the DLSS, DLAA, Frame Generation, Reflex and motion-vector integration. This fork brings the controls into **Options → Display**, adds a sharpness slider and separate Reflex settings, and offers a RenoDX-compatible edition.

## Updating from Display.3, .4 or .5

Close the game. Download the same edition you use now and extract it. In `BendGame\Binaries\Win64`, replace **only `DaysGoneDLSS.addon64`** with the file from the new ZIP’s `Win64` folder. Keep your existing `DaysGoneDLSS.ini`. Press **F8** in game to open the panel. F7 is free for other tools.

## 1. Choose one Display.6 ZIP

| If you play Days Gone… | Installation archive |
| --- | --- |
| With the game’s original colors | [Download Standard](https://github.com/MangoHedi-cmyk/Days-Gone-DLSS-Display-Edition/releases/download/v1.7.2-display.6/DaysGone-DLSS-Standard-v1.7.2-display.6.zip) |
| With RenoDX for Days Gone | [Download RenoDX edition](https://github.com/MangoHedi-cmyk/Days-Gone-DLSS-Display-Edition/releases/download/v1.7.2-display.6/DaysGone-DLSS-RenoDX-v1.7.2-display.6.zip) |

Use **Days Gone 1.13 on Steam** (build `19221447`), 64-bit Windows and a GeForce RTX GPU. Both ZIPs include DLSS and Frame Generation **310.9.16** and Streamline **2.14.16**.

## 2. Open the game folder

Close the game. In your Steam Library, right-click **Days Gone → Manage → Browse local files**. Open **BendGame → Binaries → Win64**. Leave this folder open. You should see `DaysGone.exe` inside.

## 3. Install ReShade 6.9.1 with full add-on support

Download [**ReShade 6.9.1 with full add-on support**](https://reshade.me/downloads/ReShade_Setup_6.9.1_Addon.exe) from [ReShade](https://reshade.me/#download). Run the installer, select `DaysGone.exe`, choose **DirectX 10/11/12** and finish the installation. Skip this step if you already have this edition installed for Days Gone.

## 4. Copy the mod files

1. Right-click the ZIP you downloaded and select **Extract All**.
2. Open the extracted `Win64` folder. Copy **all nine files inside it** into the game folder from step 2. `DaysGoneDLSS.addon64` and `DaysGone.exe` should be side by side.
3. **RenoDX edition only** — Put [**renodx-daysgone.addon64**](https://github.com/OopyDoopy/renodx/releases/download/snapshot/renodx-daysgone.addon64) in the same folder. We used **0.2026.1221.0624** and **0.2026.1214.0920**. Keep just one copy.

When updating, keep your existing `DaysGoneDLSS.ini` to retain your settings.

## 5. Start the game

Launch through Steam. Open **Options → Display** and scroll below **Apply**. Choose **DLAA** for native resolution or **Quality** for upscaling. Changes save automatically. Press **F8** to check which options are available.

For Frame Generation, enable **Hardware-accelerated GPU scheduling** in Windows and restart your PC if you changed it. Choose **1×** to turn generation off. Use **2×** on RTX 40 or a supported mode up to **6×** on RTX 50. Close the menu to see the effect.

The optional **Reflex FPS Limit** is in **Options → Display** and **F8**. It requires Reflex **On** or **On + Boost**. Leave the limit **Off** if another limiter is active. The mod applies the interval through Reflex once per simulation frame. With Frame Generation enabled, displayed FPS can differ from the selected value.

Days Gone can show uneven frame pacing at high frame rates, including with Frame Generation off. Display.6 adds experimental smoothing for this existing issue. With Reflex active at 1× or 2×, it can briefly hold early frames during steady gameplay above 100 FPS. See the [test notes](docs/TESTING.md) to compare it on and off.

---

[Versions and test results](docs/TESTING.md) · [Credits and licenses](NOTICE.md) · [Runtime terms](docs/Runtime-Terms.txt) · [Build from source](BUILD.md)
