# DeckDuo · Community

## Как опубликовать игру

1. Создай публичный форк `sanekaleskandrov/Cardputer-Ports`. Выбери уникальное
   имя файла: `C` и семь заглавных латинских букв или цифр. Пример: `CEXAMPLE`.
2. Положи RAM-образ для BinDeck в `store/v2/CEXAMPLE.BIN`. Если есть данные,
   положи их в `store/v2/CEXAMPLE/`. Игра должна читать их из `/Games/CEXAMPLE/`.
   Не включай личные настройки, сохранения или файлы, которые нельзя раздавать.
3. Из корня форка выполни:

```shell
python store/pack.py CEXAMPLE "MY GAME" 1
git add store/community.json
git add -f store/v2/CEXAMPLE.BIN
# Если у игры есть данные / only for games with data:
git add -f store/v2/CEXAMPLE.TXT store/v2/CEXAMPLE/
git commit -m "Publish My Game revision 1"
git push
```

4. Опубликуй изменения в основной ветке форка. Для следующего релиза увеличь
   номер версии и повтори третий шаг. Один форк представляет одну игру.
   [Индексатор](../.github/workflows/community.yml) запускается при создании
   форка, по расписанию раз в шесть часов и вручную. После индексации нажми
   **R** в магазине. Пустые форки и копии каталога без `community.json`
   не показываются. При конфликте имён приоритет у более раннего форка.

## Publish a game

Fork this repository publicly. Use an eight-character ID starting with `C`,
followed by seven uppercase letters or digits. Place the RAM app and optional
data as shown above and run the commands from the repository root.
Use your fork's default branch. Increment the integer revision each time.
One game per fork. The indexer checks new forks and runs every six hours;
press **R** to refresh the store. A fork needs `store/community.json` to opt in.

The indexer checks ESP32-S3 RAM layout, hashes, sizes and paths without running
the app. Downloads use the indexed commit. These checks do not review behaviour.
The owner is shown on the details page. Forks are never auto-installed.

**Limits:** 24-character uppercase title; 64 data files; 64 MiB per file,
128 MiB total. Use ASCII uppercase FAT 8.3 names with `BIN`, `DAT`, `GFX`,
`MAP`, `LVL`, `PAK` or `TXT` extensions. Keep files flat, with no subfolders.
