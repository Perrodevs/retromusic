"""Synthesize the original tone study bundled with the Mac design preview."""
from array import array
from math import exp, pi, sin
from pathlib import Path
import subprocess
import sys

out = Path(__file__).resolve().parent / "preview" / "Moonrise.mp3"
rate = 22050
beat = .72
samples = array("h")
chords = [(53, 57, 60, 64), (50, 53, 57, 60), (46, 50, 53, 57), (48, 52, 55, 59)]
for i in range(round(beat * 32 * rate)):
    t = i / rate
    b = t / beat
    chord = chords[int(b / 8) % 4]
    step = int(b * 2)
    phase = (b * 2 - step) * beat / 2
    note = chord[(0, 2, 1, 3, 2, 0, 3, 1)[step % 8]] + 12
    freq = lambda midi: 440 * 2 ** ((midi - 69) / 12)
    chime = sin(2*pi*freq(note)*t) * exp(-phase*7) * min(1, phase*65)
    pad = sum(sin(2*pi*freq(n)*t) for n in chord) / 4
    bass = sin(2*pi*freq(chord[0]-12)*t) * exp(-(b%1)*2)
    envelope = min(1,t*4,(beat*32-t)*3)
    samples.append(int(12000 * envelope * (.35*pad + .34*chime + .26*bass)))
if sys.byteorder != "little":
    samples.byteswap()
subprocess.run(["ffmpeg","-v","error","-y","-f","s16le","-ar",str(rate),"-ac","1","-i","-",
                "-codec:a","libmp3lame","-b:a","64k","-metadata","title=Moonrise",
                "-metadata","artist=RetroMusic","-metadata","album=Midnight Studies",str(out)],
               input=samples.tobytes(),check=True)

