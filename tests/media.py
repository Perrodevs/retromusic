from pathlib import Path
import subprocess
import tempfile
import struct

with tempfile.TemporaryDirectory() as temp:
    p=Path(temp)
    def run(*args):
        return subprocess.run(list(map(str,args)),check=True,capture_output=True)
    src="tools/preview/Moonrise.mp3"
    for v in (3,4):
        run("ffmpeg","-v","error","-i",src,"-i","assets/native/sleeve.png","-map","0:a","-map","1:v",
            "-c","copy","-disposition:v","attached_pic","-id3v2_version",v,"-metadata","title=Canción",
            "-metadata","artist=Artista","-metadata","album=Midnight",p/f"v{v}.mp3")
    (p/"broken.mp3").write_bytes(b"ID3\x04\x00\x00\x00\x00\x10\x7fAPIC\x7f")
    def syncsafe(number):
        return bytes((number >> shift) & 127 for shift in (21, 14, 7, 0))
    artist = b"\x03" + "Ámbar\0Luz".encode()
    title = b"\x03" + ("Noche " * 140).encode()
    frames = b"".join(key + syncsafe(len(value)) + bytes(2) + value
                      for key, value in [(b"TPE1", artist), (b"TIT2", title)])
    (p/"many.mp3").write_bytes(b"ID3\x04\0\0" + syncsafe(len(frames)) + frames)
    run("c++","-std=c++17","-fsanitize=address,undefined","-Isource","tests/media_tags.cpp",
        "source/media/id3.cpp","source/library/library.cpp","-o",p/"tags")
    print(run(p/"tags",p/"v3.mp3",p/"v4.mp3",p/"broken.mp3",p/"many.mp3").stdout.decode().strip())
    run("c++", "-std=c++17", "-Wall", "-Wextra", "-fsanitize=address,undefined", "-Isource",
        "tests/metadata_roundtrip.cpp", "source/media/id3.cpp", "source/library/library.cpp",
        "-o", p/"roundtrip")
    print(run(p/"roundtrip", p/"roundtrip.mp3").stdout.decode().strip())
    run("ffmpeg","-v","error","-f","lavfi","-i","testsrc2=size=60x32:rate=8:duration=1","-c:v","ffv1",p/"src.mkv")
    run("python3","tools/import_buddy.py",p/"src.mkv","--sd",p,"--slot","teclado","--width",128,"--height",128,"--fps",8)
    data=(p/"3ds/RetroMusic/buddies/teclado/buddy.rmb").read_bytes()
    magic,w,h,fps,count,cols,rows,tw,th=struct.unpack_from("<4s8I",data)
    assert (magic,w,h,fps,count)==(b"RMB2",128,128,8,8)
    assert len(data)==36+tw*th*4*((count+cols*rows-1)//(cols*rows))
    assert data[36]==0  # transparent letterbox
    print("OK: local import, SD slot, atlas format, exact byte count, letterboxing")
