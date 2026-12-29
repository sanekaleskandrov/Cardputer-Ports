# FRL-ADV V7 и FRL Local 1.2

[English](README.md) · **Русский**

Заметки к локальной сборке. Готовые архивы данных в GitHub не входят.

| Главное меню | Дрифт |
|:---:|:---:|
| ![Главное меню FR Legends на Cardputer ADV](FRL-ADV/device/home.png) | ![Silvia S13 в повороте](FRL-ADV/device/steer.png) |

[Скриншоты с Cardputer ADV и управление](FRL-ADV/README.ru.md) · [Сравнение текстур на ПК](FRL-ADV/Textures.png)

* **Cardputer ADV:** скопируй папку `FRL-ADV/Firmware` в корень microSD FAT32. Открой в BinDeck `RAM FRL-RAM.bin`. Готовый комплект также есть в `FRL-ADV-BinDeck.zip`.
* **Android:** установи `FRL-Local/FRL-Local.apk` или его XAPK. На ПК открой `FRL-Local/FRL-Local.html` в Chrome или Edge.
* **Исходники:** `FRL-ADV/game.c`, заголовки и скрипты экспорта рядом, `FRL-ADV/phone` для Android и WebAssembly. В `FRL-ADV/wifi` лежит экспериментальный проект ESP-IDF, на плате он не проверялся. Во flash его не устанавливай.
* Управление и результаты тестов: `FRL-ADV/README.md`, `FRL-ADV/TESTS.md` и `FRL-Local/README.md`. `BinDeck` и `reVC-ADV` содержат только нужные вспомогательные файлы.

## Проверка движка на ПК без исходного XAPK

Из корня распакованного архива в PowerShell с Zig в PATH:

```powershell
mkdir check
Copy-Item FRL-ADV/Firmware/FRL217.PAK check/
zig cc -DHOST -O2 -std=gnu11 -fno-strict-aliasing -Igenerated FRL-ADV/game.c -o check/test.exe
Set-Location check
./test.exe
```

Это автоматические тесты с записью кадров RGB565. Для игры на ПК открывай HTML.

## Пересборка

Скрипты сборки рассчитаны на подготовленную среду Windows. Установочные пакеты SDK, компиляторы и закрытый ключ Android в архив не входят. Пути к инструментам указаны в `build.py` и `phone/build_phone.py`. Для повторного использования ресурсов скопируй `generated/*` и `FRL-ADV/Firmware/FRL217.PAK` в `%TEMP%/opencode/frl-build/`, затем запусти `python build.py --reuse` из `FRL-ADV`. Нужны Python с NumPy и Pillow, Zig, ESP-IDF, Xtensa GCC, esptool и `vc-copy-ram/build/compile_commands.json` из сборки `reVC-ADV/sd-transfer/build.ps1`.

Для нового экспорта положи свой `com.fengiiley.frlegends_217.xapk` в «Загрузки» и запусти `python build.py` без `--reuse`. Потребуются также UnityPy, pyaxmlparser, SciPy и fast-simplification. Исходный XAPK в архив не включён. Для Android нужны JDK 17 и Android SDK 34. На новом компьютере `phone/build_phone.py` создаёт собственный ключ, поэтому подпись новой сборки будет другой.

Скрипты аппаратных тестов зависят от локальных утилит и COM7. В архивной копии `device.py` серийный номер платы для проверки берётся из переменной `FRL_BOARD_ID`. Для обычного запуска эти тесты не нужны.
