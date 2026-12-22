"""Assemble the two Display Edition archives from fresh CMake install trees."""
import argparse
import hashlib
from pathlib import Path
import zipfile

ROOT = Path(__file__).resolve().parents[1]
TAG = "v1.7.2-display.6"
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
        "\n   RENODX EDITION ONLY\n"
        "   We used Days Gone RenoDX 0.2026.1221.0624 and 0.2026.1214.0920.\n"
        "   Put one copy of renodx-daysgone.addon64 in the same game folder.\n"
        "   https://github.com/OopyDoopy/renodx/releases/download/snapshot/renodx-daysgone.addon64\n"
        if edition == "RenoDX" else ""
    )
    return f"""Days Gone DLSS | {edition} edition | {TAG}
Steam 1.13 build 19221447 | 64-bit Windows | GeForce RTX
Includes DLSS and Frame Generation 310.9.16 and Streamline 2.14.16.

An unofficial fork of Bustanity's Days Gone DLSS 1.7.2, developed under
the direction of MangoHedi-cmyk with implementation assistance from
OpenAI Codex. Original project at https://github.com/teemupynnonen/days-gone-dlss
Copyright (c) 2026 Bustanity. See Licenses/LICENSE and Runtime-Terms.txt.

1. FIND THE GAME FOLDER
   Close Days Gone. In your Steam Library, right-click Days Gone.
   Choose Manage > Browse local files. Open BendGame\\Binaries\\Win64.
   Leave the folder containing DaysGone.exe open.

   UPDATING FROM DISPLAY.3, .4 OR .5?
   Extract the same edition you use now. From the ZIP's Win64 folder,
   replace only DaysGoneDLSS.addon64. Keep your DaysGoneDLSS.ini
   and continue to step 4.

2. INSTALL RESHADE
   Use ReShade 6.9.1 with full add-on support. If you already have this
   version installed for Days Gone, continue to step 3.
   https://reshade.me/downloads/ReShade_Setup_6.9.1_Addon.exe
   Run the installer. Select DaysGone.exe, choose DirectX 10/11/12
   and finish the installation.

3. COPY THE FILES
   Right-click the ZIP and choose Extract All. Open the extracted Win64
   folder. Copy all nine files inside it into the folder from step 1.
   DaysGoneDLSS.addon64 and DaysGone.exe should be beside each other.
   When updating, keep your own DaysGoneDLSS.ini to retain your settings.
{extra}
4. START THE GAME
   Launch through Steam. Open Options > Display and scroll below Apply.
   Choose DLAA for native resolution or Quality for upscaling.
   Changes save automatically. F8 shows your available modes.

   For Frame Generation, turn on Hardware-accelerated GPU scheduling
   in Windows and restart your PC if you changed it. Choose 1x for off,
   2x on RTX 40 or a supported mode up to 6x on RTX 50.

   Reflex FPS Limit is optional. Use Reflex On or On + Boost.
   Leave the limit off if you already use another limiter.
   The experimental 1x and 2x frame smoothing feature works automatically.
   See Guide.html for details and how to switch it off.

Open Guide.html for a folder example and the download links.
This software contains source code provided by NVIDIA Corporation.
""".encode("utf-8")

def guide_for(edition):
    guide = (ROOT/"docs/Guide.html").read_text(encoding="utf-8")
    guide = guide.replace("Display Edition", edition + " edition")
    lines = []
    for line in guide.splitlines():
        if line.startswith('<p id="edition">'):
            continue
        if edition == "Standard" and line.startswith('<p id="reno">'):
            continue
        lines.append(line)
    return ("\n".join(lines) + "\n").encode("utf-8")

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
    require(f"Display.6 {edition} edition.".encode() in dll, "Wrong edition or version")
    require(b"smooth_handoff" in dll and b"Handoff totals" in dll, "Check the presentation timing code")
    require((b"psychotm_test11" in dll) == reno, "Wrong color transform")
    require(b"UI recomposition" in dll, "Missing UI support")
    require(b"Close  [F8]" in dll and b"Options > Display or F8" in dll and
            "F8 shows runtime status".encode("utf-16le") in dll and
            b"[F7]" not in dll, "Check the NVIDIA panel shortcut")
    require(b"reflex_limit_fps=0" in clean and b"reflex_limit_fps" in dll and
            "REFLEX FPS LIMIT".encode("utf-16le") in dll and b"Reflex FPS limit" in dll, "Check Reflex pacing")
    for n in NOTICES | ({"RenoDX-LICENSE.txt"} if reno else set()):
        files["Licenses/" + n] = (stage/"DaysGoneDLSS"/n).read_bytes()
    require(b"Copyright (c) 2026 Bustanity" in files["Licenses/LICENSE"],
            "Missing the original Days Gone DLSS copyright")
    files["START-HERE.txt"] = instructions(edition)
    files["Runtime-Terms.txt"] = (ROOT/"docs/Runtime-Terms.txt").read_bytes()
    files["Guide.html"] = guide_for(edition)
    for name in ("START-HERE.txt", "Guide.html", "Runtime-Terms.txt", "Win64/" + ADDON):
        for credit in (b"Bustanity", b"MangoHedi-cmyk", b"OpenAI Codex", b"unofficial fork"):
            require(credit in files[name], f"Missing credit {credit!r} in {name}")
    for name in ("START-HERE.txt", "Guide.html"):
        require(b"ReShade 6.9.1 with full add-on support" in files[name], f"Check ReShade version in {name}")
        require((b"renodx-daysgone.addon64" in files[name]) == reno, f"Check RenoDX step in {name}")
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
