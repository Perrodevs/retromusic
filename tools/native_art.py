"""Bake the original fallback sleeve and proportional glyph atlas. Takes a DejaVu Sans TTF."""
import math
import random
import sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

dest = Path(__file__).resolve().parents[1] / "assets/native"
font = ImageFont.truetype(sys.argv[1], 20)
atlas = Image.new("RGBA",(512,512))
draw = ImageDraw.Draw(atlas)
widths = bytearray()
for code in range(32,256):
    i=code-32
    x,y=i%16*32,i//16*32
    draw.text((x+1,y),chr(code),font=font,fill="white")
    widths.append(round(font.getlength(chr(code))))
atlas.save(dest/"type.png")
(dest/"type.metrics").write_bytes(widths)
rng=random.Random(532)
art=Image.new("RGB",(256,256))
d=ImageDraw.Draw(art)
for y in range(256):
    t=y/255
    d.line((0,y,256,y), fill=(int(24+135*t),int(22+97*t),int(52+96*t)))
for _ in range(200):
    x,y=rng.randrange(256),rng.randrange(157)
    d.point((x,y),fill=(187,176,202))
d.ellipse((112,41,194,123),fill=(243,218,197))
for layer,c in enumerate(["#9d86a8","#837194","#655977","#50455e","#302c44"]):
    ridge=[(x,139+layer*18+16*math.sin(x/41+layer)+7*math.cos(x/19+layer*.6)) for x in range(257)]
    d.polygon([(0,256),*ridge,(256,256)],fill=c)
d.text((12,216),"Midnight Studies",font=font,fill="#fff1ec")
art.save(dest/"sleeve.png")
