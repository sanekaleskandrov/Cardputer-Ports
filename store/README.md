# DeckDuo Game Store for M5Stack Cardputer ADV

**English** · [Русский](README.ru.md) · [All projects](../) · [Publish your game](COMMUNITY.md)

**Install a game and its data together.** DeckDuo gets the RAM application
and manifest from GitHub, fetches the listed textures, models and effects,
and verifies the files on microSD before activating the game. Signal Grid
downloads directly. The other three ports read your converted ZIPs through
DeckData on your PC.

| Catalogue | Signal Grid |
|---|---|
| ![Browse the store](screens/store.png) | ![Puzzle details](screens/install.png) |
| **San Andreas** | **Vice City** |
| [![SA-STATE](screens/san-andreas.png)](../SA-State/) | [![VC3D](screens/vice.png)](https://github.com/sanekaleskandrov/Vice-City-Cardputer-ADV) |
| **Buckshot Roulette 3D** | **Downloading assets** |
| [![BRM](screens/roulette.png)](../BR3D-ADV/) | ![File progress](screens/downloading.png) |

These are desktop renders of the DeckDuo development build. You need the
firmware with the **4 Store** tab and a FAT32 microSD. The standalone
`BD-EN.bin` library does not include Wi-Fi.

## What gets installed

| Game | Data | Place beside DeckData.py |
|---|---|---|
| [Signal Grid](grid.c) | [32 boards](v2/GRID/BOARDS.DAT) | GitHub only, no PC needed |
| [GTA San Andreas](../SA-State/) | [40 files](v2/SA-STATE.TXT) · 1,003 MiB | `SA-STATE-BinDeck.zip` |
| [GTA Vice City](https://github.com/sanekaleskandrov/Vice-City-Cardputer-ADV) | [41 files](v2/VC3D.TXT) · 414 MiB | `reVC-ADV-BinDeck.zip` and `VC3D-BinDeck-Update.zip` |
| [Buckshot Roulette 3D](../BR3D-ADV/) | [11 files](v2/BRM-RAM.TXT) · 16 MiB | `BRM-Cardputer-ADV.zip` |

## First installation

1. Press **5** on the DeckDuo home screen to select language, clock and Wi-Fi.
   Connect the PC to the same home network. For Signal Grid skip to step 3.
2. Download this repository on Windows with Python 3.11+. Put your matching
   ZIPs in `store/` without extracting them. Run `python store/DeckData.py`
   from the repository root and check the number of files found.
3. Press **4** on the Cardputer. Use **W/S** to select a game, **Enter** to
   open details, **A/D** to browse the images and **Space** for full screen.
   Press **Enter** again to install.
4. On the first local download, type the six digits from the
   [Cardputer screen](screens/pair.png) **on the PC**. Keep DeckData open.
   For subsequent installs just run the same script.
5. Press **Backspace**, then **1** to open BinDeck and run the installed game.
   All four builds read `/DECK.LNG` at launch.

## Updates and repair

With saved Wi-Fi, DeckDuo checks recognised official builds at startup, when
opening the store and on **R**. If an asset is missing or truncated, start
DeckData and refresh. Interrupted LAN transfers resume from the saved offset.
Use **Verify** for a complete SHA-256 check. Leave space for staging and backups.
Existing saves, newer images and unrecognised local applications are preserved.
Updates from community forks require manual selection.

If the PC address changes, run `python store/DeckData.py --wifi` and press **P**
in the catalogue. Allow UDP 43822 for pairing and TCP 43821 for local HTTP
downloads on your private network. For USB pairing, substitute your microSD
drive letter in `python store/DeckData.py --pair E:/`. Keep `/DECKSHOP/LOCAL.TXT`
private. Personal saves and music tracks are not served.

## Catalogue format

[Official index](v2/index.txt) · [Community index](v2/forks.txt) · [Legacy index](catalog.txt)

`DECK2` is followed by `STEM|TITLE|REV|BYTES|SHA256|FOLDER|DATA_BYTES|MANIFEST_SHA256|PREVIOUS_SHA256|SOURCE`.
Each `v2/STEM.TXT` uses `FILE.EXT|BYTES|SHA256|MODE`: `G` for GitHub, `L` for
local data, `S` for a factory save installed only when missing. Community games
use `G` only. Apps without data use `-|0|-` for folder, data size and manifest.
