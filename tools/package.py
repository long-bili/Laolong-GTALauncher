#!/usr/bin/env python3
"""Assemble the release folder and the two distribution zips.

    python tools/package.py [version]

Produces:
  release/LaolongGTALauncher.exe
  release/README.md LICENSE NOTICE.md CONTRIBUTING.md CHANGELOG.md SHA256SUMS.txt
  release/assets/screenshots/*.png
  release/licenses/*.txt
  release/LaolongGTALauncher-v<version>-win64.zip   (the folder above)
  release/LaolongGTALauncher-v<version>-src.zip     (sources + bundled SDK)
"""
import hashlib
import shutil
import sys
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
VERSION = sys.argv[1] if len(sys.argv) > 1 else "1.0.0"
RELEASE = ROOT / "release"
EXE = ROOT / "native" / "LaolongGTALauncher.exe"

DOCS = ["README.md", "LICENSE", "NOTICE.md", "CONTRIBUTING.md", "CHANGELOG.md"]

if not EXE.is_file():
    sys.exit(f"missing {EXE} — run native/build.sh first")

def clear_dir(folder: Path) -> None:
    """Delete the folder's contents without shutil.rmtree (the workspace shim
    routes rmtree through the recycle bin, which can fail on locked files)."""
    if not folder.exists():
        return
    for p in sorted(folder.rglob("*"), key=lambda q: len(q.parts), reverse=True):
        try:
            if p.is_file() or p.is_symlink():
                p.unlink()
            elif p.is_dir():
                p.rmdir()
        except OSError as e:
            print(f"warn: could not remove {p}: {e}")


clear_dir(RELEASE)
RELEASE.mkdir(parents=True, exist_ok=True)

shutil.copy2(EXE, RELEASE / EXE.name)
for name in DOCS:
    shutil.copy2(ROOT / name, RELEASE / name)
for folder in ("assets", "licenses"):
    shutil.copytree(ROOT / folder, RELEASE / folder)

digest = hashlib.sha256((RELEASE / EXE.name).read_bytes()).hexdigest()
(RELEASE / "SHA256SUMS.txt").write_text(
    f"{digest}  {EXE.name}\n", encoding="utf-8"
)

BINARY_FILES = [
    p for p in sorted(RELEASE.rglob("*"))
    if p.is_file() and p.suffix != ".zip"
]
src_zip = RELEASE / f"LaolongGTALauncher-v{VERSION}-src.zip"
bin_zip = RELEASE / f"LaolongGTALauncher-v{VERSION}-win64.zip"

# binary package: same tree, at the zip root
with zipfile.ZipFile(bin_zip, "w", zipfile.ZIP_DEFLATED) as z:
    for p in BINARY_FILES:
        z.write(p, p.relative_to(RELEASE).as_posix())

# source package: everything needed to rebuild, minus generated output
SKIP_DIRS = {"build", "__pycache__", "shots", "dist", "release", "larp-src", ".git", ".workbuddy", "test-fixture"}
SKIP_SUFFIX = {".obj", ".res", ".pdb", ".ilk", ".exe", ".zip", ".log"}


def keep(path: Path) -> bool:
    rel = path.relative_to(ROOT)
    if any(part in SKIP_DIRS for part in rel.parts):
        return False
    if path.suffix.lower() in SKIP_SUFFIX:
        return False
    return path.is_file()


with zipfile.ZipFile(src_zip, "w", zipfile.ZIP_DEFLATED) as z:
    for p in sorted(ROOT.rglob("*")):
        if keep(p):
            z.write(p, (Path(f"LaolongGTALauncher-{VERSION}") / p.relative_to(ROOT)).as_posix())

print(f"binary : {bin_zip.name}  {bin_zip.stat().st_size / 1024 / 1024:.2f} MB")
print(f"source : {src_zip.name}  {src_zip.stat().st_size / 1024 / 1024:.2f} MB")
print(f"exe    : {EXE.name}  {EXE.stat().st_size / 1024 / 1024:.2f} MB")
print(f"sha256 : {digest}")
