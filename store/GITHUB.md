# DeckDuo · GitHub data source

[Русский](GITHUB.ru.md) · [Game Store](README.md)

Signal Grid, community games and cards with all matching data need no setup.
The development firmware can fetch missing data from one GitHub repository
without a running PC. Use only files you are allowed to host there.

1. The repository path is `store/v2/<game ID>/<filename>`. IDs are `SA-STATE`,
   `VC3D` and `BRM-RAM`. Only `L` rows from the [corresponding manifest](v2/)
   use this source. Case, size and SHA-256 must match. Saves and applications
   never come from the mirror.
2. Files up to and including 8 MiB use the exact filename. Larger files use
   consecutive 8,388,608-byte chunks with `.000`, `.001` and subsequent suffixes.
   The last chunk may be shorter. ZIP archives and Git LFS pointers are not supported.
3. On microSD create `/DECKSHOP/GITHUB.TXT` as ASCII without a BOM. Line one is
   `owner/repository/commit`, without `https://`. Use the full 40-character
   lowercase commit hash. Only private repositories need a second line:
   a fine-grained token limited to **Contents: Read-only** on that one repo.
   The card stores it in plain text. Keep this file private.
4. In the list press **A**, then **R**. Select the game and press **Enter** twice.
   Press **R** after interruption to reuse complete chunks. The whole file is
   checked against its SHA-256. Update the commit when the data changes.

For a public source, use only the first line. Tokens are sent only to
`api.github.com` over HTTPS with redirects disabled. Delete `GITHUB.TXT`
to disconnect the repository.
