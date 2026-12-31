"""Measure PCSX2 pack coverage across one or more texture key logs."""

import argparse
import csv
import json
from collections import Counter
from pathlib import Path


# From least to most certain. "cycle" is an image of the same animation, matched by its phase and not by its name.
RESULTS = ("seen", "load_failed", "cycle", "replaced")


def rows(path):
    with path.open(encoding="utf-8-sig", newline="") as stream:
        for row in csv.DictReader(stream):
            if None in row.values():
                raise ValueError(f"Incomplete row in {path}: {next(iter(row.values()))}")
            yield row


def without_palette(name):
    parts = name.split("-")
    return (parts[0], parts[-1]) if len(parts) == 3 else None


def native_map(pack, logs):
    """The port's texture-map.json: native ids of the files that replaced a whole texture."""
    whole = {row["file"] for row in rows(pack) if row["kind"] in ("standard", "malformed")}
    textures = {}
    for log in logs:
        for row in rows(log):
            if row["result"] == "replaced" and row["file"] in whole:
                textures.setdefault(row["native_key"], {row["file"]: None})[row["file"]] = None
    if not textures:
        raise ValueError("No replacements to map")
    if clash := [key for key, files in textures.items() if len(files) > 1]:
        raise ValueError(f"Native ids with more than one file: {', '.join(clash)}")
    return dict(version=2, serial="SCUS-97472", alpha="gs", textures={key: list(textures[key]) for key in sorted(textures)})


def coverage(pack, logs, validated=None):
    images = list(rows(pack))
    indexed = {row["file"]: row for row in images if row["status"] == "indexed"}
    names = {row["name"]: file for file, row in indexed.items() if row["kind"] != "region"}
    images_of = {without_palette(name) for name in names} - {None}
    kinds = Counter(row["kind"] for row in images if row["status"] != "ignored")
    status = Counter(row["status"] for row in images)
    outcomes = {}
    textures = {}
    cycles = set()
    for log in logs:
        for row in rows(log):
            name, result = row["pcsx2_name"], row["result"]
            reported = {file for file in row["file"].split("|") if file in indexed}
            files = reported.copy()
            if name in names:
                files.add(names[name])
            # A match in any run takes precedence over misses in other runs.
            rank = 2 if files else int(without_palette(name) in images_of)
            textures[name] = max(textures.get(name, 0), rank)
            if result == "cycle" and reported:
                cycles.add(name)
            for file in files:
                found = result if file in reported and result in RESULTS else "seen"
                outcomes[file] = max(outcomes.get(file, "seen"), found, key=RESULTS.index)

    verdicts = {}
    if validated:
        for row in rows(validated):
            file, verdict = row["file"], row["verdict"]
            if verdict not in ("ok", "wrong"):
                raise ValueError(f"Invalid verdict for {file}")
            if file in indexed and verdicts.get(file) != "wrong":
                verdicts[file] = verdict

    for row in images:
        file = row["file"]
        row.update(seen=int(file in outcomes), result=outcomes.get(file, ""), validated=verdicts.get(file, ""))
    counts = Counter(outcomes.values())
    total = len(indexed)
    proven = sum(result == "replaced" and verdicts.get(file) == "ok" for file, result in outcomes.items())
    summary = {
        "pack": {
            "images": len(images),
            "valid": {kind: kinds[kind] for kind in ("standard", "malformed", "region")},
            "unique": total, "duplicates": status["duplicate"], "ignored": status["ignored"],
        },
        "runtime": {
            "seen": len(outcomes), "replaced": counts["replaced"], "load_failed": counts["load_failed"],
            "cycle": counts["cycle"], "cycle_textures": len(cycles), "seen_only": counts["seen"], "textures": len(textures),
            "no_file": sum(rank == 0 for rank in textures.values()),
            "other_palette": sum(rank == 1 for rank in textures.values()),
        },
        "validated": {
            "ok": sum(value == "ok" for value in verdicts.values()),
            "wrong": sorted(file for file, value in verdicts.items() if value == "wrong"),
        },
        "proven": {"files": proven, "total": total},
    }
    return summary, images


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--pack", required=True, type=Path)
    parser.add_argument("logs", nargs="+", type=Path)
    parser.add_argument("--validated", type=Path)
    parser.add_argument("--json", type=Path)
    parser.add_argument("--csv", type=Path)
    parser.add_argument("--map", type=Path, help="write a texture-map.json of the replacements the game made")
    args = parser.parse_args()
    try:
        summary, images = coverage(args.pack, args.logs, args.validated)
        textures = native_map(args.pack, args.logs) if args.map else None
    except (ValueError, KeyError, OSError, csv.Error) as error:
        parser.error(str(error))
    if args.json:
        args.json.write_text(json.dumps(summary, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    if args.map:
        args.map.write_text(json.dumps(textures, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    if args.csv:
        with args.csv.open("w", encoding="utf-8", newline="") as stream:
            fields = ("file", "kind", "name", "status", "seen", "result", "validated")
            writer = csv.DictWriter(stream, fields, extrasaction="ignore")
            writer.writeheader()
            writer.writerows(images)

    pack, run, visual, proven = (summary[key] for key in ("pack", "runtime", "validated", "proven"))
    print("Pack  {images} images, {valid[standard]} standard, {valid[malformed]} malformed, "
          "{valid[region]} regions, {unique} unique, {duplicates} duplicates, {ignored} ignored".format(**pack))
    print("Runtime  {seen} files seen, {replaced} replaced by name, {cycle} by animation phase, {load_failed} failed, {seen_only} seen only\n"
          "         {textures} textures, {no_file} without files, {other_palette} with another palette only, {cycle_textures} by animation phase".format(**run))
    print(f"Visual  {visual['ok']} ok, {len(visual['wrong'])} wrong")
    for file in visual["wrong"]:
        print(f"  {file}")
    files, total = proven["files"], proven["total"]
    percent = f" ({files * 10000 // total / 100:.2f}%)" if total else ""
    print(f"Proven  {files}/{total}{percent}")


if __name__ == "__main__":
    main()
