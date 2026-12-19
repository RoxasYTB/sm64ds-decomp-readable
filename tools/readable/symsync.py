"""Carry renamed linkage names from the sources into config/arm9.

    python3 tools/readable/symsync.py BEFORE AFTER [--apply] [--ledger symbols/renames/X.tsv]

BEFORE and AFTER are two object trees compiled from the same units (build/obj
before and after a rename). Renaming tokens moves nothing: each object keeps its
sections in the same order and each symbol at the same offset, so the symbols of
the two objects pair up by (section, offset, size, kind) and the pairs whose
names differ are the renames. Mangled names need no parsing. The renames are
written into every config/arm9 symbols.txt and, with --ledger, recorded as
old/new rows.

    python3 tools/readable/symsync.py --gaps OBJECTS LEDGER... [--apply] [--ledger X]

The ROM symbols no source defines (the gaps between units) are named in
symbols.txt only. --gaps gives them the convention too: a name the sources
already renamed (an extern to gap data) takes the sources' spelling, from the
ledgers; any other name, or part of a mangled name, goes through
tools/readable/convention.py's rules, and never onto a spelling that exists.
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


def mangled_parts(name):
    out, i = [], 0
    while i < len(name):
        if name[i].isdigit() and (i == 0 or not name[i - 1].isdigit()):
            j = i
            while j < len(name) and name[j].isdigit():
                j += 1
            n = int(name[i:j])
            if n and j + n <= len(name) and re.match(r"[A-Za-z_]", name[j]):
                out.append((i, j + n, name[j:j + n]))
                i = j + n
                continue
        i += 1
    return out


def rename_mangled(name, fn):
    parts = mangled_parts(name)
    out, at = [], 0
    for k, (a, b, part) in enumerate(parts):
        new = fn(part, k == len(parts) - 1)
        out.append(name[at:a])
        out.append(f"{len(new)}{new}")
        at = b
    out.append(name[at:])
    return "".join(out)


def gaps(objects, ledgers, apply, ledger_out):
    sys.path.insert(0, str(REPO / "tools" / "readable"))
    import convention
    defined = set()
    for p in pathlib.Path(objects).rglob("*.o"):
        for s in elf.Object.read(p.read_bytes()).symbols:
            if s.name and s.section is not None:
                defined.add(s.name)
    known = {}
    for led in ledgers:
        for line in pathlib.Path(led).read_text().splitlines():
            cols = line.split("\t")
            if cols[0] in ("kind", "old"):
                continue
            old, new = cols[-2:]
            if old.startswith("_Z") and new.startswith("_Z"):
                a, b = mangled_parts(old), mangled_parts(new)
                if len(a) == len(b):
                    known.update((x[2], y[2]) for x, y in zip(a, b) if x[2] != y[2])
            else:
                known[old] = new
    romwords = convention.rom_names()
    tokens = set()
    for p in convention.code_files():
        tokens.update(t for k, t, _, _ in convention.tokens(p.read_text(encoding="utf-8", errors="replace")) if k == "id")
    files = sorted((REPO / "config" / "arm9").rglob("symbols.txt"))
    names = set()
    for p in files:
        names.update(line.partition(" ")[0] for line in p.read_text().splitlines())

    def part(name, last):
        if name in known:
            return known[name]
        if convention.imposed(name, romwords) or name in tokens:
            return name
        return convention.target(name, set() if last else {name})

    renames = {}
    for n in sorted(names - defined):
        if not re.match(r"^[A-Za-z_][\w$]*$", n) or "$" in n:
            continue
        new = rename_mangled(n, part) if n.startswith("_Z") else part(n, True)
        if new != n:
            renames[n] = new
    taken = collections.Counter(renames.values())
    clash = {a for a, b in renames.items() if taken[b] > 1 or (b in names and b not in renames)}
    for a in clash:
        del renames[a]
    if apply:
        for p in files:
            lines = p.read_text().splitlines(keepends=True)
            out = []
            for line in lines:
                name, sep, rest = line.partition(" ")
                out.append(renames.get(name, name) + sep + rest)
            if out != lines:
                p.write_text("".join(out))
        if ledger_out:
            pathlib.Path(ledger_out).write_text("kind\told\tnew\n" + "".join(f"symbol\t{x}\t{y}\n" for x, y in sorted(renames.items())))
    print(f"{len(renames)} gap symbols renamed, {len(clash)} left because the new name clashes")
    return renames


def main():
    if len(sys.argv) > 1 and sys.argv[1] == "--gaps":
        ap = argparse.ArgumentParser()
        ap.add_argument("--gaps", metavar="OBJECTS", required=True)
        ap.add_argument("ledgers", nargs="+")
        ap.add_argument("--apply", action="store_true")
        ap.add_argument("--ledger")
        a = ap.parse_args()
        gaps(a.gaps, a.ledgers, a.apply, a.ledger)
        return 0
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
