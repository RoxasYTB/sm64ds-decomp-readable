#!/usr/bin/env python3
"""Who owns what during the naming phase (docs/briefs/N1..N10).

Every source file has exactly one owner brief, by path. Every symbol has exactly one
owner: the owner of the source file whose delinks.txt range contains its address in its
module, or, for a symbol no source builds yet (ROM gap bytes), the owner of its module.
A header belongs to the brief that owns most of the source files including it directly
(ties go to the lower brief, unincluded headers to N10).

    owners.py --check                 every src file has one owner; print the split
    owners.py N3                      the files and symbol counts N3 owns
    owners.py N3 --files              just N3's files (src and include), one per line
    owners.py --which PATH            owner of a file
    owners.py --which MODULE ADDR     owner of a symbol

rename.py --owner Nk refuses any rename, type rename or move outside Nk.
"""
import bisect
import functools
import pathlib
import re
import sys

REPO = pathlib.Path(__file__).resolve().parents[2]
CFG = REPO / "config" / "arm9"
BRIEFS = [f"N{i}" for i in range(1, 11)]

SDK = ("card", "cp", "cp15", "ctrdg", "dgt", "fs", "fx", "gx", "isd", "mb", "mi", "os",
       "pxi", "snd", "spi", "wbt", "wm")
GAME_ENGINE = ("animation", "collision", "graph", "heap", "link", "model", "oam",
               "particle", "path", "save", "sound", "view")


def owner_of_path(rel):
    """Owner brief of a repo-relative src/ path (posix), or None (src/data: not ours)."""
    p = rel.split("/")
    if p[0] != "src":
        return None
    if len(p) == 2:
        return "N10"
    top = p[1]
    if top == "data":
        return None                      # ROM-filled placeholders: never renamed or moved
    if top == "system":
        return "N10"                     # arm9 game code that is neither SDK nor engine
    if top == "unnamed":
        return "N1" if p[2] == "ov007" else "N10"
    if top == "game":
        if p[2] == "player":
            return "N2"
        if p[2] == "actors":
            return "N4" if p[-1].startswith("d_a_obj") else "N3"
        if p[2] == "stages":
            return "N5"
        if p[2] == "dsmt":
            return "N1"                  # ov007, the dScDSMT_c scene
    if top == "runtime":
        return "N5" if p[2] == "filesystem" else "N8"
    if top == "ui":
        return "N6"
    if top == "minigames":
        return "N7"
    if top == "engine":
        if p[2] in SDK:
            return "N9"
        if p[2] in GAME_ENGINE:
            return "N8"
    if top == "lib":
        return "N9"
    raise SystemExit(f"owners.py: no owner rule for {rel}: add one")


def modules():
    """{module label: config dir}"""
    out = {"main": CFG, "itcm": CFG / "itcm", "dtcm": CFG / "dtcm"}
    for d in sorted((CFG / "overlays").glob("ov*")):
        out[d.name] = d
    return out


@functools.lru_cache(None)
def ranges():
    """{module: sorted [(start, end, src path)]} off every delinks.txt."""
    out = {}
    for label, d in modules().items():
        f = d / "delinks.txt"
        if not f.is_file():
            continue
        rows, entry = [], None
        for line in f.read_text(encoding="utf-8", errors="ignore").splitlines():
            if not line.strip():
                continue
            if not line[0].isspace():
                entry = line.strip().rstrip(":")
                continue
            m = re.search(r"start:0x([0-9a-fA-F]+)\s+end:0x([0-9a-fA-F]+)", line)
            if m and entry and entry.startswith("src/"):
                rows.append((int(m[1], 16), int(m[2], 16), entry))
        out[label] = sorted(rows)
    return out


def source_at(module, addr):
    rows = ranges().get(module, [])
    i = bisect.bisect_right([r[0] for r in rows], addr) - 1
    if i >= 0 and rows[i][0] <= addr < rows[i][1]:
        return rows[i][2]
    return None


@functools.lru_cache(None)
def module_owner(module):
    """Owner of a module's gap symbols: main -> N10, itcm/dtcm -> N9, ov007 -> N1,
    ov002 -> N2 (the player overlay), otherwise the owner of most of its files."""
    fixed = {"main": "N10", "itcm": "N9", "dtcm": "N9", "ov007": "N1", "ov002": "N2"}
    if module in fixed:
        return fixed[module]
    count = {}
    for _s, _e, rel in ranges().get(module, []):
        o = owner_of_path(rel)
        if o:
            count[o] = count.get(o, 0) + 1
    if not count:
        return "N10"
    return sorted(count, key=lambda o: (-count[o], BRIEFS.index(o)))[0]


def owner_of_symbol(module, addr):
    rel = source_at(module, addr)
    if rel is not None:
        return owner_of_path(rel)
    return module_owner(module)


def src_files():
    return sorted(p.relative_to(REPO).as_posix() for p in (REPO / "src").rglob("*")
                  if p.is_file() and p.suffix in (".c", ".cpp", ".h", ".inc", ".s"))


@functools.lru_cache(None)
def header_owners():
    inc = re.compile(r'^\s*#\s*include\s*"([^"]+)"', re.M)
    votes = {}
    for rel in src_files():
        o = owner_of_path(rel)
        if not o:
            continue
        text = (REPO / rel).read_text(encoding="utf-8", errors="ignore")
        for h in inc.findall(text):
            v = votes.setdefault(pathlib.PurePosixPath(h).name, {})
            v[o] = v.get(o, 0) + 1
    # A class header goes with the file defining the class's methods (`X::f(` at the
    # start of a line), not with its many users: daPly_c.h is N2's even though actors
    # include it more often.
    cls = re.compile(r"^\s*(?:class|struct)\s+(\w+)\b[^;]*?\{", re.M)
    defs_by_owner = {}
    defn = re.compile(r"^[^\s#/*][^;{}()]*?\b(\w+)::~?\w+\s*\(", re.M)
    for rel in src_files():
        o = owner_of_path(rel)
        if o and rel.endswith((".c", ".cpp")):
            for c in defn.findall((REPO / rel).read_text(encoding="utf-8", errors="ignore")):
                d = defs_by_owner.setdefault(c, {})
                d[o] = d.get(o, 0) + 1
    out = {}
    for p in sorted((REPO / "include").rglob("*")):
        if p.is_file():
            rel = p.relative_to(REPO).as_posix()
            v = {}
            for c in cls.findall(p.read_text(encoding="utf-8", errors="ignore")):
                for o, n in defs_by_owner.get(c, {}).items():
                    v[o] = v.get(o, 0) + n
            v = v or votes.get(p.name, {})
            out[rel] = sorted(v, key=lambda o: (-v[o], BRIEFS.index(o)))[0] if v else "N10"
    return out


def owner_of_file(rel):
    if rel.startswith("include/"):
        return header_owners().get(rel)
    return owner_of_path(rel)


def owned_files(brief):
    return ([r for r in src_files() if owner_of_path(r) == brief]
            + [r for r, o in header_owners().items() if o == brief])


def symbol_counts(brief):
    pat = re.compile(r"^(\S+)\s+kind:(\S+).*?\baddr:0x([0-9a-fA-F]+)")
    placeholder = re.compile(r"(func_|FUN_|data_|Unk_?)(ov\d{3}_)?[0-9a-fA-F]{6,8}")
    total = unnamed = 0
    for label, d in modules().items():
        f = d / "symbols.txt"
        if not f.is_file():
            continue
        for line in f.read_text(encoding="utf-8", errors="ignore").splitlines():
            m = pat.match(line)
            if m and owner_of_symbol(label, int(m[3], 16)) == brief:
                total += 1
                unnamed += bool(placeholder.search(m[1]))
    return total, unnamed


def main(argv):
    if not argv or argv[0] in ("-h", "--help"):
        print(__doc__)
        return
    if argv[0] == "--check":
        split = {}
        for rel in src_files():
            split.setdefault(owner_of_path(rel), []).append(rel)
        for o in BRIEFS:
            print(f"{o:4} {len(split.get(o, [])):5} src  "
                  f"{sum(1 for v in header_owners().values() if v == o):4} headers")
        print(f"none {len(split.get(None, [])):5} src  (src/data placeholders)")
        return
    if argv[0] == "--which":
        if len(argv) == 2:
            print(owner_of_file(argv[1]))
        else:
            m, a = argv[1], int(argv[2], 0)
            print(owner_of_symbol(m, a), source_at(m, a) or f"(gap: {m} default)")
        return
    brief = argv[0]
    if brief not in BRIEFS:
        raise SystemExit(f"unknown brief {brief}")
    files = owned_files(brief)
    if "--files" in argv:
        print("\n".join(files))
        return
    total, unnamed = symbol_counts(brief)
    print(f"{brief}: {len(files)} files, {total} symbols ({unnamed} placeholder names)")


if __name__ == "__main__":
    main(sys.argv[1:])
