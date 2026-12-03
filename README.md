![RetroMusic Midnight Edition](assets/release/banner.png)

# RetroMusic for Nintendo 3DS

An offline MP3 player built for two screens. The upper display turns album art into a Midnight palette, a rotating vinyl label or a visualizer driven by the playing PCM samples. The touchscreen keeps the library and transport within reach.

**1.0.0-beta.1** · Day 02 of *30 Days, 30 Projects*. [Download the beta](https://github.com/Perrodevs/retromusic/releases/tag/v1.0.0-beta.1) · [Español](README.es.md) · [Release notes](docs/beta/RELEASE_NOTES.md)

The packaged binary ran in Azahar for 36 min 53 s with six tracks and zero recorded NDSP queue drains. The planned one-hour run ended early. Physical hardware testing remains pending.

![Native Album, Vinyl and Visualizer screens](assets/release/promo.jpg)

## Install

Extract the ZIP. Merge its **SD** folder into the root of your SD card. Supply the DSP dump from your own console, copy your MP3s into Music and launch RetroMusic from Homebrew Launcher. The first run indexes your music and opens a short welcome screen. Settings → Idioma switches Spanish to English.

```text
/
├── Music/                        your MP3 files and subfolders
│   ├── Track.mp3
│   └── Track.jpg                 optional same-stem local cover
└── 3ds/
    ├── dspfirm.cdc               supplied by the console owner
    └── RetroMusic/
        ├── RetroMusic.3dsx
        └── RetroMusic.smdh
```

## Using the player

- **Library** indexes up to 2,048 paths. Browse songs, artists, albums, genres, favorites or recent history. Tap the middle chip to cycle sorting by path, title, artist or album. Search uses the system software keyboard. A folder may contain different files with the same title.
- **Playlists** are in Library → Playlists. Create or rename a list, add tracks, move them up or down, remove entries, then play the list in order or shuffled. Deleting a list leaves the music files intact. Missing files are skipped during playlist playback.
- **Playback** supports pause, previous/next, queue inspection and append, shuffle, repeat one/all, volume and seeking. Tap the mini player's title to open the transport. Tap the central timeline to seek. START checkpoints your song and position. Restoration opens it paused.
- **Artwork** reads ID3v2.3/v2.4 text and APIC JPEG/PNG images. Drop a same-stem JPG, PNG or JPEG beside an MP3 to supply missing artwork. The local cover importer can resize larger images. Settings can turn off adaptive colors or lower the render rate.
- **Controls** use A for selection or play/pause on Home, B to return or stop, X for the next visual mode, Y for favorite, L/R for track changes, SELECT for tabs and START to exit. Left/right seek five seconds on the main screens or page through menus. Touch rows to play and drag the library vertically.

## Compatibility and limits

The ARMv6K build targets Homebrew Launcher on Old and New 3DS. See the [release candidate audit](docs/beta/FINAL_QA.md) and [physical-console checklist](docs/beta/HARDWARE.md). Speaker/headphone routing, lid behavior and battery life require real devices. Indexing is synchronous. Large unindexed MP3s can take time to open. Playlists/history refer to file paths. Rename or move a file and it must be re-added. Glyph coverage is limited to Latin-1. ID3v2.2, globally unsynchronized tags, extended headers and non-MP3 codecs are outside this beta. Cover decoding is bounded to 2 MiB compressed, 1,048,576 pixels and 2,048 pixels per side.

## Development

Run `make -j4` with devkitARM, libctru, Citro2D, Citro3D and 3dstools. `make test` runs the host suites. The audio worker owns dr_mp3 and NDSP, while the UI owns indexing, persistence, input and GPU textures. The SD holds metadata, favorites, history, playlists and preferences. [Build and architecture](docs/beta/BUILD.md) · [Install guide](docs/beta/INSTALL.md) · [Demo](assets/release/demo.gif)

Original code and release art use the [MIT license](LICENSE). Manrope uses SIL OFL 1.1. Runtime and decoder notices are in [THIRD_PARTY_NOTICES](THIRD_PARTY_NOTICES). [Changelog](CHANGELOG.md) · [Contributing](CONTRIBUTING.md)

## Roadmap

**1.1 · Music Buddies** — animated companions, authorized GIF imports, scenes and customization. The reusable animation engine remains in source. **1.2 · Audio Experience** — more codecs, EQ, visualizers and power improvements.
