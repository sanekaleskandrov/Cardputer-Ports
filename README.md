# Cardputer ADV · BinDeck ports

**English** · [Русский](README.ru.md) · [Game Store](store/) · [Port sources](ports/) · [RAM BIN releases](https://github.com/sanekaleskandrov/Cardputer-Ports/releases/tag/v0.2.0)

Source snapshots for **M5Stack Cardputer ADV / ESP32-S3**. Each project
keeps its own simulation, converter and build layout. The games run locally
from RAM and stream larger files from a FAT32 microSD.

[Stream Windows games with Remote Play](https://github.com/sanekaleskandrov/BinDeck/tree/main/RemotePlay) · [Install games and textures](store/)

## DeckDuo firmware for M5Stack Cardputer ADV

| Home screen · Pizzeria Simulator | Applications · 2 |
|---|---|
| [![Pizzeria Simulator on the DeckDuo home screen](store/screens/ffps-home.png)](store/v2/games/FFPS/) | [![Telegram with test messages](store/v2/apps/screens/telegram.png)](store/v2/apps/) |
| **Game Store** | **Remote Play** |
| [![Browse the store](store/screens/store.png)](store/) | [![Connect to a Windows game](screens/deckduo/remote.png)](https://sanekaleskandrov.github.io/remote-play/) |

Desktop renders. [DeckDuo 0.2.0 beta 18 channel](store/v2/apps/) · [Remote Play tab](screens/deckduo/remote-home.png) · [Screenshot gallery](https://sanekaleskandrov.github.io/screenshots/)

## Game gallery

Select a game to see its screenshots, controls and build notes.

| [FR Legends · V7](FRL-ADV-V7/FRL-ADV/) | [Wheelie Challenge](Wheelie-ADV/) |
|:---:|:---:|
| [![FR Legends main menu on Cardputer ADV](FRL-ADV-V7/FRL-ADV/device/home.png)](FRL-ADV-V7/FRL-ADV/) | [![Rider balancing on the rear wheel](Wheelie-ADV/wheelie.png)](Wheelie-ADV/) |
| `FRL-RAM.bin` · Cardputer · [Tests](FRL-ADV-V7/FRL-ADV/TESTS.md) | `WC-RAM.bin` · Cardputer · [Physics](Wheelie-ADV/main/physics.h) |
| **[Geometry Dash](GD-ADV-project/)** | **[Buckshot Roulette · BRM](BR3D-ADV/)** |
| [![Flying between spikes in Geometry Dash](GD-ADV-project/screens/ship.png)](GD-ADV-project/) | [![The 3D table and items in Buckshot Roulette](BR3D-ADV/screens/full.png)](BR3D-ADV/) |
| `GD-RAM.bin` · PC render · [RAM preparation](GD-ADV-project/BinDeck/gd/prepare.py) | `BRM-RAM.bin` · PC render · [Gallery](BR3D-ADV/) |
| **[GTA San Andreas · SA-STATE](SA-State/)** | **[GTA Vice City · VC3D](https://github.com/sanekaleskandrov/Vice-City-Cardputer-ADV)** |
| [![OG Loc: chasing Freddy on the PCJ-600](SA-State/screens/freddy.png)](SA-State/) | [![Police cruiser in traffic](screens/vice-city.png)](https://github.com/sanekaleskandrov/Vice-City-Cardputer-ADV) |
| `SA-STATE.bin` · PC render · [Gallery](SA-State/) | `VC3D.bin` · Cardputer · [Project and install](https://github.com/sanekaleskandrov/Vice-City-Cardputer-ADV) |

## Game Store

The [live catalogue](store/v2/live/catalog-data.txt) includes 23 games, with
[Pizzeria Simulator](store/v2/games/FFPS/), [The Long Drive](store/v2/games/LONGDRIV/),
[Terraria](store/v2/games/TERRARIA/) and [Stardew Valley](store/v2/games/STARDEW/)
among the recent additions. Press **4 → R** in DeckDuo to refresh. The store
downloads game data and checks for updates to recognised builds.
[Installation and screenshots](store/) · [Publish a game from a fork](store/COMMUNITY.md).
[Original BR source](BR-ADV/) · [Earlier Grove Street demo](SA-ADV/)

## What to build

The source directories are snapshots of the ports. Install the store editions
with their data through the [Game Store](store/). The project-specific
notes describe original local installations and may refer to images, SD
packages and generated headers that are not in Git. Supply the original
data locally. Review paths and toolchain versions before running the build
scripts; some use Windows temporary directories or project-specific tools.

- **BR / SA:** keep both directories together. `BR-ADV/build.py` shares
  `SA-ADV/board`. Prepare data with each project's Python converters first.
  Run `python build.py --host` in the relevant directory for PC tests.
- **FRL:** keep the sibling `BinDeck` and `reVC-ADV` support directories.
  Run the asset preparation scripts before `FRL-ADV/build.py`. This
  snapshot targets the handheld, not the experimental phone companion.
- **GD:** regenerate `main/generated` with the converters in `GD-ADV/tools`
  and adapt the RAM build with `BinDeck/gd`. The supplied snapshots of the
  base and RAM targets have different memory layouts.
- **Wheelie:** `tools/pack.py` creates the local asset table `main/assets.h`
  and the pack after the extraction stages. Use `tools/host.py` for PC tests.

## Run and develop

Use [BinDeck](https://github.com/sanekaleskandrov/BinDeck) to launch
`/Firmware/*.bin` marked as RAM. Place data at the paths expected by the
port. Preserve existing save files. A RAM image is not a flash installer.

[English tutorial](https://github.com/sanekaleskandrov/BinDeck/blob/main/PORTING.md)
· [По-русски](https://github.com/sanekaleskandrov/BinDeck/blob/main/PORTING.ru.md)
· [Agent skills](https://github.com/sanekaleskandrov/BinDeck/tree/main/.opencode/skills)

The original local snapshots were supplied without upstream Git history.
Their names identify the target games; they are independent adaptations.
