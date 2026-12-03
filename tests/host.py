from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory

root = Path(__file__).resolve().parents[1]
with TemporaryDirectory() as tmp:
    d=Path(tmp)
    (d/"sub").mkdir()
    (d/"bad.mp3").write_bytes(b"corrupt")
    (d/"ignore.txt").touch()
    # The scanner must skip oversized paths, hidden MP3s and directory symlink cycles.
    deep = d
    while len(str(deep / "too-long.mp3").encode()) < 768:
        deep = deep / ("long-" * 24)
    deep.mkdir(parents=True)
    (deep / "too-long.mp3").touch()
    (d / ".hidden.mp3").touch()
    (d / "sub" / "back").symlink_to(d, target_is_directory=True)
    for path,channels in [(d/"A.mp3",1), (d/"sub/Ámbar.MP3",2)]:
        run(["ffmpeg","-v","error","-f","lavfi","-i","sine=frequency=440:duration=2",
             "-ac",str(channels),"-codec:a","libmp3lame",str(path)],check=True)
    run(["c++","-std=c++17","-fsanitize=address,undefined","-g","-Isource","-Ithird_party/dr_libs",
         "tests/host.cpp","source/audio/decoder.cpp","source/library/library.cpp","-o",str(d/"test")],
        cwd=root,check=True)
    run([str(d/"test"),str(d)],check=True)

