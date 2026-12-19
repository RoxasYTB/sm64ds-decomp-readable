"""Carry renamed linkage names from the sources into config/arm9.

    python3 tools/readable/symsync.py BEFORE AFTER [--apply] [--ledger symbols/renames/X.tsv]

BEFORE and AFTER are two object trees compiled from the same units (build/obj
before and after a rename). Renaming tokens moves nothing: each object keeps its
sections in the same order and each symbol at the same offset, so the symbols of
the two objects pair up by (section, offset, size, kind) and the pairs whose
names differ are the renames. Mangled names need no parsing. The renames are
written into every config/arm9 symbols.txt and, with --ledger, recorded as
old/new rows.
"""
import argparse
import collections
import pathlib
import re
import sys

REPO = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO / "tools" / "build"))
import elf  # noqa: E402


def defined(obj):
    groups = collections.defaultdict(list)
    for s in obj.symbols:
        if s.name and s.section is not None and s.type in (elf.STT_FUNC, elf.STT_OBJECT, elf.STT_NOTYPE):
            groups[(s.section.index, s.section.name if not s.section.name.startswith(".text") else ".text",
                    s.value, s.size, s.type, s.bind)].append(s.name)
    return groups


def pair(before, after):
    a, b = defined(before), defined(after)
    if a.keys() != b.keys():
        raise ValueError(f"symbol layout differs: {sorted(set(a) ^ set(b))[:4]}")
    out = []
    for k in a:
        if len(a[k]) != len(b[k]):
            raise ValueError(f"symbol count differs at {k}")
        out.extend((x, y) for x, y in zip(a[k], b[k]) if x != y)
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("before")
    ap.add_argument("after")
    ap.add_argument("--apply", action="store_true")
    ap.add_argument("--ledger")
    a = ap.parse_args()
    before, after = pathlib.Path(a.before), pathlib.Path(a.after)
    renames, errors = {}, []
    for new in sorted(after.rglob("*.o")):
        old = before / new.relative_to(after)
        if not old.is_file():
            errors.append(f"{new.relative_to(after)}: no object before")
            continue
        try:
            pairs = pair(elf.Object.read(old.read_bytes()), elf.Object.read(new.read_bytes()))
        except ValueError as e:
            errors.append(f"{new.relative_to(after)}: {e}")
            continue
        for x, y in pairs:
            if renames.get(x, y) != y:
                errors.append(f"{x}: renamed to both {renames[x]} and {y}")
            renames[x] = y
    for e in errors:
        print("!!", e)
    files = 0
    if a.apply and not errors:
        for p in sorted((REPO / "config" / "arm9").rglob("symbols.txt")):
            lines = p.read_text().splitlines(keepends=True)
            out = []
            for line in lines:
                name, sep, rest = line.partition(" ")
                out.append(renames.get(name, name) + sep + rest)
            if out != lines:
                p.write_text("".join(out))
                files += 1
        if a.ledger:
            pathlib.Path(a.ledger).write_text("old\tnew\n" + "".join(f"{x}\t{y}\n" for x, y in sorted(renames.items())))
    print(f"{len(renames)} linkage names renamed, {files} symbols.txt rewritten, {len(errors)} errors")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
