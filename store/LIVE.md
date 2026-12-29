# Add a game without rebuilding DeckDuo

[Русский](LIVE.ru.md) · [Game folders](v2/games/) · [Build status](https://github.com/sanekaleskandrov/Cardputer-Ports/actions/workflows/live.yml)

Install **DeckDuo 0.2.0 beta 6** or later once. Commit a new folder to `main`, for example `store/v2/games/ORBIT/`. Only `game.bin` is required: a BinDeck-compatible ESP32-S3 RAM image. Use a unique 1–8 character uppercase FAT ID (letters, digits, `-`, `_`, starting with a letter or digit). Eight-character IDs starting with C are reserved for forks.

Optional files:

- `game.json`: `{"title":"Orbit","genre":"Arcade","genre_ru":"Аркада"}`. UTF-8 byte limits are 28, 19 and 39 respectively. The ID is the default title.
- When publishing an existing port for the first time, `previous` can specify the exact SHA-256 of the previous standalone BIN (64 lowercase hex digits) for migration. Subsequent updates use the previous catalogue entry automatically.
- `icon.png` (square), `cover.png` (16:9) and `1.png`, `2.png`, `3.png` for the gallery. The first shot doubles as the default background. See [GRID](v2/games/GRID/).
- For separately prepared local assets, use a `game.json` hint such as `"sd":"HL1"` and include setup instructions in `README.md`. The website will show `/Games/HL1`. This hint does not redirect firmware `data/` installs. See [Half-Life](v2/games/HALFLIFE/).
- `data/LEVEL.DAT` and other read-only assets go to `/Games/ORBIT/`; the app becomes `/Firmware/ORBIT.BIN`. The official catalogue accepts **2 GB (2,000,000,000 bytes)** of data per game, up to 64 uppercase FAT 8.3 files, each up to 64 MiB, with extensions `BIN DAT MAP TXT GFX LVL PAK`. No subfolders or saves. The game creates its own saves. Special paths and raw sector writes need a compatible port.

Above 128 MiB the builder automatically selects the existing `V` layout and publishes `v2/ID.BIN`, `v2/ID.TXT` and `v2/ID/`. Maintain only `v2/games/ID/`. Split files larger than 64 MiB before packaging and have the port read the parts directly. [Drunken Goddess Reflux](v2/games/PUKEY/) uses lossless 8 MiB parts. [Community forks](COMMUNITY.md) are limited to 128 MiB.

**DeckDuo live games** validates the package and generates the [catalogue](v2/live/catalog.txt). Keep the ID when updating. App or asset changes bump the revision automatically. Artwork and title changes do not reinstall the game. Do not edit `live/` manually.

Press **4** or **R** inside the store, choose with **W/S**, press **Enter** twice. The catalogue and artwork are cached under `/DECKSHOP/` on microSD. Online startup refreshes installed game cards. **R** on the home screen rescans the card.

Local build: `python -m pip install Pillow==12.1.1` then `python store/live.py` at the repository root.
