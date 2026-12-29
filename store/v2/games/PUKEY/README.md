# Drunken Goddess Reflux · ADV 0.3.1

Карточная дуэль с Фамм, исследование бара в 3D и испытание «99 поединков в аду». В этой версии есть русские и английские меню, 54 души, 10 трюков четырёх рангов и 11 концовок.

![Дуэль / Duel](1.png)

**В DeckDuo:** подключись к Wi-Fi, нажми **4 → R**, выбери игру с помощью **W/S** и нажми **Enter** дважды. Запускай с главного экрана. На карте microSD FAT32 оставь не менее 330 МиБ свободного места для первой установки. После установки можно играть без сети.

`PUKEY.BIN` — имя приложения. Ревизия магазина `31` соответствует версии **0.3.1** в главном меню. Все семь банков ресурсов исходного порта ADV сохранены побайтно. Видео и звук читаются из частей до 8 МиБ прямо с карты. Повторно собирать большие файлы не нужно.

Профиль `/Games/PGS/STATE.SAV` создаётся при первом запуске, если его нет. Старый профиль используется на месте. Не заменяй его пустым файлом из архива. Продолжение дуэли возвращает к её началу.

| Клавиши / Keys | Действие | Action |
|---|---|---|
| W/S, A/D | Выбор, движение и поворот | Select, move and turn |
| Enter / Space | Подтвердить, осмотреть, пропустить вступление | Confirm, inspect or skip intro |
| Tab | Правила, карты или список мест | Help, cards or locations |
| Q/E | Сменить цель при исследовании | Cycle exploration targets |
| R | Заменить раздачу или предложение | Reroll a deal or offer |
| P / V | Язык / звук | Language / sound |
| Backspace | Пауза или назад | Pause or back |
| Backspace + R | Перезагрузка в оболочку | Restart to launcher |

![Карты / Cards](2.png)

## English

Duel Femme, explore the bar in 3D or attempt 99 duels in Hell. Includes English and Russian menus. Connect DeckDuo to Wi-Fi, press **4 → R**, select the game with **W/S** and press **Enter** twice. Launch from Home. Allow 330 MiB free on a FAT32 microSD for the initial install.

Store revision `31` is ADV **0.3.1**. The seven original ADV banks are byte-identical after splitting. The game streams gallery and audio parts directly. It reuses `/Games/PGS/STATE.SAV` and creates it only when missing. Resuming a duel restarts that duel.

### Установка вручную / Manual installation

| Файл / File | microSD |
|---|---|
| [game.bin](game.bin) | `/Firmware/PUKEY.BIN` |
| Все 44 файла из [data/](data/) / All 44 files | `/Games/PUKEY/` |

![Исследование / Exploration](3.png)

Кадры с ПК / Desktop captures. Save creation uses [FatFs R0.15](https://elm-chan.org/fsw/ff/) © 2022 ChaN.
