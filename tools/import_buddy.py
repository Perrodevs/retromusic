"""Install an authorized local clip into one of the six reviewed SD slots."""
import argparse
import json
import shutil
import tempfile
from pathlib import Path
from convert_buddy import convert

catalog = json.loads((Path(__file__).parent/"buddy-gallery/catalog.json").read_text())
candidates = {item["id"]: item["name"] for item in catalog[:6]}
parser = argparse.ArgumentParser(description=__doc__, epilog=" · ".join(f"{k} = {v}" for k,v in candidates.items()))
parser.add_argument("source", type=Path, help="Archivo GIF o video autorizado")
parser.add_argument("--sd", required=True, type=Path, help="Raíz de la SD o SD emulada")
parser.add_argument("--slot", required=True, choices=candidates.keys())
parser.add_argument("--fps", type=int, default=12)
parser.add_argument("--width", type=int, default=160)
parser.add_argument("--height", type=int, default=160)
args = parser.parse_args()
sd = args.sd.resolve()
if not sd.is_dir():
    parser.error("La raíz de la SD debe existir.")
target = sd/"3ds"/"RetroMusic"/"buddies"/args.slot
target.mkdir(parents=True,exist_ok=True)
with tempfile.TemporaryDirectory() as temp:
    atlas = Path(temp)/"atlas"
    convert(args.source,atlas,args.width,args.height,args.fps,1800)
    with tempfile.NamedTemporaryFile(dir=target,delete=False) as out:
        pending=Path(out.name)
        try:
            with (atlas/"buddy.rmb").open("rb") as src:
                shutil.copyfileobj(src,out)
        except BaseException:
            pending.unlink(missing_ok=True)
            raise
    try:
        pending.replace(target/"buddy.rmb")
    finally:
        pending.unlink(missing_ok=True)
print(candidates[args.slot],target/"buddy.rmb")
