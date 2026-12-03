"""Build the private SD distribution and verify the files that will reach the card."""

from hashlib import sha256
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

root = Path(__file__).resolve().parents[1]
archive = root / "builds/1.0.0-beta.1/RetroMusic-1.0.0-beta.1.zip"
archive.parent.mkdir(parents=True, exist_ok=True)

files = {}
for name in ("RetroMusic.3dsx", "RetroMusic.smdh"):
    files[f"SD/3ds/RetroMusic/{name}"] = (root / name).read_bytes()
for name in ("LICENSE", "THIRD_PARTY_NOTICES"):
    files[name] = (root / name).read_bytes()
for name in ("INSTALL.md", "HARDWARE.md", "RELEASE_NOTES.md"):
    files[name] = (root / "docs/beta" / name).read_bytes()
for name in (
    "COPYING.LIBGLOSS", "COPYING.NEWLIB", "COPYING.RUNTIME", "COPYING3", "citro2d.txt",
    "citro3d.txt", "dr_mp3.txt", "libctru.txt", "minimp3.txt", "stb_image.txt",
):
    files[f"licenses/{name}"] = (root / "licenses" / name).read_bytes()
files["licenses/Manrope-OFL.txt"] = (root / "assets/native/Manrope-OFL.txt").read_bytes()
files["SHA256SUMS.txt"] = "".join(
    f"{sha256(data).hexdigest()}  {path}\n" for path, data in sorted(files.items())
).encode()

temporary = archive.with_suffix(".zip.tmp")
private_identifiers = (b"/Users/", b"/home/", b"-----BEGIN PRIVATE KEY-----", b"github_pat_", b"ghp_")
with ZipFile(temporary, "w") as output:
    for path, data in sorted(files.items()):
        if any(marker in data for marker in private_identifiers):
            raise ValueError(f"Unexpected private identifier in {path}")
        info = ZipInfo(path, (2026, 12, 3, 0, 0, 0))
        info.external_attr = 0o100644 << 16
        output.writestr(info, data, compress_type=ZIP_DEFLATED, compresslevel=9)

with ZipFile(temporary) as result:
    if result.testzip() is not None or set(result.namelist()) != files.keys():
        raise ValueError("The ZIP contents differ from the distribution manifest")
    for path, data in files.items():
        if result.read(path) != data:
            raise ValueError(f"Archive verification failed for {path}")

temporary.replace(archive)
checksum = sha256(archive.read_bytes()).hexdigest()
(archive.parent / "SHA256SUMS.txt").write_text(f"{checksum}  {archive.name}\n")
print(archive)
