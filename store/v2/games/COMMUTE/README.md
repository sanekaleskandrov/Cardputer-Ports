# Does Not Commute · Cardputer ADV

Довези машину до флага. В следующей поездке она снова выедет на дорогу и
повторит твои манёвры. Восемь районов, 125 поездок, истории водителей на
русском, игра на время и тренировка.

![Движение на кольце](1.png)

**Установка в DeckDuo beta 6 и новее:** подключись к Wi-Fi, нажми **4 → R**,
найди **Does Not Commute** через **W/S** и нажми **Enter** дважды.
Запусти игру с главного экрана. В меню радиоприёмника **A/D** меняют район,
**W/S** — режим, **Enter** открывает поездку или продолжает сохранённую игру.

| Клавиши / Keys | Действие | Action |
|---|---|---|
| A / D | Поворот | Steer |
| S | Тормоз | Brake |
| R | Перемотать поездку | Rewind trip |
| C | Сменить ракурс | Change camera |
| Tab | Общий повтор между поездками | Replay between trips |
| M | Звук | Toggle sound |
| P | Пауза, назад, выход из меню | Pause, back, exit from menu |

В режиме на время прогресс сохраняется после успешных поездок. Тренировка
не меняет контрольную точку. `TRIPS.SAV` создаётся при первом запуске,
только если его нет. При обновлении оставь прежний файл на месте.
Магазин устанавливает звуковые эффекты. Если на карте уже есть полный
`RADIO.PCM` от прежней версии порта, игра использует его для звука и музыки.

## English

Drive each vehicle to its flag while earlier drivers replay your routes.
Eight districts, 125 trips, timed and practice modes. The in-game text is in Russian.
Connect to Wi-Fi in DeckDuo beta 6 or later. Press **4 → R**, select **Does Not
Commute** with **W/S**, then press **Enter** twice. Launch from the home screen.
Use **A/D** to choose a district, **W/S** to change mode and **Enter** to start or resume.

Timed trips save automatically. Practice leaves your checkpoint intact.
The game creates `TRIPS.SAV` only when missing. Keep your existing save.
Sound effects are included. A full local `RADIO.PCM` from the previous port
is used automatically if present. The store does not replace either file.

### Установка вручную / Manual installation

| Файл / File | FAT32 microSD |
|---|---|
| [game.bin](game.bin) | `/Firmware/COMMUTE.BIN` |
| [DASH.BIN](data/DASH.BIN) | `/Games/COMMUTE/DASH.BIN` |
| [ROADS.BIN](data/ROADS.BIN) | `/Games/COMMUTE/ROADS.BIN` |
| [MESH.BIN](data/MESH.BIN) | `/Games/COMMUTE/MESH.BIN` |
| [RADIO.DAT](data/RADIO.DAT) | `/Games/COMMUTE/RADIO.DAT` |

![Night](2.png)
![Boat](3.png)

Desktop captures. The store build uses [FatFs R0.15](https://elm-chan.org/fsw/ff/)
© 2022 ChaN to create the save file on first launch.
