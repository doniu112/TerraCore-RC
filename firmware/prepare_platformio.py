#!/usr/bin/env python3
"""Create a PlatformIO project from the official Bluepad32 + Arduino ESP-IDF template."""
import argparse, pathlib, re, shutil, subprocess, sys
root = pathlib.Path(__file__).resolve().parent
ap = argparse.ArgumentParser(description=__doc__)
ap.add_argument("--dest", default=str(root.parent / "rx20-platformio"))
ap.add_argument("--ref", help="Optional verified tag/branch from the official template")
args = ap.parse_args()
dest = pathlib.Path(args.dest).resolve()
if dest.exists():
    sys.exit(f"Destination already exists: {dest}. Choose another --dest (no overwrite).")
command = ["git", "clone", "--recursive"]
if args.ref:
    command += ["--branch", args.ref]
command += ["https://github.com/ricardoquesada/esp-idf-arduino-bluepad32-template.git", str(dest)]
subprocess.run(command, check=True)
cmake = dest / "main/CMakeLists.txt"
if not (dest / "main/sketch.cpp").is_file() or not (dest / "platformio.ini").is_file() or not cmake.is_file():
    sys.exit("Unexpected upstream layout. No RC20 files copied; follow README manual setup.")
original = cmake.read_text(encoding="utf-8")
patched, n = re.subn(r'\bREQUIRES\s+"\$\{requires\}"', lambda m: m.group(0) + ' "json"', original, count=1)
if n != 1:
    sys.exit("Upstream CMake syntax changed. Add json to idf_component_register REQUIRES manually; see README.")
(dest / "main/CMakeLists.txt").write_text(patched, encoding="utf-8")
for f in (root / "main").iterdir():
    if f.is_file(): shutil.copy2(f, dest / "main" / f.name)
shutil.copy2(root / "README.pl.md", dest / "RX20.pl.md")
commit = subprocess.check_output(["git", "-C", str(dest), "rev-parse", "HEAD"], text=True).strip()
(dest / "upstream-commit.txt").write_text(commit + "\n", encoding="utf-8")
print("Project prepared:", dest)
print("Official template commit:", commit)
print("Open the folder in VS Code; build environment esp32dev. Do not upload until build succeeds.")
