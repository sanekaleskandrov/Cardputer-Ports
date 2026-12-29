# Cardputer ADV · Порты для BinDeck

[English](README.md) · **Русский** · [Магазин игр](store/)

Коллекция проектов для **M5Stack Cardputer ADV / ESP32-S3**. Игры запускаются
из оперативной памяти и читают большие файлы с microSD в формате FAT32.
У каждой игры свой движок, конвертер данных и порядок сборки.

## Галерея игр

Нажми на название или скриншот, чтобы открыть страницу игры.

| [FR Legends · V7](FRL-ADV-V7/FRL-ADV/) | [Wheelie Challenge](Wheelie-ADV/) |
|:---:|:---:|
| [![Главное меню FR Legends](FRL-ADV-V7/FRL-ADV/device/home.png)](FRL-ADV-V7/FRL-ADV/) | [![Езда на заднем колесе](Wheelie-ADV/wheelie.png)](Wheelie-ADV/) |
| `FRL-RAM.bin` · Cardputer · [Тесты](FRL-ADV-V7/FRL-ADV/TESTS.md) | `WC-RAM.bin` · Cardputer · [Физика](Wheelie-ADV/main/physics.h) |
| **[Geometry Dash](GD-ADV-project/)** | **[Buckshot Roulette · BRM](BR3D-ADV/)** |
| [![Полёт между шипами](GD-ADV-project/screens/ship.png)](GD-ADV-project/) | [![Трёхмерный стол с предметами](BR3D-ADV/screens/full.png)](BR3D-ADV/) |
| `GD-RAM.bin` · ПК · [Подготовка RAM-версии](GD-ADV-project/BinDeck/gd/prepare.py) | `BRM-RAM.bin` · ПК · [Галерея](BR3D-ADV/) |
| **[GTA San Andreas · SA-STATE](SA-State/)** | **[Vice City · reVC-ADV](https://github.com/sanekaleskandrov/reVC-ADV)** |
| [![Поездка на BMX к дому CJ](SA-State/screens/bmx.png)](SA-State/) | [![Поездка по Вашингтон-Бич](screens/vice-city.png)](https://github.com/sanekaleskandrov/reVC-ADV) |
| `SA-STATE.bin` · ПК · [Галерея](SA-State/) | `VC3D.bin` · Cardputer · [Отдельный форк](https://github.com/sanekaleskandrov/reVC-ADV/tree/cardputer-adv/Cardputer) |

## Магазин игр

В [каталоге DeckDuo](store/) доступны Signal Grid, SA-STATE и BRM.
Магазин автоматически обновляет известные официальные сборки и скачивает
файлы вместе с приложением. Для SA-STATE и BRM данные берутся из твоих
архивов через DeckData. [Как добавить игру через форк](store/COMMUNITY.md).
Предыдущие версии:
[Buckshot Roulette](BR-ADV/) и [демо Grove Street](SA-ADV/).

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
