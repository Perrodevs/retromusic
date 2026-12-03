# RetroMusic 1.0.0-beta.1 — Midnight Edition

Public prerelease for Day 02 of 30 Days, 30 Projects. The downloadable ZIP is for Homebrew Launcher. Extract the archive, merge the SD folder contents into the card root, add authorized MP3s under /Music and supply your own DSP dump. See INSTALL.md and HARDWARE.md.

The touchscreen library now includes artwork, favorites, history, playlists, collection filters, search and sorting. The player supports queued tracks, shuffle, repeat, absolute seek and saved position. Settings offers Spanish/English, adaptive color, the default top-screen mode, power saving, volume and rescan. The top screen preserves Album, Vinyl and Visualizer.

Validation covers host tests and Azahar. Real-console audio, power draw, headphone routing and lid behavior remain pending. Only MP3 is supported. Libraries are capped at 2,048 tracks. Indexing is synchronous, and a manual rebuild reopens the player. The queue is in memory; playlists persist by path. Music Buddies are reserved for 1.1. No DSP firmware, sample music or commercial artwork is included.

This build scrolls long metadata in the available native screen width, indexes album folders beginning with an ellipsis, displays multiple ID3 artist names, and preserves the previous valid state snapshot when replacing a corrupt primary snapshot.

The packaged 3DSX was tested in Azahar 2126.2 at a 100% speed limit. Across 36 min 53 s, the monitor saw six tracks and recorded zero unexpected NDSP queue drains. The planned one-hour test and the extended digital capture ended early. The stress run confirmed 100 track changes, 100 pause/resume pairs, 100 visual mode changes and 100 tab changes. Old and New 3DS hardware testing, headphone output, lid behavior and battery life remain pending.

Download the ZIP for the Homebrew Launcher layout, SMDH icon and licenses. The standalone 3DSX is the same executable. SHA256SUMS.txt on the release page covers both downloads.
