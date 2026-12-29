# Wheelie Challenge 1.69 · M5Stack Cardputer ADV

**English** · [Русский](README.ru.md) · [All games](../)

In [DeckDuo beta 4](../store/) press **4**, select Wheelie Challenge and press
**Enter** twice. The store installs the RAM image and `WC169.PAK` together.

Offline motorcycle physics for ESP32-S3. Use your own matching APK with
`tools/pack.py` to prepare `main/assets.h` and `WC169.PAK`. Run `build.ps1`
with ESP-IDF 5.5.4 and Xtensa tools. Place `WC-RAM.bin` and `WC169.PAK` in
`/Firmware/` on FAT32 microSD and start the RAM image in BinDeck. Keep the
alternating profiles `/WHEELIE/WC0.SAV` and `/WHEELIE/WC1.SAV`.

Select a track with **WASD**, **Tab** and **Enter**. In the garage choose a
bike with **A/D**. Press **F** before accelerating to switch between Race and
Freeplay. Hold **W** for throttle and **Space** to lift the front wheel.
**A/D** leans back or forward, **S** brakes, **J** jumps and **R** resets.
Use **B** in the garage and **Tab** three times for suspension settings.

## Captured on Cardputer ADV

![Tracks, garage, paint, riding and stunts](Preview.png)

[Wheelie close-up](wheelie.png) · [Physics](main/physics.h)
