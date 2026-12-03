"""Bake native-size Manrope glyphs and the transparent vinyl overlay. Pass Manrope[wght].ttf."""
from pathlib import Path
import math
import sys
from PIL import Image, ImageDraw, ImageFont

dest = Path(__file__).resolve().parents[1] / "assets/native"
for name, size, weight, cell in [("body",12,520,16), ("heading",24,760,32)]:
    font = ImageFont.truetype(sys.argv[1],size)
    font.set_variation_by_axes([weight])
    atlas = Image.new("RGBA",(16*cell,16*cell))
    draw = ImageDraw.Draw(atlas)
    widths = bytearray()
    for code in range(32,256):
        index = code-32
        draw.text((cell*(index%16)+1,cell*(index//16)),chr(code),font=font,fill="white")
        widths.append(round(font.getlength(chr(code))))
    atlas.save(dest/f"{name}.png")
    (dest/f"{name}.metrics").write_bytes(widths)

disc = Image.new("RGBA",(256,256))
for y in range(256):
    for x in range(256):
        dx,dy=x-127.5,y-127.5
        r=math.hypot(dx,dy)
        angle=math.atan2(dy,dx)
        sheen=abs(math.cos(angle+.82))**9
        groove=math.sin(r*2.9+0.18*math.sin(angle*2))
        level=round(18+47*sheen+groove*(4+7*sheen)+8*(r/127))
        alpha=round(255*max(0,min(1,127-r,r-43)))
        disc.putpixel((x,y),(level,level+1,level+6,alpha))
disc.save(dest/"record.png")
