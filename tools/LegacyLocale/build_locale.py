"""Builds a language folder of the original client's data (Data/Local/<Language>) from English.

    python tools/LegacyLocale/build_locale.py extract --data src/bin/Data --out en.json
    python tools/LegacyLocale/build_locale.py build --data src/bin/Data --target Vie \
        --translations tools/LegacyLocale/vi.json [--out <Data folder to write into>]

`extract` writes every English text of the formats in legacy_bmd.py once, as {"text": ""}.
`build` copies Data/Local/Eng to Data/Local/<target>, renaming "_eng" to "_<target>", and writes
the translated texts into the files legacy_bmd.py knows; a text without a translation stays
English. It fails when a translation does not fit its field or changes the placeholders.
"""
from __future__ import annotations

import argparse
import json
import re
import shutil
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from legacy_bmd import FORMATS  # noqa: E402

SOURCE = "Eng"

# printf conversions (%d, %0.2f, %s, %%; not the space flag, so "50% of" is text), the tooltip's line break (#) and the dialog's page break (;).
_PRINTF = re.compile(r"%[-+0#]*\d*(?:\.\d+)?(?:ll|l|h|I64)?[diouxXeEfgGcsS%]")


def markers(text: str) -> tuple[list[str], int, int]:
    return sorted(_PRINTF.findall(text)), text.count("#"), text.count(";")


def check_translation(english: str, translated: str) -> str | None:
    a, b = markers(english), markers(translated)
    if a[0] != b[0]:
        return f"placeholders {a[0]} became {b[0]}"
    if a[1] != b[1]:
        return f"{a[1]} line breaks (#) became {b[1]}"
    if a[2] != b[2]:
        return f"{a[2]} pages (;) became {b[2]}"
    return None


def find_file(folder: Path, pattern: str, lang: str) -> Path | None:
    wanted = pattern.format(lang=lang.lower()).lower()
    return next((p for p in folder.iterdir() if p.name.lower() == wanted), None)


def extract(data: Path, out: Path) -> None:
    folder = data / "Local" / SOURCE
    texts: dict[str, str] = {}
    for pattern, fmt in FORMATS.items():
        path = find_file(folder, pattern, SOURCE)
        for text in fmt.texts(path.read_bytes()).values():
            texts.setdefault(text, "")
    out.write_text(json.dumps(texts, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"{len(texts)} texts -> {out}")


def target_name(name: str, target: str) -> str:
    return re.sub(r"_eng(?=\.)", f"_{target.lower()}", name, flags=re.IGNORECASE)


def build(data: Path, target: str, translations_path: Path, out: Path) -> int:
    source = data / "Local" / SOURCE
    destination = out / "Local" / target
    translations: dict[str, str] = json.loads(translations_path.read_text(encoding="utf-8"))

    problems: list[str] = []
    for english, translated in translations.items():
        if translated:
            problem = check_translation(english, translated)
            if problem:
                problems.append(f"{english!r}: {problem}")
    if problems:
        print("\n".join(problems), file=sys.stderr)
        return 1

    if destination.exists():
        shutil.rmtree(destination)
    for path in source.rglob("*"):
        if path.is_file():
            relative = path.relative_to(source)
            copy = destination / relative.parent / target_name(relative.name, target)
            copy.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(path, copy)

    total = missing = 0
    for pattern, fmt in FORMATS.items():
        path = find_file(destination, pattern, target)
        data_bytes = path.read_bytes()
        texts = fmt.texts(data_bytes)
        replaced = {}
        for key, english in texts.items():
            total += 1
            translated = translations.get(english)
            if translated:
                replaced[key] = translated
            else:
                missing += 1
        try:
            path.write_bytes(fmt.replace(data_bytes, replaced))
        except ValueError as error:
            problems.append(f"{path.name} {error}")
    if problems:
        print("\n".join(problems), file=sys.stderr)
        return 1
    print(f"{destination}: {total - missing} of {total} texts translated")
    return 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest="command", required=True)
    e = sub.add_parser("extract")
    e.add_argument("--data", type=Path, required=True)
    e.add_argument("--out", type=Path, required=True)
    b = sub.add_parser("build")
    b.add_argument("--data", type=Path, required=True)
    b.add_argument("--target", required=True)
    b.add_argument("--translations", type=Path, required=True)
    b.add_argument("--out", type=Path, help="The Data folder to write Local/<target> into (default: --data)")
    args = parser.parse_args()
    if args.command == "extract":
        extract(args.data, args.out)
        return 0
    return build(args.data, args.target, args.translations, args.out or args.data)


if __name__ == "__main__":
    sys.exit(main())
