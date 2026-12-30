# Granny · ADV 0.1.1

Пять дней, чтобы сбежать из дома через дверь, на машине или по тоннелю. Начни с «Практики», чтобы изучить дом без погони. **Tab** покажет направление к следующей цели и переключит маршрут побега.

![Встреча в коридоре](1.png)

**DeckDuo:** подключись к Wi-Fi, нажми **4 → R**, выбери Granny с помощью **W/S** и нажми **Enter** дважды. Оставь на microSD FAT32 не менее 220 МиБ свободного места. После установки запускай игру с главного экрана без сети.

Магазин устанавливает `GRANNY.BIN` и ресурсы в `/Games/GRANNY/`. Игра читает мир из `W00.BIN`–`W14.BIN` прямо с карты. Сохранение остаётся по старому пути `/Games/GRN/STATE.SAV`. При первом запуске игра создаст его, если файла нет. Для записи нужен кластер FAT32 от 1024 байт.

| Клавиши / Keys | Действие | Action |
|---|---|---|
| W/S, A/D | Идти, поворачиваться | Walk, turn |
| Q/G, I/K, V | Шаг вбок, наклон, выровнять взгляд | Strafe, tilt, centre view |
| E / Enter | Взять, применить, спрятаться | Pick up, use, hide |
| F, C | Бросить, присесть | Drop, crouch |
| Space, R | Выстрел, перезарядка | Shoot, reload |
| Tab | Подсказка, смена маршрута | Hint, switch escape route |
| P, Backspace | Запись, пауза | Save, pause |

**English:** Connect to Wi-Fi, press **4 → R**, select Granny with **W/S** and press **Enter** twice. Allow 220 MiB on FAT32 microSD. Launch offline from Home. The game reuses `/Games/GRN/STATE.SAV` and creates it only if missing. Saving requires clusters of at least 1 KiB.
