# Minecraft Pocket Edition · порт 3.0 для Cardputer ADV

Версия порта в магазине — **3.0**. В игре на титульном экране указана версия
Pocket Edition **v0.3.0 alpha**. Это отдельная адаптация для ESP32-S3 с
режимами Survival и Creative, генерацией по сиду и тремя локальными мирами.

![Мир в Creative](cover.png)

**Установка:** подключи Wi-Fi, нажми **4** в DeckDuo beta 6 или новее.
Если магазин уже открыт, нажми **R**. Выбери **Minecraft PE 3.0** клавишами
**W/S** и дважды нажми **Enter**. Скачиваются приложение и оба файла ресурсов.
В главном меню выбери игру и нажми **Enter**. Для начала игры — **Start Game → Create new**.

**Управление:** WASD — движение, IJKL — обзор, пробел — прыжок, F/G — сломать
или поставить блок, E — инвентарь, C — крафт, Z — полёт в Creative.
**P → Quit to title** сохраняет мир. **P → Quit** на титульном экране возвращает в лаунчер.

| Файл на FAT32 microSD | Назначение |
|---|---|
| `/Firmware/MCPE.BIN` | [Приложение](game.bin) |
| `/Games/MCPE/ART.BIN` | [Графика](data/ART.BIN) |
| `/Games/MCPE/SOUND.DAT` | [Звуковые эффекты](data/SOUND.DAT) |
| `/Games/MC/WORLD1.SAV` … `WORLD3.SAV` | Миры, общие с прежней сборкой Cardputer |

Недостающие слоты создаются при запуске. Сохранения не входят в пакет магазина.
При ручной установке скопируй первые три файла по указанным путям, оставив
`/Games/MC` на месте. Сетевой игры и импорта миров Android нет.

## English

**Minecraft PE 3.0** is the Cardputer port version. The title screen identifies the
Pocket Edition version as **v0.3.0 alpha**. In DeckDuo beta 6 or later press
**4**, refresh with **R**, select the game and press **Enter** twice. Launch from
the home screen. Choose **Start Game → Create new** for Survival or Creative.

The store installs the app, graphics and sound effects at the first three paths
above. Existing worlds in `/Games/MC` are reused; only missing slots are created.
Use **P → Quit to title** to save. Single player only. No Android world import.

The store build uses [FatFs R0.15](https://elm-chan.org/fsw/ff/) © 2022 ChaN
for first-run save file creation. Screenshots are from the desktop test build.

![Survival](1.png)
![Creative inventory](2.png)
![TNT](3.png)
