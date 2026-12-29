# DeckDuo · Game Store

[English](../README.md) · [Русский](../README.ru.md)

The **Game Store** in DeckDuo v2 reads the [official catalogue](v2/index.txt)
and [community index](v2/forks.txt)
over HTTPS. Select a game with **W/S**, press **Enter** to inspect and
**Enter** again to install. Return to **BinDeck** to launch the RAM app.
The standalone `BD-EN.bin` library does not include Wi-Fi.
Use **A/D** on the details page to browse screenshots, **Space** to
view full screen and **Backspace** to return.

[DeckDuo preview on PC · Экраны тестовой сборки на ПК](https://github.com/sanekaleskandrov/BinDeck/blob/main/README.ru.md#deckduo--магазин-игр)

| RAM app | Automatic data installation |
|---|---|
| [Signal Grid](v2/GRID.BIN) | [32 puzzle boards](v2/GRID/BOARDS.DAT) from GitHub. **WASD** moves, **Enter** toggles a cross, **R** resets the board. [Source](grid.c) |
| [San Andreas](../SA-State/) | [RAM image](v2/SA-STATE.BIN) + [40 files](v2/SA-STATE.TXT) from your own SA-STATE ZIP via DeckData |
| [Buckshot Roulette 3D](../BR3D-ADV/) | [RAM image](v2/BRM-RAM.BIN) + [11 files](v2/BRM-RAM.TXT) via DeckData, including effects and a first-use save. Music tracks are not transferred. |

With saved Wi-Fi, DeckDuo checks for higher revisions at boot and on store refresh.
Only recognised official versions update automatically. **Verify** repairs missing
or damaged content. **Local** means an unknown or newer binary was preserved.
The installer checks SHA-256 on the SD copy before replacing files. Existing saves
are skipped. Community packages show the fork owner and require manual installation.
[Publish a game from a fork](COMMUNITY.md).

## Установка

В новой сборке DeckDuo настрой Wi-Fi и открой **Game Store**. Выбери игру
клавишами **W/S**, нажми **Enter**, проверь имя и размер файла. Ещё одно
нажатие **Enter** установит RAM-приложение в `/Firmware` и файлы игры в `/Games`.
Для запуска вернись
в **BinDeck**. В отдельном `BD-EN.bin` магазина нет.

В карточке игры **A/D** переключают скриншоты, **Пробел** открывает кадр
на весь экран, **Backspace** возвращает назад. Логотипы и снимки трёх игр
включены в сборку DeckDuo. Для новых игр без иллюстраций есть стандартный значок.

**Signal Grid** работает на пустой карте. Зажги все 25 клеток. **WASD** —
перемещение, **Enter** переключает клетку и её соседей по вертикали и горизонтали,
**R** начинает поле заново, **Backspace** перезапускает устройство.

При запуске с сохранённой сетью, открытии магазина и по **R** DeckDuo проверяет
версии. Автоматически обновляются программы из основного каталога, если на карте
распознана предыдущая сборка. **Verify** проверяет и восстанавливает файлы.
**Local** — на карте другая версия, замена заблокирована. В разделе **Community**
виден автор форка. Установка и обновление таких игр выполняются вручную.
[Как добавить игру через форк](COMMUNITY.md).

## DeckData · локальная библиотека / local library

Для SA-STATE и BRM нужны архивы своей копии игр. На ПК с Windows и Python 3.11+
скачай репозиторий и положи `SA-STATE-BinDeck.zip` и/или `BRM-Cardputer-ADV.zip`
рядом с [DeckData.py](DeckData.py). ПК и Cardputer должны быть в одной домашней
сети. При первой привязке укажи букву карты вместо `E:/`:

```shell
python store/DeckData.py --pair E:/
```

После привязки безопасно извлеки карту и оставь окно открытым на время загрузки.
В дальнейшем запускай `python store/DeckData.py`. Если адрес ПК сменился,
повтори привязку. Токен в `/DECKSHOP/LOCAL.TXT` предназначен только для своей карты.
Передача по локальной сети использует HTTP, TCP 43821. Состав и контрольные суммы
файлов берутся с GitHub по HTTPS. Личные сохранения и музыкальные треки не раздаются.
При обрыве повтори установку — загрузка из DeckData продолжится с места остановки.

On Windows with Python 3.11+, place your matching ZIPs beside `DeckData.py`.
Run the command above with your microSD drive letter, eject the card and keep
the helper running on the same trusted LAN. Run without `--pair` on subsequent
starts. The endpoint serves only listed files from those ZIPs over local HTTP.
Re-pair if the PC's address changes. Keep `LOCAL.TXT` private.

## Catalogue format

`DECK2`, then `STEM|TITLE|REV|BYTES|SHA256|FOLDER|DATA_BYTES|MANIFEST_SHA256|PREVIOUS_SHA256|SOURCE`.
Each `v2/STEM.TXT` contains `FILE.EXT|BYTES|SHA256|MODE` per line.
`G` = GitHub, `L` = local ZIP, `S` = factory save only if absent.
Forks support `G` only. No pack uses `-|0|-` for the folder, size and digest.
[DECK1](catalog.txt) is retained for earlier clients.
