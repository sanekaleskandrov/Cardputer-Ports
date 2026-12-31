# DeckDuo · Магазин игр для M5Stack Cardputer ADV

[English](README.md) · **Русский** · [Все проекты](../README.ru.md) · [Добавить игру](COMMUNITY.ru.md)

**Одна установка для программы и ресурсов.** Магазин получает образ и список
файлов с GitHub, загружает текстуры, модели и эффекты, проверяет их на карте
и только потом ставит игру. Новые игры, значки, фоны и скриншоты
появляются без обновления прошивки.
[Как добавить игру в репозиторий](LIVE.ru.md) · [Каталог](v2/live/catalog-data.txt) ·
[Исходники портов](../ports/) · [Скачать RAM BIN](https://github.com/sanekaleskandrov/Cardputer-Ports/releases/tag/v0.2.0)

| Каталог · 23 игры | Pizzeria Simulator |
|---|---|
| ![Актуальный каталог](screens/store-ru.png) | [![Карточка Pizzeria Simulator](screens/ffps-store.png)](v2/games/FFPS/) |
| **Vice City** | **Загрузка ресурсов** |
| [![Все файлы VC3D](screens/vice.png)](https://github.com/sanekaleskandrov/Vice-City-Cardputer-ADV/blob/main/README.ru.md) | ![Скорость и оставшееся время автообновления](screens/update-progress.png) |

Кадры тестовой сборки DeckDuo на ПК. Нужна версия с кнопкой **4** и карта
microSD FAT32. Отдельная программа `BD-EN.bin` работает без магазина.

## Недавние игры

| [Pizzeria Simulator](v2/games/FFPS/) | [The Long Drive](v2/games/LONGDRIV/) | [Terraria](v2/games/TERRARIA/) |
|---|---|---|
| [![План пиццерии](v2/games/FFPS/1.png)](v2/games/FFPS/) | [![Поездка по пустыне](v2/games/LONGDRIV/1.png)](v2/games/LONGDRIV/) | [![Строительство домика](v2/games/TERRARIA/2.png)](v2/games/TERRARIA/) |
| **[Stardew Valley](v2/games/STARDEW/)** | **[Plants vs. Zombies](v2/games/PVZ/)** | **[Granny](v2/games/GRANNY/)** |
| [![Весенний урожай](v2/games/STARDEW/1.png)](v2/games/STARDEW/) | [![Оборона лужайки](v2/games/PVZ/1.png)](v2/games/PVZ/) | [![Встреча в коридоре](v2/games/GRANNY/1.png)](v2/games/GRANNY/) |
| **[Five Nights at Freddy’s](v2/games/FNAF/)** | **[FNAF 3](v2/games/FNAF3/)** | **[Ultimate Custom Night](v2/games/UCN/)** |
| [![Камера сцены](v2/games/FNAF/1.png)](v2/games/FNAF/) | [![Шахта вентиляции](v2/games/FNAF3/2.png)](v2/games/FNAF3/) | [![Выбор персонажей](v2/games/UCN/1.png)](v2/games/UCN/) |

[Главное меню, карточки игр и геймплей](https://sanekaleskandrov.github.io/ru/screenshots/#game-ffps)

## Установка без ПК

[Drunken Goddess Reflux 0.3.1](v2/games/PUKEY/) — карточные дуэли и исследование трёхмерного бара. Магазин устанавливает все ресурсы версии ADV без перекодирования. Для [официальных портов](LIVE.ru.md) доступно до 2 ГБ ресурсов на игру.

[Side Effects 2.0](v2/games/SIDEFX/) — пошаговая 3D-дуэль с ботом. Модели, комнаты, текстуры и эффекты устанавливаются вместе с игрой. Профиль в `/Games/SFX/STATE.SAV` сохраняется.

[Does Not Commute](v2/games/COMMUTE/) — 125 поездок в восьми районах. Магазин устанавливает модели, карты и звуковые эффекты. При обновлении сохраняются `TRIPS.SAV` и локальный `RADIO.PCM`.

[Minecraft PE 3.0](v2/games/MCPE/) устанавливается с графикой и звуковыми эффектами на beta 6 и новее. Три мира хранятся отдельно в `/Games/MC` и сохраняются при обновлении.

Начиная с [DeckDuo 0.2.0 beta 7](https://github.com/sanekaleskandrov/BinDeck/releases/tag/v0.2.0-beta.7), магазин по Wi-Fi устанавливает [Half-Life](v2/games/HALFLIFE/) и [Counter-Strike 1.6](v2/games/CS16/) вместе с картами и остальными ресурсами. Существующий `state.sav` сохраняется. На beta 6 доступна [локальная подготовка данных](GoldDeck/).

1. Подключи Cardputer к Wi-Fi, нажми **4**. В списке **A** выбирает GitHub,
   **D** разрешает DeckData до перезагрузки. На старте выбран GitHub.
2. Выбери игру через **W/S**, нажми **Enter** для просмотра, затем ещё раз
   для установки. **A/D** в карточке листают кадры, **Пробел** увеличивает кадр.
3. Вернись в главное меню, выбери игру клавишами **W/S** и нажми **Enter**.

В режиме GitHub запросов к ПК нет. Приложения и список файлов идут из каталога.
Магазин сверяет данные на microSD. Если их не хватает и личный источник
не настроен, он проверяет [общий список источников](v2/sources.txt) на GitHub.
Для общедоступных комплектов не нужен аккаунт: данные SA-STATE, VC3D, BRM-RAM
и музыка Geometry Dash скачиваются из общего зеркала `sanekaleskandrov/Cardputer-Ports-Data`. Знак `-`
означает, что публичного комплекта нет; тогда нужны свои данные на карте или
в [своём репозитории](GITHUB.ru.md). Если источника нет, магазин покажет
имя нужного файла. Пустое сохранение создаётся на карте только при его
отсутствии. Игра появится в меню после проверки всего комплекта.
Загрузить свои файлы в репозиторий GitHub одним коммитом помогает
`store/mirror.py` (`prepare`, `upload`, `check`, `config`) — порядок команд
в [инструкции](GITHUB.ru.md#загрузить-свои-файлы-на-github).

## Данные игр и необязательный режим DeckData

| Игра | Ресурсы | Что положить рядом с DeckData.py |
|---|---|---|
| [Signal Grid](grid.c) | [32 поля](v2/GRID/BOARDS.DAT) | Всё скачивается с GitHub |
| [GTA San Andreas](../SA-State/README.ru.md) | [40 файлов](v2/SA-STATE.TXT) · 1 013 МиБ | `SA-STATE-BinDeck.zip` |
| [GTA Vice City](https://github.com/sanekaleskandrov/Vice-City-Cardputer-ADV/blob/main/README.ru.md) | [41 файл](v2/VC3D.TXT) · 414 МиБ | `reVC-ADV-BinDeck.zip` и `VC3D-BinDeck-Update.zip` |
| [Buckshot Roulette 3D](../BR3D-ADV/README.ru.md) | [11 файлов](v2/BRM-RAM.TXT) · 16 МиБ | `BRM-Cardputer-ADV.zip` |
| [Wheelie Challenge](screens/store-wc.png) | [`/Firmware/WC169.PAK`](v2/WC-RAM.TXT) | ПК не нужен |
| [POSTAL Plus](screens/store-postal-ru.png) | [Данные `/Games/P1`](v2/POSTAL.TXT) · 25 МБ | ПК не нужен |
| [Half-Life](v2/games/HALFLIFE/) | `/Games/HL1` · 61 карта | GitHub · около 179 МиБ |
| [Counter-Strike 1.6](v2/games/CS16/) | `/Games/CS1` · 25 карт | GitHub · около 205 МиБ |
| [FR Legends](screens/store-frl.png) | [`/Firmware/FRL217.PAK`](v2/FRL-RAM.TXT) | ПК не нужен |
| [Geometry Dash](screens/store-gd.png) | [`ICONS.DAT` и `RAMDATA.DAT`](v2/GD-RAM.TXT), [треки `00.PCM`…`10.PCM`](v2/GD-EXT.TXT) в `/GDADV` | ПК не нужен |

Магазин не меняет профили и уровни Geometry Dash. Текстуры `ICONS.DAT` и
`RAMDATA.DAT` ставятся в `/GDADV`; отсутствующие треки `00.PCM`…`10.PCM`
докачиваются с GitHub, а уже лежащие на карте файлы треков не перезаписываются.
Игра запускается и без отдельных треков. Сохранения Wheelie Challenge в `/WHEELIE`
не входят в установочный комплект.

## POSTAL Plus

![Карточка POSTAL Plus](screens/store-postal-ru.png)

В beta 5 нажми **4 → W → Enter → Enter**. Для запуска выбери POSTAL Plus в меню.
Первый уровень: **New Game → POSTAL → Medium → Start**. **Enter** пропускает дневник,
**WASD** — движение, **X** — шаг, **Пробел** — огонь, **M** — карта, **P** — пауза.
[Прохождение Home за 53 секунды](https://sanekaleskandrov.github.io/ru/screenshots/#postal).

Магазин устанавливает `POSTAL.BIN` вместе с картами P1M3, графикой, репликами, эффектами
и музыкой: полный `SOUND.PCM` скачивается с GitHub вместе с игрой. Совместимые
локальные `SCRIPT.BIN` и `SOUND.PCM` сохраняются.
Два сектора `GAME.SAV` создаются на карте только при отсутствии файла.

## Передача с ПК вместо своего репозитория

1. Подключи ПК и Cardputer к одной домашней сети.
2. Скачай репозиторий на ПК с Windows и Python 3.11+. Положи свои ZIP из
   таблицы в `store/` без распаковки. Из корня проекта запусти
   `python store/DeckData.py`. Проверь количество найденных файлов.
3. Нажми **4**, затем **D** в списке, выбери игру клавишами **W/S**. **Enter** открывает
   карточку, **A/D** листают кадры, **Пробел** увеличивает кадр. Ещё раз
   нажми **Enter** для установки.
4. При первом запросе данных введи **на ПК** шесть цифр с Cardputer.
   Оставь окно DeckData открытым до завершения. Вручную копировать текстуры
   не нужно. Для следующих установок просто запускай тот же скрипт.
5. Вернись в меню клавишей **Backspace**, нажми **1**, выбери игру и нажми **Enter**.

## Обновление и восстановление

При загрузке с сохранённой сетью, открытии магазина и по **R** проверяются
версии и размеры данных. Если загрузка оборвалась, выбери источник в списке
и нажми **R**. Для полной сверки SHA-256 выбери **Проверить**.
Существующие сохранения пропускаются. Оставь место под временные файлы и
резервные копии. Неизвестные и более новые образы защищены от замены.
Игры из форков обновляются вручную.

Если адрес ПК изменился, запусти `python store/DeckData.py --wifi` и нажми **P**
в магазине. Проверь доступ в частной сети: UDP 43822 для привязки и TCP 43821
для загрузок по локальному HTTP. Привязка через карту: `python store/DeckData.py --pair E:/`
с нужной буквой диска. Храни `/DECKSHOP/LOCAL.TXT` в секрете. Личные сохранения
и музыкальные треки не передаются.

[Общий каталог](v2/index.txt) · [Дополнение для beta 4](v2/adv.txt) · [Дополнение для beta 5](v2/plus.txt) · [Игры из форков](v2/forks.txt) · [Как опубликовать игру](COMMUNITY.ru.md)
