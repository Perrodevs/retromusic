from pathlib import Path
from subprocess import check_output, run
from tempfile import TemporaryDirectory

with TemporaryDirectory() as temp:
    folder = Path(temp)
    binary = folder / "decoder-test"
    run(["c++", "-std=c++17", "-fsanitize=address,undefined", "-Wall", "-Wextra", "-Isource",
         "-Ithird_party/dr_libs", "tests/audio_matrix.cpp", "source/audio/decoder.cpp",
         "-o", binary], check=True)
    for rate, channels, quality in [(16000, 1, ["-b:a", "32k"]), (22050, 2, ["-q:a", "6"]),
                                    (32000, 1, ["-b:a", "80k"]), (44100, 2, ["-q:a", "2"]),
                                    (48000, 2, ["-b:a", "320k"])]:
        track = folder / "track.mp3"
        run(["ffmpeg", "-v", "error", "-y", "-f", "lavfi", "-i", "sine=d=3.2",
             "-ar", str(rate), "-ac", str(channels), "-codec:a", "libmp3lame",
             *quality, "-id3v2_version", "0", track], check=True)
        run([binary, track, str(rate), str(channels), "3.2"], check=True)
    partial = folder / "incomplete.mp3"
    encoded = track.read_bytes()
    partial.write_bytes(encoded[:len(encoded) // 2])
    raw = check_output(["ffmpeg", "-v", "error", "-i", partial, "-f", "s16le", "-"])
    run([binary, partial, "48000", "2", str(len(raw) / (48000 * 4))], check=True)
    for invalid in (b"", b"not audio", b"RIFF" + bytes(40)):
        track.write_bytes(invalid)
        run([binary, track, "0", "0", "0"], check=True)
    print("OK: 5 MP3 encodings, untagged audio, truncated stream, empty and invalid files")
