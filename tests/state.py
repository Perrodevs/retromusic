from pathlib import Path
from subprocess import run
from tempfile import TemporaryDirectory
with TemporaryDirectory() as folder:
    d=Path(folder)
    run(["ffmpeg","-v","error","-f","lavfi","-i","sine=d=0.2","-metadata","title=Same title",
         "-metadata","genre=Ambient","-metadata","artist=RetroMusic","-c:a","libmp3lame",d/"sample.mp3"],check=True)
    run(["c++","-std=c++17","-fsanitize=address,undefined","-Isource","tests/state.cpp",
         "source/library/library.cpp","source/library/storage.cpp","source/media/id3.cpp","-o",d/"test"],check=True)
    run([d/"test",d,d/"sample.mp3"],check=True)
