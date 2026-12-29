# Cardputer ADV · BinDeck ports

Source snapshots for **M5Stack Cardputer ADV / ESP32-S3**. Each project
keeps its own simulation, converter and build layout. The games run locally
from RAM and stream larger files from a FAT32 microSD.

## Game gallery

Select a game to see its screenshots, controls and build notes.

| [FR Legends · V7](FRL-ADV-V7/FRL-ADV/) | [Wheelie Challenge](Wheelie-ADV/) |
|:---:|:---:|
| [![Silvia S13 drifting past a cone](FRL-ADV-V7/FRL-ADV/device/vinylrace.png)](FRL-ADV-V7/FRL-ADV/) | [![Rider balancing on the rear wheel](Wheelie-ADV/wheelie.png)](Wheelie-ADV/) |
| `FRL-RAM.bin` · Cardputer · [Tests](FRL-ADV-V7/FRL-ADV/TESTS.md) | `WC-RAM.bin` · Cardputer · [Physics](Wheelie-ADV/main/physics.h) |
| **[Geometry Dash](GD-ADV-project/)** | **[Buckshot Roulette](BR-ADV/)** |
| [![Flying between spikes in Geometry Dash](GD-ADV-project/screens/ship.png)](GD-ADV-project/) | [![The dealer across the table in round one](BR-ADV/screens/table.png)](BR-ADV/) |
| `GD-RAM.bin` · PC render · [RAM preparation](GD-ADV-project/BinDeck/gd/prepare.py) | `BR-RAM.bin` · PC render · [Rules](BR-ADV/rules.h) |
| **[San Andreas · Grove Street](SA-ADV/)** | **[Vice City · reVC-ADV](https://github.com/sanekaleskandrov/reVC-ADV)** |
| [![On foot beside the Greenwood on Grove Street](SA-ADV/grove.png)](SA-ADV/) | [![Driving along Washington Beach](screens/vice-city.png)](https://github.com/sanekaleskandrov/reVC-ADV) |
| `SA-ADV.bin` · PC render · [Board layer](SA-ADV/board/) | `VC3D.bin` · Cardputer · [Separate fork](https://github.com/sanekaleskandrov/reVC-ADV/tree/cardputer-adv/Cardputer) |

## What to build

These are source snapshots, **not bundled games**. The project-specific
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

The five local snapshots above were supplied without upstream Git history.
Their names identify the target games; they are independent adaptations.
