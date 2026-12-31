# Cardputer ADV · Исходники портов / Port sources

Здесь исходники локальных портов: игровой код, сборка под ESP32-S3 и утилиты подготовки данных. `*-Store` обозначает отдельную сборку для магазина. [Готовые RAM-образы](https://github.com/sanekaleskandrov/Cardputer-Ports/releases/tag/v0.2.0) ставятся на microSD в `/Firmware`; ресурсы устанавливаются через [магазин](../store/README.ru.md). Прошивка DeckDuo выходит [отдельно в BinDeck](https://github.com/sanekaleskandrov/BinDeck/releases/tag/v0.2.0-beta.18).

Game code, ESP32-S3 builds and asset preparation tools. `*-Store` identifies the separate store builds. Install the [RAM images](https://github.com/sanekaleskandrov/Cardputer-Ports/releases/tag/v0.2.0) and their data through the [Game Store](../store/). [DeckDuo firmware](https://github.com/sanekaleskandrov/BinDeck/releases/tag/v0.2.0-beta.18) is a separate release.

| RAM BIN | Исходники порта / Port source | Сборка для магазина / Store build |
|---|---|---|
| `FFPS.BIN` | [Pizzeria Simulator](FFPS-ADV/) | [`FFPS-Store`](FFPS-Store/) |
| `FNAF.BIN` | [Five Nights at Freddy’s](FNAF-ADV/) | [`FNAF-Store`](FNAF-Store/) |
| `FNAF3.BIN` | [FNAF 3](FNAF3-ADV/) | [`FNAF3-Store`](FNAF3-Store/) |
| `UCN.BIN` | [Ultimate Custom Night](UCN-ADV/) | [`UCN-Store`](UCN-Store/) |
| `GRANNY.BIN` | [Granny](Granny-ADV/) | [`Granny-Store`](Granny-Store/) |
| `PVZ.BIN` | [Plants vs. Zombies](PVZ-ADV/) | [`PVZ-Store`](PVZ-Store/) |
| `LONGDRIV.BIN` | [The Long Drive](LongDrive-ADV/) | [`worlds.py LongDrive`](ADV-StoreKit/worlds.py) |
| `TERRARIA.BIN` | [Terraria](Terraria-ADV/) | [`worlds.py Terraria`](ADV-StoreKit/worlds.py) |
| `STARDEW.BIN` | [Stardew Valley](Stardew-ADV/) | [`worlds.py Stardew`](ADV-StoreKit/worlds.py) |
| `CS16.BIN`, `HALFLIFE.BIN` | [GoldDeck](GoldDeck/) | `GoldDeck/build.py --cs`, `GoldDeck/build.py` |
| `COMMUTE.BIN` | [Does Not Commute](Commute-ADV/) | [`Commute-Store`](Commute-Store/) |
| `MCPE.BIN` | [Minecraft PE](MCPE-ADV/) | [`MCPE-Store`](MCPE-Store/) |
| `POSTAL.BIN` | [POSTAL Plus](POSTAL-ADV/) | [`POSTAL-ADV/build.py`](POSTAL-ADV/build.py) |
| `PUKEY.BIN` | [Drunken Goddess Reflux](PukeyGoddess/) | [`PGS-Store`](PGS-Store/) |
| `SIDEFX.BIN` | [Side Effects](SideEffects/) | [`SideEffects-Store`](SideEffects-Store/) |
| `SA-STATE.BIN` | [GTA San Andreas](SA-State/) | [`SA-State/build.py`](SA-State/build.py) |
| `BRM-RAM.BIN` | [Buckshot Roulette 3D](BR3D-ADV/) | [`BR3D-ADV/build.py`](BR3D-ADV/build.py) |
| `VC3D.BIN` | [GTA Vice City](https://github.com/sanekaleskandrov/Vice-City-Cardputer-ADV/tree/main/Cardputer/reVC-ADV) | В репозитории порта / In the port repository |
| `GD-RAM.BIN` | [Geometry Dash](../GD-ADV-project/) | [BinDeck build](../GD-ADV-project/BinDeck/) |
| `WC-RAM.BIN` | [Wheelie Challenge](../Wheelie-ADV/) | [`build.ps1`](../Wheelie-ADV/build.ps1) |
| `FRL-RAM.BIN` | [FR Legends](../FRL-ADV-V7/FRL-ADV/) | [`build.py`](../FRL-ADV-V7/FRL-ADV/build.py) |
| `GRID.BIN` | [Signal Grid](../store/grid.c) | [Game Store tools](../store/) |

## Сборка / Building

Сохрани соседние папки: `GoldDeck`, `SideEffects`, `UCN-Store` и `ADV-StoreKit` используются несколькими портами. Windows-скрипты ожидают Python 3, Xtensa ESP32-S3 GCC, ESP-IDF, esptool и Zig для тестов; пути и версии указаны в скриптах сборки и README порта. Некоторые оригинальные скрипты используют локальные рабочие каталоги на `D:`. Для конвертеров и тестов нужны свои оригинальные ресурсы или совместимые банки. Исполняемые файлы исходных игр, APK и сохранения в этот архив не входят.

Keep the sibling directories together. The original Windows scripts expect the toolchains and paths listed in each project. Original game executables, APKs and save files are excluded. The standalone `install.py` helpers for FFPS, FNAF, PVZ and Stardew expect your own `CARDPUTER_USB_SERIAL` and `CARDPUTER_VOLUME_SERIAL` environment values; installation through DeckDuo does not need them.

**Пример / Example: Pizzeria Simulator (store build).** Copy the three files from [`store/v2/games/FFPS/data`](../store/v2/games/FFPS/data/) to `ports/FFPS-ADV/BinDeck/Games/PIZ/` in your local checkout. Then run from the repository root:

```powershell
python ports/FFPS-Store/build.py
```

Result: `ports/FFPS-Store/BinDeck/Firmware/FFPS.bin`. Add `--host` to run the desktop game tests with the same data. The Terraria host tests use the synthetic fixture generated with `ports/Terraria-ADV/legacy_fixture.py`.
