# DeckDuo · Publish a community game

[Русский](COMMUNITY.ru.md) · [Game Store](README.md)

1. Make a public fork of `sanekaleskandrov/Cardputer-Ports`. Use a unique
   eight-character ID: `C` and seven uppercase letters or digits.
2. Save your BinDeck RAM image as `store/v2/CEXAMPLE.BIN`. Put any redistributable
   data in `store/v2/CEXAMPLE/`. At runtime read it from `/Games/CEXAMPLE/`.
   Exclude saves, secrets and private assets.
3. From the repository root, run:

```shell
python store/pack.py CEXAMPLE "MY GAME" 1
git add store/community.json
git add -f store/v2/CEXAMPLE.BIN
# only for games with data:
git add -f store/v2/CEXAMPLE.TXT store/v2/CEXAMPLE/
git commit -m "Publish My Game revision 1"
git push
```

4. Use the default branch and increase the revision with every update.
   The [indexer](../.github/workflows/community.yml) checks new forks and runs
   every six hours. Refresh with **R**. Each fork opts in through
   `store/community.json` and may publish one game. Older forks win ID conflicts.

The indexer checks ESP32-S3 RAM layout, hashes, sizes and paths without running
the app. Downloads use the indexed commit. These checks do not review behaviour.
The owner is shown on the details page. Forks are never auto-installed.

**Limits:** 24-character uppercase title; 64 data files; 64 MiB per file,
128 MiB total. Use ASCII uppercase FAT 8.3 names with `BIN`, `DAT`, `GFX`,
`MAP`, `LVL`, `PAK` or `TXT` extensions. Keep files flat, with no subfolders.

## System language

Read `/DECK.LNG` once at startup (exactly `ru` or `en`, no newline). BinDeck
apps can use `deckLanguage()` after mounting, before opening streams. Apply
`DECK_EN` or `DECK_RU` after loading the game profile. Keep the game's own
language for `DECK_NATIVE` or an unsupported locale. No save edits are needed.
Include [decklang.h](decklang.h) after `fat.h`. See [Signal Grid](grid.c).
