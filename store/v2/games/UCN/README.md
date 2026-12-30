# Ultimate Custom Night · ADV 0.1.0

Собери свою смену из 50 персонажей или выбери одно из 16 испытаний. Для первой игры выбери Фредди, несколько раз нажми **G** и подтверди **Enter**. Следи за камерой 01 и закрой левую дверь, когда он подойдёт. Ночь длится 4 минуты 30 секунд.

![Выбор персонажей / Character grid](1.png)

**Установка в DeckDuo:** подключись к Wi-Fi, нажми **4 → R**, выбери Ultimate Custom Night через **W/S** и дважды нажми **Enter**. Оставь на microSD FAT32 не менее 130 МиБ. После установки игра работает без сети.

`UCN.BIN` читает `ART0.BIN`, `ART1.BIN`, `AUDIO.BIN` и `SUBS.BIN` прямо из `/Games/UCN/`. Объединять части графики не нужно. Игра создаёт `STATE.SAV`, только если его нет. Прежние рекорды, настройки, испытания и открытые эпизоды остаются в этом файле. Для записи нужен кластер FAT32 от 1024 байт.

| Клавиши / Keys | Действие | Action |
|---|---|---|
| WASD, Q / G | Выбор персонажа, сложность | Select character, adjust AI |
| E, Enter | Досье, старт | Character info, start |
| Tab | Боковое меню / монитор | Side menu / monitor |
| A / D, W / S | Двери и шахты | Doors and vents |
| X, Z | Маска, удерживать фонарь | Mask, hold flashlight |
| F, R | Вентилятор, сброс вентиляции | Fan, reset ventilation |
| Q / G, A / D | Система монитора, камера | Monitor system, camera |
| Backspace | Пауза, назад | Pause, back |

**English:** Connect to Wi-Fi, press **4 → R**, select Ultimate Custom Night with **W/S** and press **Enter** twice. Allow 130 MiB on FAT32 microSD. Launch offline from Home. The game reuses `/Games/UCN/STATE.SAV`. Saving requires clusters of at least 1 KiB. Press **R** on the grid to change the language.
