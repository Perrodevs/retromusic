"""Instala una portada local junto a un MP3 de la SD sin modificar sus etiquetas."""
import argparse
from pathlib import Path
import subprocess
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("track", type=Path, help="MP3 de destino en la SD real o emulada")
parser.add_argument("cover", type=Path, help="Carátula original local (JPEG o PNG)")
args = parser.parse_args()
track, cover = args.track.resolve(), args.cover.resolve()
if not track.is_file() or track.suffix.lower() != ".mp3":
    parser.error("Selecciona un MP3 existente.")
if not cover.is_file() or cover.suffix.lower() not in (".png", ".jpg", ".jpeg"):
    parser.error("Selecciona un JPEG o PNG local.")
dest = track.with_suffix(".jpg")
if dest.exists():
    parser.error(f"Ya existe {dest}. Renómbralo antes de instalar otra portada.")
with tempfile.TemporaryDirectory(dir=track.parent) as folder:
    output = Path(folder) / "cover.jpg"
    subprocess.run(["ffmpeg", "-nostdin", "-v", "error", "-i", str(cover), "-map", "0:v:0",
                    "-vf", "scale=512:512:force_original_aspect_ratio=decrease:reset_sar=1",
                    "-frames:v", "1", "-q:v", "2", "-map_metadata", "-1", str(output)], check=True)
    # 'xb' also protects an existing sidecar if another import has just finished.
    data = output.read_bytes()
    with dest.open("xb") as out:
        try:
            out.write(data)
        except OSError:
            dest.unlink(missing_ok=True)
            raise
print(dest)
