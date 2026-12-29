# GoldDeck · Cardputer ADV

[Half-Life](../v2/games/HALFLIFE/) · [Counter-Strike 1.6](../v2/games/CS16/) · [English](#english)

Магазин DeckDuo beta 6 загружает приложение и карточку игры. Для первой установки нужны также карты, модели, звуки и интерфейс из локальной копии Steam. Конвертер работает на Windows с Python 3.11+. Папка `HL_ROOT` должна содержать `valve`, для CS также `cstrike`.

1. Скопируй эту папку на ПК. Открой в ней PowerShell, укажи свой путь и выполни команды для нужной игры:

```powershell
python -m pip install numpy scipy Pillow fast-simplification ziglang==0.14.1
$env:HL_ROOT = 'D:\Steam\steamapps\common\Half-Life'
python studio.py HL1
python studio.py CS1
```

2. После `Ready` скопируй из `BinDeck/Games` нужную папку **целиком** в `/Games` на microSD FAT32: `HL1` (61 карта) или `CS1` (25 карт). Для первого запуска нужен `state.sav`. При обновлении пропусти его замену.
3. В DeckDuo нажми **4 → R**, выбери игру и дважды нажми **Enter**. Для установки с ПК можно вместо этого скопировать `game.bin` из соответствующей папки каталога в `/Firmware` под именем `HALFLIFE.BIN` или `CS16.BIN`. Ошибка `CHECK GAMES HL1` или `CHECK GAMES CS1` означает, что игра не нашла данные.

**WASD** — движение, **IJKL** — обзор, **Пробел** — огонь, **R** — перезарядка, **Backspace** — пауза. **P** в меню меняет язык. Это адаптации для Cardputer с упрощённой геометрией и логикой.

## English

DeckDuo beta 6 downloads the app and artwork. On Windows with Python 3.11+, copy this directory to your PC and run the PowerShell commands above for the desired game. Set `HL_ROOT` to the Steam folder containing `valve` and, for CS, `cstrike`.

After `Ready`, copy `BinDeck/Games/HL1` or `BinDeck/Games/CS1` into `/Games` on FAT32 microSD. Include `state.sav` on first install; keep the existing save on updates. Press **4 → R**, select your game and press **Enter** twice. Alternatively, copy the corresponding `game.bin` to `/Firmware/HALFLIFE.BIN` or `/Firmware/CS16.BIN`. A `CHECK GAMES` error means the data directory is missing or empty.

**WASD** moves, **IJKL** looks, **Space** fires, **R** reloads, **Backspace** pauses. **P** switches languages in the menu. Both adaptations simplify geometry and gameplay for Cardputer.
