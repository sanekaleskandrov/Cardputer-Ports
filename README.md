# Cardputer ADV · BinDeck ports

Source snapshots for **M5Stack Cardputer ADV / ESP32-S3**. Each project
keeps its own simulation, converter and build layout. The games run locally
from RAM and stream larger files from a FAT32 microSD.

| Port | Start here | RAM file |
|---|---|---|
| Buckshot Roulette | [BR-ADV](BR-ADV/) · [rules](BR-ADV/rules.h) | `BR-RAM.bin` |
| FR Legends | [FRL-ADV V7](FRL-ADV-V7/FRL-ADV/) · [tests](FRL-ADV-V7/FRL-ADV/TESTS.md) | `FRL-RAM.bin` |
| Geometry Dash | [GD-ADV](GD-ADV-project/) · [RAM preparation](GD-ADV-project/BinDeck/gd/prepare.py) | `GD-RAM.bin` |
| San Andreas demo | [SA-ADV](SA-ADV/) · [board layer](SA-ADV/board/) | `SA-ADV.bin` |
| Wheelie Challenge | [Wheelie-ADV](Wheelie-ADV/) · [physics](Wheelie-ADV/main/physics.h) | `WC-RAM.bin` |
| Vice City | [separate reVC-ADV fork](https://github.com/sanekaleskandrov/reVC-ADV/tree/cardputer-adv/Cardputer) | `VC3D.bin` |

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
