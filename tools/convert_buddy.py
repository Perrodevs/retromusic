"""Convert one user-selected animation to power-of-two atlas pages and a loop."""
import argparse
import json
import math
import struct
import subprocess
import tempfile
from pathlib import Path

def convert(source, output, width, height, fps, max_frames):
    source, output = source.resolve(), output.resolve()
    if not source.is_file() or output.exists():
        raise ValueError("Se requiere una fuente existente y una carpeta de salida nueva.")
    if not (8 <= width <= 512 and 8 <= height <= 512 and 1 <= fps <= 30 and 1 <= max_frames <= 1800):
        raise ValueError("Límites: lados de 8–512 px, 1–30 fps y 1–1800 frames.")
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output.parent) as temp:
        work = Path(temp)
        dest = work/"result"
        dest.mkdir()
        def ffmpeg(*args):
            subprocess.run(["ffmpeg","-nostdin","-v","error","-y",*map(str,args)],check=True)
        pattern = work/"frame-%05d.png"
        vf = f"fps={fps},scale={width}:{height}:force_original_aspect_ratio=decrease:reset_sar=1,format=rgba,pad={width}:{height}:(ow-iw)/2:(oh-ih)/2:color=black@0"
        ffmpeg("-i",source,"-an","-vf",vf,"-frames:v",max_frames+1,pattern)
        count=len(list(work.glob("frame-*.png")))
        if count==0 or count>max_frames:
            raise ValueError("La secuencia está vacía o supera el límite de frames.")
        cols=min(512//width, count)
        rows=min(512//height, math.ceil(count/cols))
        per_page=cols*rows
        tex_w=1 << (cols*width-1).bit_length()
        tex_h=1 << (rows*height-1).bit_length()
        pages=[]
        for start in range(0,count,per_page):
            name=f"atlas-{len(pages):02d}.png"
            tile=f"tile={cols}x{rows}:nb_frames={min(per_page,count-start)}:color=black@0,pad={tex_w}:{tex_h}:color=black@0"
            ffmpeg("-start_number",start+1,"-i",pattern,"-vf",tile,"-frames:v",1,dest/name)
            pages.append(name)
        # Each page is already arranged for direct upload to PICA200 texture memory.
        tile_order = sorted(((x,y) for y in range(8) for x in range(8)),
                            key=lambda xy: sum(((xy[axis] >> b) & 1) << (2*b+axis)
                                               for axis in (0,1) for b in range(3)))
        with (dest/"buddy.rmb").open("wb") as packed:
            packed.write(struct.pack("<4s8I",b"RMB1",width,height,fps,count,cols,rows,tex_w,tex_h))
            for name in pages:
                rgba=subprocess.check_output(["ffmpeg","-v","error","-i",str(dest/name),
                                              "-f","rawvideo","-pix_fmt","rgba","-"])
                out=bytearray()
                for ty in range(0,tex_h,8):
                    for tx in range(0,tex_w,8):
                        for x,y in tile_order:
                            j=4*((ty+y)*tex_w+tx+x)
                            r,g,b,a=rgba[j:j+4]
                            out.extend(((b&240)|(a>>4),(r&240)|(g>>4)))
                packed.write(out)
        ffmpeg("-framerate",fps,"-i",pattern,"-loop",0,dest/"preview.gif")
        info=dict(source=source.name,frameWidth=width,frameHeight=height,fps=fps,frames=count,
                  columns=cols,rows=rows,pageWidth=tex_w,pageHeight=tex_h,pages=pages,
                  estimatedBytesPerRGBA4Page=tex_w*tex_h*2,frameOrder="row-major")
        (dest/"animation.json").write_text(json.dumps(info,indent=2)+"\n")
        dest.rename(output)

if __name__ == "__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("input",type=Path);p.add_argument("output",type=Path)
    p.add_argument("--width",type=int,default=96);p.add_argument("--height",type=int,default=96)
    p.add_argument("--fps",type=int,default=10);p.add_argument("--max-frames",type=int,default=180)
    args=p.parse_args()
    try:
        convert(args.input,args.output,args.width,args.height,args.fps,args.max_frames)
    except (OSError,ValueError,subprocess.CalledProcessError) as err:
        p.exit(1,f"{err}\n")

