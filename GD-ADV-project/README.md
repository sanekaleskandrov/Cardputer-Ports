# Geometry Dash · Cardputer ADV

**English** · [Русский](README.ru.md) · [All games](../)

In [DeckDuo](../store/) press **4**, select Geometry Dash and press **Enter** twice.
The store installs `GD-RAM.BIN` in `/Firmware`, plus `ICONS.DAT`, `RAMDATA.DAT`
and missing `00.PCM`…`10.PCM` tracks in `/GDADV`. It preserves profiles, levels
and tracks already on the card. Press **1**, select the game and press **Enter**
to launch. The current firmware has no integrated level installer.

## Archived desktop prototype: level search

Press **2** on the home screen. **I** opens Saved; press **I** again to search.
Enter an ID or use **Enter** to type a name. **F** opens filters. Use **W/S**
to choose a result, **A/D** to change pages, **Enter** to download or play,
and **Backspace** to cancel. Saved levels work offline. Modern level features
are only partially supported.

| Name search | Results |
|---|---|
| ![Search](screens/name.png) | ![Results](screens/results.png) |
| ![Saved](screens/added.png) | ![Playing a downloaded level](screens/newplay.png) |

[News](screens/news.png) · [Russian search](screens/search-ru.png)

## Original RAM project

Use your matching local assets with `GD-ADV/tools` and
`python BinDeck/gd/prepare.py ESP-IDF/GD-RAM release`. Build the resulting
RAM target with ESP-IDF 5.5.4. Keep `GD-RAM.bin`, `/GDADV/ICONS.DAT` and
`/GDADV/RAMDATA.DAT` from the same conversion. Preserve `SAVE*.BIN` and
`LV*.GDL` on the card. Launch `/Firmware/GD-RAM.bin` in BinDeck.

**Space/G0** jumps, **Enter** selects or pauses, **P** starts practice, **R**
retries, **G** opens the garage and **O** opens settings.

| Level selection | Jump |
|---|---|
| ![Level](screens/levels.png) | ![Jump](screens/cube.png) |
| ![Ship](screens/ship.png) | ![Portals](screens/wave.png) |
