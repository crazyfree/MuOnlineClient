# Legacy language folders

The original client reads part of its texts from binary files in `Data/Local/<Language>`, one
folder per data language: quest dialogue (`QuestWords_<lang>.bmd`), quest titles (`Quest_<lang>.bmd`),
the slide ticker (`slide_<lang>.bmd`), socket and Jewel of Harmony options and the master skill
tooltips. Only `Eng`, `Por` and `Spn` ship. `config.ini` picks the folder with `Language=` under
`[LOGIN]`; the UI language (`Locale=` under `[UI]`) is separate.

`build_locale.py` makes another folder from `Eng` and a translation file, so a client can show
these texts in a language the original never had. The binary files are generated, not committed.

## Build a folder

```bash
python tools/LegacyLocale/build_locale.py build --data src/bin/Data --target Vie \
    --translations tools/LegacyLocale/vi.json --out <game folder>/Data
```

This copies `Data/Local/Eng` to `<game folder>/Data/Local/Vie`, renames `_eng` to `_vie` and writes
the translated texts into the files above. Everything else (numbers, skill and set names, the
minimaps, the map name images) stays as in `Eng`. Then set `Language=Vie` in the client's
`config.ini`. The player release workflow does both for `Locale=vi`.

The build stops when a translation:

- does not fit its field (fixed fields hold 31 to 255 bytes of UTF-8; quest dialogue up to 1023),
- or changes the `%d`/`%0.2f` placeholders, the tooltip line breaks (`#`) or the dialogue pages (`;`).

## Translate

`vi.json` maps each English text to its translation, so a text used many times is translated once.
A text without a translation, or with an empty one, stays English. To start a new language, write
the English texts out and fill them in:

```bash
python tools/LegacyLocale/build_locale.py extract --data src/bin/Data --out tools/LegacyLocale/xx.json
```

The Vietnamese translation keeps item, monster, NPC, skill and map names in English, as the
Vietnamese item and monster data does. A few English texts still hold the Korean original; their
translations are made from the Korean.
