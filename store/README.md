# DeckDuo Game Store for M5Stack Cardputer ADV

**English** · [Русский](README.ru.md) · [All projects](../) · [Publish your game](COMMUNITY.md)

**Install a game and its data together.** DeckDuo gets the RAM application
and manifest from GitHub, fetches the listed textures, models and effects,
and verifies the files on microSD before activating the game. New games,
icons, backgrounds and screenshots appear without a firmware update.
[Add a game](LIVE.md) · [Catalogue](v2/live/catalog-data.txt) ·
[Port sources](../ports/) · [RAM BIN releases](https://github.com/sanekaleskandrov/Cardputer-Ports/releases/tag/v0.2.0)

| Catalogue · 23 games | Pizzeria Simulator |
|---|---|
| ![Browse the current store](screens/store.png) | [![Pizzeria Simulator installation card](screens/ffps-store.png)](v2/games/FFPS/) |
| **San Andreas** | **Vice City** |
| [![SA-STATE](screens/san-andreas.png)](../SA-State/) | [![VC3D](screens/vice.png)](https://github.com/sanekaleskandrov/Vice-City-Cardputer-ADV) |
| **Buckshot Roulette 3D** | **Downloading assets** |
| [![BRM](screens/roulette.png)](../BR3D-ADV/) | ![Automatic update with speed and ETA](screens/update-progress.png) |

These are desktop renders of the DeckDuo development build. You need the
firmware with the **4 Store** tab and a FAT32 microSD. The standalone
`BD-EN.bin` library does not include Wi-Fi.

## Recent additions

| [Pizzeria Simulator](v2/games/FFPS/) | [The Long Drive](v2/games/LONGDRIV/) | [Terraria](v2/games/TERRARIA/) |
|---|---|---|
| [![Pizzeria floor plan](v2/games/FFPS/1.png)](v2/games/FFPS/) | [![Driving in the desert](v2/games/LONGDRIV/1.png)](v2/games/LONGDRIV/) | [![Building a cabin](v2/games/TERRARIA/2.png)](v2/games/TERRARIA/) |
| **[Stardew Valley](v2/games/STARDEW/)** | **[Plants vs. Zombies](v2/games/PVZ/)** | **[Granny](v2/games/GRANNY/)** |
| [![Spring harvest](v2/games/STARDEW/1.png)](v2/games/STARDEW/) | [![Lawn defense](v2/games/PVZ/1.png)](v2/games/PVZ/) | [![Hallway encounter](v2/games/GRANNY/1.png)](v2/games/GRANNY/) |
| **[Five Nights at Freddy’s](v2/games/FNAF/)** | **[FNAF 3](v2/games/FNAF3/)** | **[Ultimate Custom Night](v2/games/UCN/)** |
| [![Stage camera](v2/games/FNAF/1.png)](v2/games/FNAF/) | [![Vent camera](v2/games/FNAF3/2.png)](v2/games/FNAF3/) | [![Character grid](v2/games/UCN/1.png)](v2/games/UCN/) |

[Home screen, store cards and gameplay gallery](https://sanekaleskandrov.github.io/screenshots/#game-ffps)

## Install without a PC

[Drunken Goddess Reflux 0.3.1](v2/games/PUKEY/) combines card duels and a 3D bar. All ADV assets install without transcoding. The [official catalogue](LIVE.md) supports up to 2 GB of data per game.

[Side Effects 2.0](v2/games/SIDEFX/) is a turn-based 3D duel against a bot. The store installs models, rooms, textures and effects and keeps your `/Games/SFX/STATE.SAV` profile.

[Does Not Commute](v2/games/COMMUTE/) includes 125 trips across eight districts. The store installs models, maps and sound effects while preserving `TRIPS.SAV` and any local `RADIO.PCM`.

[Minecraft PE 3.0](v2/games/MCPE/) installs with graphics and sound effects on beta 6 or later. Updates preserve the three local worlds in `/Games/MC`.

Starting with [DeckDuo 0.2.0 beta 7](https://github.com/sanekaleskandrov/BinDeck/releases/tag/v0.2.0-beta.7), the store installs [Half-Life](v2/games/HALFLIFE/) and [Counter-Strike 1.6](v2/games/CS16/) over Wi-Fi with their maps and other assets. Existing `state.sav` files are preserved. For beta 6, use the [local data converter](GoldDeck/).

1. Connect the handheld to Wi-Fi and press **4**. In the list, **A** selects
   GitHub only. **D** enables DeckData for this session. Boot defaults to GitHub.
2. Select a game with **W/S**, press **Enter** for its details and again to
   install. In the details view **A/D** browse screenshots and **Space** enlarges one.
3. Return to the home screen. Select the game with **W/S** and press **Enter**.

GitHub mode never contacts a PC. The store downloads programs and manifests
from the catalogue and reuses matching data on microSD. When files are missing
and no personal source is configured, DeckDuo checks the [shared source list](v2/sources.txt)
on GitHub without requiring an account. Public packs for SA-STATE, VC3D, BRM-RAM and
Geometry Dash music are downloaded from `sanekaleskandrov/Cardputer-Ports-Data`. A `-` means
no public pack is available; then use your own files on the card or
[your own repository](GITHUB.md). Without a source, the store names the missing file.
Blank saves are created on the card only when absent. Installation completes
after verification of the full package. `store/mirror.py` (`prepare`, `upload`,
`check`, `config`) uploads your own files to a GitHub repository in one commit;
see the [steps](GITHUB.md#upload-your-own-files-to-github).

## Game data and optional DeckData mode

| Game | Data | Place beside DeckData.py |
|---|---|---|
| [Signal Grid](grid.c) | [32 boards](v2/GRID/BOARDS.DAT) | GitHub only, no PC needed |
| [GTA San Andreas](../SA-State/) | [40 files](v2/SA-STATE.TXT) · 1,013 MiB | `SA-STATE-BinDeck.zip` |
| [GTA Vice City](https://github.com/sanekaleskandrov/Vice-City-Cardputer-ADV) | [41 files](v2/VC3D.TXT) · 414 MiB | `reVC-ADV-BinDeck.zip` and `VC3D-BinDeck-Update.zip` |
| [Buckshot Roulette 3D](../BR3D-ADV/) | [11 files](v2/BRM-RAM.TXT) · 16 MiB | `BRM-Cardputer-ADV.zip` |
| [Wheelie Challenge](screens/store-wc.png) | [`/Firmware/WC169.PAK`](v2/WC-RAM.TXT) | No PC needed |
| [POSTAL Plus](screens/store-postal.png) | [Data in `/Games/P1`](v2/POSTAL.TXT) · 25 MB | No PC needed |
| [Half-Life](v2/games/HALFLIFE/) | `/Games/HL1` · 61 maps | GitHub · about 179 MiB |
| [Counter-Strike 1.6](v2/games/CS16/) | `/Games/CS1` · 25 maps | GitHub · about 205 MiB |
| [FR Legends](screens/store-frl.png) | [`/Firmware/FRL217.PAK`](v2/FRL-RAM.TXT) | No PC needed |
| [Geometry Dash](screens/store-gd.png) | [`ICONS.DAT` and `RAMDATA.DAT`](v2/GD-RAM.TXT), [`00.PCM`…`10.PCM` tracks](v2/GD-EXT.TXT) in `/GDADV` | No PC needed |

Geometry Dash profiles and local levels stay on the card. The store installs
`ICONS.DAT` and `RAMDATA.DAT` in `/GDADV` and downloads missing `00.PCM`…`10.PCM`
tracks from GitHub without overwriting tracks already on the card. The game also
starts without separate tracks. Wheelie saves in `/WHEELIE` are never installed.

## POSTAL Plus

![POSTAL Plus](screens/store-postal.png)

In beta 5 press **4 → W → Enter → Enter**. Start POSTAL Plus from the home screen.
Choose **New Game → POSTAL → Medium → Start**. **Enter** skips the diary,
**WASD** moves, **X** walks, **Space** fires, **M** opens the map and **P** pauses.
[Watch Home in 53 seconds](https://sanekaleskandrov.github.io/screenshots/#postal).

The store pairs `POSTAL.BIN` with P1M3 maps, visuals, voices, effects and music:
the complete `SOUND.PCM` is downloaded from GitHub with the game. Compatible local
`SCRIPT.BIN` and `SOUND.PCM` copies are reused.
The two `GAME.SAV` sectors are created locally only when the file is absent.

## Transfer from a PC instead of a data repository

1. Connect the PC and Cardputer to the same home network.
2. Download this repository on Windows with Python 3.11+. Put your matching
   ZIPs in `store/` without extracting them. Run `python store/DeckData.py`
   from the repository root and check the number of files found.
3. Press **4**, then **D** in the list. Use **W/S** to select a game, **Enter** to
   open details, **A/D** to browse the images and **Space** for full screen.
   Press **Enter** again to install.
4. On the first local download, type the six digits from the
   [Cardputer screen](screens/pair.png) **on the PC**. Keep DeckData open.
   For subsequent installs just run the same script.
5. Press **Backspace**, then **1**. Select the game and press **Enter**.

## Updates and repair

With saved Wi-Fi, DeckDuo checks recognised official builds at startup, when
opening the store and on **R**. After an interruption select the source and
refresh. Interrupted LAN transfers resume from the saved offset.
Use **Verify** for a complete SHA-256 check. Leave space for staging and backups.
Existing saves, newer images and unrecognised local applications are preserved.
Updates from community forks require manual selection.

If the PC address changes, run `python store/DeckData.py --wifi` and press **P**
in the catalogue. Allow UDP 43822 for pairing and TCP 43821 for local HTTP
downloads on your private network. For USB pairing, substitute your microSD
drive letter in `python store/DeckData.py --pair E:/`. Keep `/DECKSHOP/LOCAL.TXT`
private. Personal saves and music tracks are not served.

## Catalogue format

[Official index](v2/index.txt) · [Native paths](v2/adv.txt) · [Community index](v2/forks.txt) · [Legacy index](catalog.txt)

Beta 4 appends the rows from `adv.txt` to `index.txt` before parsing.
Beta 5 also appends [`plus.txt`](v2/plus.txt) for POSTAL Plus and Geometry Dash
music. The `GD-EXT` row adds tracks to Geometry Dash instead of a separate shelf entry.
Keep the final newline in `index.txt`. `native.txt` supports beta 3 (FRL and GD only).

`DECK2` is followed by `STEM|TITLE|REV|BYTES|SHA256|FOLDER|DATA_BYTES|MANIFEST_SHA256|PREVIOUS_SHA256|SOURCE`.
Each `v2/STEM.TXT` uses `FILE.EXT|BYTES|SHA256|MODE`: `G` for GitHub, `L` for
owner-supplied data, `S` for a factory save created only when missing. Community games
use `G` only. Apps without data use `-|0|-` for folder, data size and manifest.
