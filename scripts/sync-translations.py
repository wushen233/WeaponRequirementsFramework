"""Generate native compatibility tables and the Fusion Simplified Chinese alias."""
from pathlib import Path
import argparse
import re

root = Path(__file__).resolve().parents[1]
data = root / "config"
prefix = "WRF_Fusion_"
title = "Weapon Requirements Framework"
plugins = data / "F4SE/Plugins"


def read(path):
    raw = path.read_bytes()
    if not raw.startswith(b"\xff\xfe"):
        raise ValueError(f"{path}: expected UTF-16 LE BOM")
    result = {}
    for index, row in enumerate(raw.decode("utf-16").splitlines(), 1):
        if not row.strip():
            continue
        key, sep, value = row.partition("\t")
        if not sep or not key.startswith("$") or not value.strip() or key in result:
            raise ValueError(f"{path}:{index}: invalid or duplicate key {key!r}")
        result[key] = value
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    tables = {}
    for path in sorted(plugins.glob(prefix + "*.txt")):
        code = path.stem.removeprefix(prefix)
        if code != "zhhans" and re.fullmatch("[a-z0-9_-]+", code):
            tables[code] = read(path)
    en = tables["en"]
    if en.keys() != tables["cn"].keys():
        raise ValueError(f"English/Chinese keys differ: {en.keys() ^ tables['cn'].keys()}")
    wanted = set()
    for path in (root / "src").rglob("*"):
        if path.suffix in (".h", ".cpp", ".inl"):
            wanted.update(re.findall(r'"(\$WRF_\w+)"', path.read_text(encoding="utf-8-sig")))
    if wanted - en.keys():
        raise ValueError(f"Untranslated keys: {wanted - en.keys()}")
    tables["zhhans"] = tables["cn"]
    for code, entries in tables.items():
        if entries.keys() - en.keys():
            raise ValueError(f"Unknown {code} keys: {entries.keys() - en.keys()}")
        native = data / "Interface/Translations" / f"{title}_{code}.txt"
        outputs = [native]
        if code == "zhhans":
            outputs.append(plugins / (prefix + code + ".txt"))
        merged = en | entries
        raw = b"\xff\xfe" + "".join(f"{key}\t{value}\r\n" for key, value in merged.items()).encode("utf-16-le")
        for dest in outputs:
            if dest.exists() and dest.read_bytes() == raw:
                continue
            if args.check:
                raise ValueError(f"Outdated translation: {dest}")
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_bytes(raw)
    print(f"{title}: {len(en)} keys, {len(tables)} languages including aliases")


if __name__ == "__main__":
    main()
