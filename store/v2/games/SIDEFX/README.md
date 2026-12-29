# Side Effects 2.0 · Cardputer ADV

Пошаговая 3D-дуэль с ботом. Следи за запасом жизней и щита, оценивай состав
раздачи и выбирай момент для применения предметов. В игре 15 предметов,
14 открываемых модификаторов, четыре локации и интерфейс на русском и английском.

![Стол / Table](1.png)

**Установка в DeckDuo beta 6 и новее:** подключись к Wi-Fi, нажми **4 → R**,
найди **Side Effects** через **W/S** и дважды нажми **Enter**.
Запускай с главного экрана. **Tab** в меню показывает правила.

| Клавиши / Keys | Действие | Action |
|---|---|---|
| W/S | Меню, стол и инвентарь | Menu, table and inventory |
| A/D | Выбор предмета или таблетки | Select item or pill |
| Enter / Space | Подтвердить, пропустить анимацию | Confirm, skip animation |
| Q | Посмотреть на соперника или стол | Look at opponent or table |
| Tab | Правила, модификаторы или состав раздачи | Rules, modifiers or batch details |
| P / V | Язык / звук | Language / sound |
| Backspace | Назад или пауза | Back or pause |
| Backspace + R | Перезагрузка в оболочку | Restart to launcher |

Профиль `/Games/SFX/STATE.SAV` хранит результаты завершённых дуэлей,
модификаторы и настройки. Игра создаёт его только при отсутствии. Текущая
партия при выходе заканчивается. Магазин устанавливает звуковые эффекты и
фоновые шумы. Если уже есть полный локальный `/Games/SFX/AUDIO.BIN` от версии
2.0, игра использует его автоматически. Оставь папку `SFX` на месте.

## English

A turn-based 3D duel against a bot. Manage hearts and resistance, watch the
batch odds and time your items. Includes 15 items, 14 unlockable modifiers,
four locations and English/Russian menus.

Connect to Wi-Fi on DeckDuo beta 6 or later. Press **4 → R**, select **Side
Effects** with **W/S**, then press **Enter** twice. Launch from the home screen.
The game creates `/Games/SFX/STATE.SAV` only when missing. Completed results,
modifiers and settings persist; leaving ends the current duel. Keep your `SFX`
folder. Effects and ambience are included. An existing full local `AUDIO.BIN`
from the 2.0 port takes precedence.

### Установка вручную / Manual installation

| Файл / File | FAT32 microSD |
|---|---|
| [game.bin](game.bin) | `/Firmware/SIDEFX.BIN` |
| Все 7 файлов из [data](data/) / All 7 files | `/Games/SIDEFX/` |

![Выбор предметов / Item selection](2.png)
![Соперник / Opponent](3.png)

Desktop captures. The store build uses [FatFs R0.15](https://elm-chan.org/fsw/ff/)
© 2022 ChaN to create the profile on first launch.
