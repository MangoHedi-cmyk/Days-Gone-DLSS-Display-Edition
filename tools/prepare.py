"""Reconstruct the pinned source outside the Git checkout with Python 3.10+."""
import argparse
import hashlib
import io
import json
from pathlib import Path
import urllib.request
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
UPSTREAM = "827b966f6f6bb392010b997ed315f2e8be31e477"
RENO = "bfdb52d3c75a943690ab8eb9e6716bc2ed509492"
INPUTS = {
    "daysgone.zip": (
        "https://codeload.github.com/teemupynnonen/days-gone-dlss/zip/" + UPSTREAM,
        "b050d179e6b05d0780de426d3a5d299954a98208e36cb8e3015aa2d9ac40fd52"),
    "psycho_test11.hlsl": (
        f"https://raw.githubusercontent.com/clshortfuse/renodx/{RENO}/src/games/daysgone/psycho_test11.hlsl",
        "60a039ddfca8c0eeaa476c7f8cfb106ef791a08918aa4986b58317eccfd23e14"),
    "RenoDX-LICENSE.txt": (
        f"https://raw.githubusercontent.com/clshortfuse/renodx/{RENO}/LICENSE",
        "e9e2da3991a48d9c09b710c9ddbf5673275b6d569c976bcffab3111d0c509d51"),
}

def digest(data):
    return hashlib.sha256(data).hexdigest()

def verified_input(name, cache):
    url, expected = INPUTS[name]
    if cache:
        data = (cache / name).read_bytes()
    else:
        with urllib.request.urlopen(url, timeout=90) as response:
            data = response.read()
    if digest(data) != expected:
        raise ValueError(f"{name} checksum mismatch. Check the pinned version and bytes.")
    return data

def apply_changes(raw, changes):
    if digest(raw) != changes["base_sha256"]:
        raise ValueError("The upstream input has changed")
    old = raw.decode("utf-8").splitlines(keepends=True)
    lines = []
    pos = 0
    for operation in changes["edits"]:
        start, end = operation["from"], operation["to"]
        if not (pos <= start <= end <= len(old)):
            raise ValueError("Invalid change range")
        lines.extend(old[pos:start])
        for item in operation["insert"]:
            if isinstance(item, str):
                lines.append(item)
            else:
                index, indent, suffix = item
                lines.append(indent + old[index].strip() + suffix)
        pos = end
    lines.extend(old[pos:])
    result = "".join(lines).encode("utf-8")
    if digest(result) != changes["result_sha256"]:
        raise ValueError("Reconstructed file has changed")
    return result

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", type=Path, required=True, help="New directory outside this repository")
    parser.add_argument("--cache", type=Path, help="Optional directory of the three exact build inputs")
    args = parser.parse_args()
    base = args.out.resolve()
    if base.is_relative_to(ROOT) or base.exists():
        raise ValueError("Use a new external directory for third-party build files")
    tree = {}
    prefix = f"days-gone-dlss-{UPSTREAM}/"
    with ZipFile(io.BytesIO(verified_input("daysgone.zip", args.cache))) as z:
        for entry in z.infolist():
            if entry.is_dir() or not entry.filename.startswith(prefix):
                continue
            name = entry.filename[len(prefix):]
            if name in ("CMakeLists.txt", "LICENSE") or name.startswith(("src/", "tests/", "licenses/")):
                tree[name] = z.read(entry).replace(b"\r\n", b"\n")
    for patch in sorted((ROOT/"changes").rglob("*.json")):
        name = patch.relative_to(ROOT/"changes").with_suffix("").as_posix()
        tree[name] = apply_changes(tree[name], json.loads(patch.read_text(encoding="utf-8")))
    for path in (ROOT/"additions").rglob("*"):
        if path.is_file():
            name = path.relative_to(ROOT/"additions").as_posix()
            if name in tree:
                raise ValueError(f"Unexpected replacement of {name}")
            tree[name] = path.read_bytes().replace(b"\r\n", b"\n")
    # Both builds test the two composites. Standard excludes this shader from the add-on.
    tree["src/psycho_test11.hlsl"] = verified_input("psycho_test11.hlsl", args.cache)
    tree["licenses/RenoDX-LICENSE.txt"] = verified_input("RenoDX-LICENSE.txt", args.cache)
    for name in ("README.md", "CHANGELOG.md"):
        tree[name] = (ROOT/name).read_bytes()
    for name, data in tree.items():
        dest = (base/name).resolve()
        if not dest.is_relative_to(base):
            raise ValueError(f"Bad target {name}")
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_bytes(data)
    print(f"Verified and prepared {len(tree)} files under {base}")

if __name__ == "__main__":
    main()
