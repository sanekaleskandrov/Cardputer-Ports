# DeckDuo · Game Store

[English](../README.md) · [Русский](../README.ru.md)

The **Game Store** in the new DeckDuo build reads [catalog.txt](catalog.txt)
over HTTPS. Select a game with **W/S**, press **Enter** to inspect and
**Enter** again to install. Return to **BinDeck** to launch the RAM app.
The standalone `BD-EN.bin` library does not include Wi-Fi.
Use **A/D** on the details page to browse screenshots, **Space** to
view full screen and **Backspace** to return.

[DeckDuo preview on PC · Экраны тестовой сборки на ПК](https://github.com/sanekaleskandrov/BinDeck/blob/main/README.ru.md#deckduo--магазин-игр)

| RAM app | Required files on the card |
|---|---|
| [Signal Grid](GRID.BIN) | None. Light all 25 cells. **WASD** moves, **Enter** toggles a cross, **R** resets the board, **Backspace** restarts the device. [Source](grid.c) |
| [San Andreas](../SA-State/) | Matching local `/Games/SA2/` data |
| [Buckshot Roulette 3D](../BR3D-ADV/) | Matching local `/Games/B3/` data |

## Установка

В новой сборке DeckDuo настрой Wi-Fi и открой **Game Store**. Выбери игру
клавишами **W/S**, нажми **Enter**, проверь имя и размер файла. Ещё одно
нажатие **Enter** установит RAM-приложение в `/Firmware`. Для запуска вернись
в **BinDeck**. В отдельном `BD-EN.bin` магазина нет.

В карточке игры **A/D** переключают скриншоты, **Пробел** открывает кадр
на весь экран, **Backspace** возвращает назад. Логотипы и снимки трёх игр
включены в сборку DeckDuo. Для новых игр без иллюстраций есть стандартный значок.

**Signal Grid** работает на пустой карте. Зажги все 25 клеток. **WASD** —
перемещение, **Enter** переключает клетку и её соседей по вертикали и горизонтали,
**R** начинает поле заново, **Backspace** перезапускает устройство.

Для SA-STATE и BRM подготовь данные из своей копии игры. Магазин сверяет
размеры основных файлов и загружает только код приложения. Данные, музыка и
сохранения не входят в каталог. Для установки вручную можно скопировать
[SA-STATE.BIN](SA-STATE.BIN) или [BRM-RAM.BIN](BRM-RAM.BIN) в `/Firmware`.

## Catalogue format

`DECK1`, then one ASCII row per game:
`STEM|TITLE|BYTES|SHA256|FOLDER|FILE.EXT:BYTES,...`.
Use an uppercase FAT 8.3 stem and a matching `STEM.BIN` in this directory.
Use `-|-` for standalone games. The folder is relative to `/Games`.
Only RAM applications for ESP32-S3 belong here. The launcher checks the
download against this catalogue; BinDeck verifies the image before launch.
