# Cardputer ADV · Порты для BinDeck

[English](README.md) · **Русский** · [Магазин игр](store/README.ru.md) · [Исходники портов](ports/) · [Скачать RAM BIN](https://github.com/sanekaleskandrov/Cardputer-Ports/releases/tag/v0.2.0)

Коллекция проектов для **M5Stack Cardputer ADV / ESP32-S3**. Игры запускаются
из оперативной памяти и читают большие файлы с microSD в формате FAT32.
У каждой игры свой движок, конвертер данных и порядок сборки.

[Игры с ПК через Remote Play](https://github.com/sanekaleskandrov/BinDeck/blob/main/RemotePlay/README.ru.md) · [Как установить игры и текстуры](store/README.ru.md)

## Прошивка DeckDuo для M5Stack Cardputer ADV

| Главное меню · Pizzeria Simulator | Приложения · 2 |
|---|---|
| [![Pizzeria Simulator в меню DeckDuo](store/screens/ffps-home.png)](store/v2/games/FFPS/) | [![Telegram с тестовыми сообщениями](store/v2/apps/screens/telegram.png)](store/v2/apps/) |
| **Магазин игр** | **Remote Play** |
| [![Каталог магазина](store/screens/store-ru.png)](store/README.ru.md) | [![Подключение к ПК](screens/deckduo/remote-ru.png)](https://sanekaleskandrov.github.io/ru/remote-play/) |

Рендеры на ПК. [Канал DeckDuo 0.2.0 beta 18](store/v2/apps/) · [Вкладка «ПК»](screens/deckduo/remote-home.png) · [Галерея скриншотов](https://sanekaleskandrov.github.io/ru/screenshots/)

## Галерея игр

Нажми на название или скриншот, чтобы открыть страницу игры.

| [FR Legends · V7](FRL-ADV-V7/FRL-ADV/README.ru.md) | [Wheelie Challenge](Wheelie-ADV/README.ru.md) |
|:---:|:---:|
| [![Главное меню FR Legends](FRL-ADV-V7/FRL-ADV/device/home.png)](FRL-ADV-V7/FRL-ADV/README.ru.md) | [![Езда на заднем колесе](Wheelie-ADV/wheelie.png)](Wheelie-ADV/README.ru.md) |
| `FRL-RAM.bin` · Cardputer · [Тесты](FRL-ADV-V7/FRL-ADV/TESTS.md) | `WC-RAM.bin` · Cardputer · [Физика](Wheelie-ADV/main/physics.h) |
| **[Geometry Dash](GD-ADV-project/README.ru.md)** | **[Buckshot Roulette · BRM](BR3D-ADV/README.ru.md)** |
| [![Полёт между шипами](GD-ADV-project/screens/ship.png)](GD-ADV-project/README.ru.md) | [![Трёхмерный стол с предметами](BR3D-ADV/screens/full.png)](BR3D-ADV/README.ru.md) |
| `GD-RAM.bin` · ПК · [Подготовка RAM-версии](GD-ADV-project/BinDeck/gd/prepare.py) | `BRM-RAM.bin` · ПК · [Галерея](BR3D-ADV/README.ru.md) |
| **[GTA San Andreas · SA-STATE](SA-State/README.ru.md)** | **[GTA Vice City · VC3D](https://github.com/sanekaleskandrov/Vice-City-Cardputer-ADV/blob/main/README.ru.md)** |
| [![OG Loc — погоня за Фредди на PCJ-600](SA-State/screens/freddy.png)](SA-State/README.ru.md) | [![Патрульная машина на перекрёстке](screens/vice-city.png)](https://github.com/sanekaleskandrov/Vice-City-Cardputer-ADV/blob/main/README.ru.md) |
| `SA-STATE.bin` · ПК · [Галерея](SA-State/README.ru.md) | `VC3D.bin` · Cardputer · [Проект и установка](https://github.com/sanekaleskandrov/Vice-City-Cardputer-ADV/blob/main/README.ru.md) |

## Магазин игр

В [актуальном каталоге](store/v2/live/catalog-data.txt) 23 игры. Среди новых:
[Pizzeria Simulator](store/v2/games/FFPS/), [The Long Drive](store/v2/games/LONGDRIV/),
[Terraria](store/v2/games/TERRARIA/) и [Stardew Valley](store/v2/games/STARDEW/).
Нажми **4 → R**, выбери игру клавишами **W/S** и дважды нажми **Enter**.
Магазин скачивает ресурсы и автоматически обновляет распознанные сборки.
[Установка и скриншоты](store/README.ru.md) · [Добавить игру через форк](store/COMMUNITY.ru.md).
Предыдущие версии:
[Buckshot Roulette](BR-ADV/README.ru.md) и [демо Grove Street](SA-ADV/README.ru.md).

## Что собирать

В репозитории опубликованы исходники портов. В инструкциях к проектам могут
упоминаться локальные образы, наборы данных и сгенерированные заголовки,
которые не входят в репозиторий. Перед запуском скриптов проверь пути и
версии инструментов: часть скриптов использует временные папки Windows.

- **BR и SA:** оставь исходные папки `BR-ADV` и `SA-ADV` рядом.
  `BR-ADV/build.py` использует `SA-ADV/board`. Сначала подготовь ресурсы
  конвертерами Python. Для проверки на ПК выполни `python build.py --host`
  в папке соответствующего проекта.
- **FR Legends:** сохрани соседние папки `BinDeck` и `reVC-ADV`.
  Перед запуском `FRL-ADV/build.py` подготовь ресурсы. Здесь представлена
  версия для Cardputer, без экспериментального приложения для телефона.
- **Geometry Dash:** создай `main/generated` конвертерами из `GD-ADV/tools`
  и подготовь RAM-сборку с помощью `BinDeck/gd`. Раскладка памяти базовой
  версии отличается от варианта для запуска из RAM.
- **Wheelie Challenge:** после извлечения ресурсов `tools/pack.py` создаёт
  `main/assets.h` и файл данных. Для тестов на ПК используй `tools/host.py`.

## Запуск и разработка

Через [BinDeck](https://github.com/sanekaleskandrov/BinDeck/blob/main/README.ru.md)
запускай из `/Firmware` файлы `.bin` с пометкой **RAM**. Скопируй ресурсы
по путям из инструкции к порту. Сохрани имеющиеся файлы прогресса.
RAM-образы не предназначены для прошивки во внутреннюю память.

[Инструкция на русском](https://github.com/sanekaleskandrov/BinDeck/blob/main/PORTING.ru.md)
· [English tutorial](https://github.com/sanekaleskandrov/BinDeck/blob/main/PORTING.md)
· [Навыки для агентов](https://github.com/sanekaleskandrov/BinDeck/tree/main/.opencode/skills)

Пять исходных проектов поступили без истории Git. Названия указывают, для
каких игр сделаны независимые адаптации.
