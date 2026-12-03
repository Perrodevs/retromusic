# Build, architecture and packaging

Install devkitARM, libctru, Citro2D, Citro3D and 3dstools from devkitPro. A normal build uses the committed Manrope atlases and record texture. Python 3 is used to normalize compiler diagnostics from the SDK. For host tests, install a C++17 compiler with AddressSanitizer and UndefinedBehaviorSanitizer, Python 3 and FFmpeg.

```sh
make -j4
make test
python3 tools/package_beta.py
```

The default SDK root is /opt/devkitpro. Override DEVKITPRO for a custom SDK location. The target uses ARMv6K, hard-float and the libctru 3DSX startup. The tested SDK is devkitARM r68, libctru 2.7.0, Citro2D 1.7.0, Citro3D 1.7.1 and 3dstools 1.3.1. The Makefile invokes smdhtool and 3dsxtool. Only the active glyph sheets, notice and vinyl texture enter RomFS. The native binary shares no dependency on the design studio.

- The main thread handles HID, the software keyboard, SD indexing, playlists and dual-screen rendering. Each MP3 is identified by its relative position in a sorted collection of full SD paths. Saved lists and history use paths, so equal titles on different files are preserved.
- The worker owns the MP3 decoder, NDSP channel, shuffle/repeat state and three PCM buffers. Input handlers enqueue commands under a light lock. The UI reads a snapshot of playback and the PCM envelope. Manual refresh exits the old player, rebuilds the index and applies session restoration.
- ID3 offsets, text, file size and modification time form the on-disk index. A manual refresh forces a reread. Embedded JPEG/PNG artwork has precedence over a same-stem local image. Six texture slots bound the GPU artwork cache. Extremely large, malformed or unsupported images fall back to the empty artwork state.
- Collections are stored in bounded, length-prefixed snapshots. A temporary file is staged beside the destination. The most recent previous generation is available as a backup. The application reads music files without opening them for writing.
- Optional diagnostics are enabled by an empty /3ds/RetroMusic/measure.flag. scans.csv records file count, recursive enumeration ms and metadata ms. session.csv records guest ms, track, mode, reserved column, elapsed seconds, drained queues, free linear bytes, heap bytes, status, sampled FPS, Citro3D processing/drawing ms, most recent block decode µs and resident texture bytes. Release packages omit the marker.
- CIA generation was evaluated. The installed toolchain provides 3dsxtool/smdhtool but lacks makerom and bannertool. This beta targets Homebrew Launcher.
