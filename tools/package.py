"""Assemble the two Display Edition archives from fresh CMake install trees."""
import argparse
import hashlib
from pathlib import Path
import zipfile

ROOT = Path(__file__).resolve().parents[1]
TAG = "v1.7.2-display.3"
ADDON = "DaysGoneDLSS.addon64"
CONFIG = "DaysGoneDLSS.ini"
SHA = {
    "nvngx_dlss.dll": "D00B5B0AB29C3CA101B70C3A5ECB3A01B7EF33766A3383A28A18623083E6123E",
    "nvngx_dlssg.dll": "8D59D49B36410DD6B62FEF2503A5871D347415BD85D943FA0848563A95DD50C7",
    "sl.common.dll": "38EEA3B4209AFC455636EA372B5933D65FCC13BECEC6C84D101DCFC4D8648F75",
    "sl.dlss_g.dll": "3ED9538DF724993BEA8A050195A6A78B9C8C8A566D5B05ADE477AAB3C390E90F",
    "sl.interposer.dll": "B1D7395AEBD7B9722841D64DCF7433680020B6A8E421F851C16D5BA0C2182EDF",
    "sl.pcl.dll": "5698C38E722318681F215C9FE68E45B9BEDD51378ACC699D8EEE26E961E57770",
    "sl.reflex.dll": "443577E869352436FF7EC8F4D9C90418D3E95368436CE219261E0F4F07A38122",
}
BASE = set(SHA) | {ADDON, CONFIG}
NOTICES = {"LICENSE", "NVIDIA-Streamline-LICENSE.txt", "NVIDIA-DLSS-LICENSE.txt", "MinHook-LICENSE.txt",
           "DirectXShaderCompiler-LICENSE.txt", "ReShade-LICENSE.txt", "AMD-FidelityFX-LICENSE.txt",
           "ImGui-LICENSE.txt", "AMD-FSR-SDK-LICENSE.txt", "3rd-party-licenses.md",
           "nvngx_dlss.license.txt", "reflex.license.txt"}

def require(ok, message):
    if not ok:
        raise RuntimeError(message)

def sha(data):
    return hashlib.sha256(data).hexdigest().upper()

def instructions(edition):
    extra = (
        "Also required separately: Days Gone RenoDX by OopyDoopy.\n"
        "https://github.com/OopyDoopy/renodx/releases/tag/snapshot\n"
        "Use exactly one renodx-daysgone.addon64. The snapshot can change.\n"
        "Tested version 0.2026.1214.920 with SHA-256\n"
        "4B2D59AE350779DBE8A2A059F19B16297926000787EC8EA51A33859DB6A7405F"
        if edition == "RenoDX" else
        "For the game's own SDR and HDR processing. If you have an active\n"
        "Days Gone RenoDX add-on, choose the RenoDX edition instead."
    )
    return f"""Days Gone DLSS | {edition} edition | {TAG}
Steam 1.13 build 19221447 | Windows x64 | NVIDIA RTX

Original Days Gone DLSS 1.7.2 by Bustanity. Copyright (c) 2026 Bustanity.
https://github.com/teemupynnonen/days-gone-dlss
This is an unofficial modification. See Licenses/LICENSE for the original
MIT license. Bustanity implemented the game's DLSS, DLAA, Frame Generation,
Reflex and motion-vector integration. Display Edition extends it with
in-game controls, separate Reflex modes, UI opacity and RenoDX support.

READ FIRST
Read Runtime-Terms.txt and the applicable licenses in Licenses before use.
Open Guide.html in your browser for all controls and troubleshooting.

REQUIRED SEPARATELY
ReShade with full add-on support (tested with 6.9.1)
https://reshade.me/#download
Select DaysGone.exe and DirectX 10/11/12. Keep an existing full install.
{extra}

Use a current NVIDIA driver. For Frame Generation, enable Windows hardware-
accelerated GPU scheduling. RTX 40 supports 2x and RTX 50 up to 6x, subject
to driver support. Check F7 for your system's limit.

INCLUDED
DaysGoneDLSS.addon64, clean settings and seven NVIDIA runtime DLLs.
DLSS 310.9.16 and Streamline 2.14.16 are included for this mod.
Motion vectors are handled internally. No separate shader pack is needed.

INSTALL
1. Exit Days Gone. Back up files with matching names outside the game.
2. Copy the contents of Win64 beside BendGame\\Binaries\\Win64\\DaysGone.exe.
   Keep your INI when updating to preserve your settings. Use one edition.
3. Launch through Steam. Open Options > Display. Scroll below Apply.
   Use F7 for diagnostics. Close menus before checking Frame Generation.
4. For FG Preset B, see Guide.html. The mod leaves driver settings alone.

An exit crash in nvngx_dlssg.dll occurred in earlier builds. The fix is
unconfirmed. See Guide.html for logs, switching editions and removal.

NVIDIA RTX | NVIDIA DLSS and NGX | NVIDIA Reflex | NVIDIA Streamline
This software contains source code provided by NVIDIA Corporation.
""".encode("utf-8")

def make_release(stage, out, edition):
    reno = edition == "RenoDX"
    require({p.name for p in stage.iterdir() if p.is_file()} == BASE,
            f"Unexpected or missing files in {stage}")
    files = {"Win64/" + n: (stage/n).read_bytes() for n in BASE}
    for n, expected in SHA.items():
        require(sha(files["Win64/" + n]) == expected, f"Unexpected NVIDIA binary {n}")
    clean = (ROOT/"additions"/CONFIG).read_bytes().replace(b"\r\n", b"\n")
    require(files["Win64/" + CONFIG].replace(b"\r\n", b"\n") == clean, "Non-default INI")
    dll = files["Win64/" + ADDON]
    require(f"Display.3 {edition} edition.".encode() in dll, "Wrong edition or version")
    require((b"psychotm_test11" in dll) == reno, "Wrong color transform")
    require(b"UI recomposition" in dll, "Missing UI support")
    for n in NOTICES | ({"RenoDX-LICENSE.txt"} if reno else set()):
        files["Licenses/" + n] = (stage/"DaysGoneDLSS"/n).read_bytes()
    require(b"Copyright (c) 2026 Bustanity" in files["Licenses/LICENSE"],
            "Missing the original Days Gone DLSS copyright")
    files["START-HERE.txt"] = instructions(edition)
    files["Runtime-Terms.txt"] = (ROOT/"docs/Runtime-Terms.txt").read_bytes()
    guide = (ROOT/"docs/Guide.html").read_text(encoding="utf-8")
    guide = guide.replace("Display Edition", edition + " edition")
    intro = ("This ZIP needs the Days Gone RenoDX add-on. Keep your existing matching installation."
             if reno else "This ZIP uses the game’s color processing. It works without RenoDX.")
    guide = guide.replace("<p><strong>Both editions", "<p><strong>" + intro + "</strong></p>\n<p><strong>Both editions")
    files["Guide.html"] = guide.encode("utf-8")
    for name in ("START-HERE.txt", "Guide.html", "Runtime-Terms.txt"):
        require(b"Bustanity" in files[name], f"Missing original author credit in {name}")
    files["SHA256SUMS.txt"] = "".join(
        f"{sha(data)}  {name}\n" for name, data in sorted(files.items())
    ).encode("ascii")
    dest = out/f"DaysGone-DLSS-{edition}-{TAG}.zip"
    with zipfile.ZipFile(dest, "x", zipfile.ZIP_DEFLATED, compresslevel=6) as z:
        for name, data in sorted(files.items()):
            info = zipfile.ZipInfo(name)
            info.create_system = 0
            info.external_attr = 0x20
            z.writestr(info, data, compress_type=zipfile.ZIP_DEFLATED, compresslevel=6)
    with zipfile.ZipFile(dest) as z:
        require(z.namelist() == sorted(files), "Archive file list mismatch")
        for name, data in files.items():
            require(data and z.read(name) == data, f"Missing or invalid {name}")
    print(f"{sha(dest.read_bytes())}  {dest.name}")

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--stages", required=True, type=Path)
    parser.add_argument("--out", required=True, type=Path)
    args = parser.parse_args()
    require(not args.out.resolve().is_relative_to(ROOT), "Use an external output folder")
    args.out.mkdir(parents=True, exist_ok=True)
    for edition, subdir in (("Standard", "stage-standard"), ("RenoDX", "stage-reno")):
        make_release(args.stages/subdir, args.out, edition)

if __name__ == "__main__":
    main()
