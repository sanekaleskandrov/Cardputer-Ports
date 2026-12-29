# DeckDuo · The store downloads data from GitHub

[Русский](GITHUB.ru.md) · [Game Store](README.md)

By default the store works without a PC: programs come from the
`Cardputer-Ports` catalogue and game data comes from GitHub. In the list **A**
selects **GitHub** mode; **D** allows DeckData over the LAN until reboot.

## Where files come from

1. The store checks microSD first. Files matching size and SHA-256 are kept.
2. If files are missing and `/DECKSHOP/GITHUB.TXT` is absent, DeckDuo reads
   the shared `store/v2/sources.txt` from the catalogue. A line
   `GAME|manifest SHA-256|owner/repository/commit` names a public source.
   A `-` means no public pack is available.
3. A local `GITHUB.TXT` overrides the shared list. Line one is
   `owner/repository/40-character-commit-hash`, without `https://`. A second
   line is only for a private repository: a fine-grained `github_pat_...`
   token limited to **Contents: Read-only** on that repository. The card
   stores it in plain text.
4. Files live at `store/v2/<game ID>/<filename>` in the pinned commit. Only
   `L` rows from the [published manifest](v2/) are used; name case, size and
   SHA-256 must match. Programs and saves are never fetched from a data mirror.
5. Files up to and including 8 MiB use the exact filename. Larger files are
   split into 8,388,608-byte parts: `NAME.BIN.000`, `NAME.BIN.001`, and so on.
   ZIP archives and Git LFS pointers are not supported.
6. Press **R** after an interruption: completed parts stay on the card. The
   whole file is checked against its SHA-256 after assembly. When data changes,
   pin the new commit. Tokens are sent only to `api.github.com` over HTTPS
   without following redirects.

Public packs for SA-STATE, VC3D, BRM-RAM and Geometry Dash music are listed in
`sources.txt` and hosted in `sanekaleskandrov/Cardputer-Ports-Data`. The store
fetches them from GitHub without a PC or an account. Signal Grid, community games and matching
files already on the card need no setup.

## Upload your own files to GitHub

You need Python 3.10+ and a GitHub token allowed to write **Contents: Read and
write** in the target repository (fine-grained for a private one). Put the
token in `GITHUB_TOKEN`; do not paste it into command lines.

```powershell
# 1. Verify local files and preview chunking (no network access)
python store/mirror.py prepare BRM-RAM "D:\files\B3" --out out

# 2. Upload verified data as one commit (safe to rerun after interruption)
$env:GITHUB_TOKEN = "github_pat_..."
python store/mirror.py upload BRM-RAM "D:\files\B3" --repo owner/repo

# 3. Confirm GitHub serves exactly what the firmware expects
python store/mirror.py check BRM-RAM --repo owner/repo --commit <40-hex-SHA>

# 4. Write the microSD file (E:\ is the card in USB mode)
python store/mirror.py config owner/repo <40-hex-SHA> --out E:\DECKSHOP\GITHUB.TXT
```

`prepare` and `upload` read the published `store/v2/` manifests and verify
every file by size and SHA-256. `upload` initializes an empty repository when
needed, skips objects already on GitHub and prints the
`GAME|SHA-256|owner/repository/commit` line for `sources.txt`. Add it through
a pull request to `Cardputer-Ports` to make the source available to everyone
without `GITHUB.TXT`. Upload only files you are allowed to publish. `check`
needs a token only for a private repository (`--token-env` selects another
variable name).

Use `--catalog path/to/store/v2` or an HTTPS URL for a different catalogue.
Delete `GITHUB.TXT` to disconnect your source.
