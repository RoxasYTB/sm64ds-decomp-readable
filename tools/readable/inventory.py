#!/usr/bin/env python3
"""Readability inventory: what is still unnamed, untyped or hard-coded.

    python tools/readable/inventory.py            # markdown tables on stdout
    python tools/readable/inventory.py --json out.json

Counts, per subsystem (src/<dir>/<subdir>, include/):
  - unnamed functions: func_/FUN_ symbols in config/**/symbols.txt and their uses in code
  - placeholder names in code: data_XXXXXXXX, unk*, field_*/f_XX, pad_*
  - hard-coded addresses in code (comments stripped), classified:
      sym-named   exact address of a symbol with a real name
      sym-placeh  exact address of a func_/data_ symbol
      in-table    inside a known data symbol (base + offset)
      overlay     in the overlay load region, no symbol hit
      main-other  in main RAM, no symbol hit
      shared      0x027fxxxx / 0x023fxxxx (system shared area, HW_* in the SDK)
      tcm         ITCM 0x01ff8000.. / DTCM 0x023c0000..
      mmio        0x04xxxxxx (I/O registers; a few are float/flag constants in asm)
  - untyped structs: struct members named unk*/field*/pad*, raw byte-offset casts
Read-only: it never writes to the tree. Run on a clean tree (not during a build,
which fills src/data/arm9/* with ROM bytes in place).
"""
import argparse
import bisect
import collections
import json
import pathlib
import re
import sys

REPO = pathlib.Path(__file__).resolve().parents[2]
if "--repo" in sys.argv:
    REPO = pathlib.Path(sys.argv[sys.argv.index("--repo") + 1]).resolve()
CFG = REPO / "config" / "arm9"

SYM = re.compile(r"^(\S+)\s+kind:(\w+)(?:\(([^)]*)\))?\s+addr:0x([0-9a-fA-F]+)")
SEC = re.compile(r"^\s+(\.\S+)\s+start:0x([0-9a-f]+)\s+end:0x([0-9a-f]+)\s+kind:(\w+)")
PLACEHOLDER_SYM = re.compile(r"(?:func|FUN|data|DAT)_(?:ov\d{3}_)?[0-9a-fA-F]{8}|[Uu]nk_?[0-9A-Fa-f]")


def sym_class(name):
    """'func' / 'data' / 'unk' for a placeholder symbol name (mangled or not), else None."""
    if re.search(r"(?:func|FUN)_(?:ov\d{3}_)?[0-9a-fA-F]{8}", name):
        return "func"
    if re.search(r"(?:data|DAT)_(?:ov\d{3}_)?[0-9a-fA-F]{8}", name):
        return "data"
    if re.search(r"[Uu]nk_?[0-9A-Fa-f]", name):
        return "unk"
    return None


def modules():
    mods = {"main": CFG, "itcm": CFG / "itcm", "dtcm": CFG / "dtcm"}
    for d in sorted((CFG / "overlays").iterdir()):
        mods[d.name] = d
    out = {}
    for name, d in mods.items():
        secs, syms = [], []
        for line in (d / "delinks.txt").read_text().splitlines():
            if not line.strip():
                break
            m = SEC.match(line)
            if m:
                secs.append((m[1], int(m[2], 16), int(m[3], 16), m[4]))
        for line in (d / "symbols.txt").read_text().splitlines():
            m = SYM.match(line)
            if m:
                size = re.search(r"size=0x([0-9a-f]+)", m[3] or "")
                syms.append((int(m[4], 16), m[1], m[2], int(size[1], 16) if size else None))
        syms.sort()
        out[name] = {"sections": secs, "symbols": syms}
    return out


def source_modules():
    """src path -> module, from every delinks.txt file entry."""
    mods = {"main": CFG, "itcm": CFG / "itcm", "dtcm": CFG / "dtcm"}
    for d in sorted((CFG / "overlays").iterdir()):
        mods[d.name] = d
    owner = {}
    for name, d in mods.items():
        for line in (d / "delinks.txt").read_text().splitlines():
            if line.startswith("src/") and line.rstrip().endswith(":"):
                owner.setdefault(line.rstrip()[:-1], name)
    return owner


def strip_comments(text):
    """Return (code, comments) with string/char literals kept in code."""
    code, com = [], []
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            com.append(text[i:j]); i = j
        elif text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            com.append(text[i:j]); code.append("\n" * text.count("\n", i, j)); i = j
        elif c in "\"'":
            j = i + 1
            while j < n and text[j] != c and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            code.append(text[i:j + 1]); i = j + 1
        else:
            j = i + 1
            while j < n and text[j] not in "/\"'":
                j += 1
            code.append(text[i:j]); i = j
    return "".join(code), "\n".join(com)


ADDR = re.compile(r"\b0x(0?[24][0-9a-fA-F]{6}|0?1[fF][fF][0-9a-fA-F]{4})\b")
FUNC_ID = re.compile(r"\b(?:func|FUN)_(?:ov\d{3}_)?[0-9a-fA-F]{8}\b")
DATA_ID = re.compile(r"\b(?:data|DAT)_(?:ov\d{3}_)?[0-9a-fA-F]{8}\b")
UNK_ID = re.compile(r"\b(?:[msg]_?)?[uU]nk(?:nown)?_?[0-9A-Fa-fx_]*\w*\b|\bUNK_\w+\b")
FIELD_ID = re.compile(r"\b(?:m_?)?field_?(?:0x)?[0-9A-Fa-f]+\w*\b|\bf_?[0-9A-F]{2,4}\b|\bm_?[0-9a-f]{2,4}h?\b")
PAD_ID = re.compile(r"\b_?pad(?:ding)?_?[0-9A-Fa-fx]*\b")
OFFSET_CAST = re.compile(r"\*\s*\(\s*(?:volatile\s+)?\w+\s*\*\s*\)\s*\(\s*\(\s*(?:u8|char|s8|unsigned char)\s*\*\s*\)")


def group_of(rel):
    parts = rel.split("/")
    if parts[0] == "include":
        return "include"
    if len(parts) == 2:
        return "src/ (root)"
    if parts[1] in ("engine", "game", "unnamed", "lib", "runtime", "ui", "data"):
        return "/".join(parts[:3]) if len(parts) > 3 else "/".join(parts[:2])
    return "/".join(parts[:2])


SDK_ENGINE = {"os", "fx", "gx", "card", "fs", "mi", "spi", "pxi", "wm", "wbt", "mb", "cp",
              "cp15", "ctrdg", "snd", "isd", "dgt", "link"}


def coarse(g):
    if g.startswith("src/engine/"):
        return "src/engine (NitroSDK/libs)" if g.split("/")[2] in SDK_ENGINE else "src/engine (game engine)"
    if g.startswith("src/unnamed/arm9"):
        return "src/unnamed/arm9"
    return g


def classify(addr, owner_mod, mods, sym_index):
    if 0x04000000 <= addr < 0x05000000:
        return "mmio", None
    if 0x01ff8000 <= addr < 0x02000000 or 0x023c0000 <= addr < 0x023c4000:
        return "tcm", None
    if 0x027f0000 <= addr < 0x02800000 or 0x023f0000 <= addr < 0x02400000:
        return "shared", None
    order = [owner_mod, "main"] if owner_mod and owner_mod != "main" else ["main"]
    order += [m for m in mods if m not in order]
    for m in order:
        addrs, rows = sym_index[m]
        k = bisect.bisect_right(addrs, addr) - 1
        if k < 0:
            continue
        a, name, kind, size = rows[k]
        if a == addr:
            return ("sym-placeh" if PLACEHOLDER_SYM.match(name) else "sym-named"), name
        # inside the extent of the previous data symbol (next symbol bounds it)
        if kind in ("data", "bss") and m in order[:2]:
            nxt = addrs[k + 1] if k + 1 < len(addrs) else None
            if nxt is not None and addr < nxt and addr - a < 0x10000:
                return "in-table", f"{name}+0x{addr - a:x}"
    main_end = max(e for _, _, e, _ in mods["main"]["sections"])
    ov_end = max(e for m, v in mods.items() if m.startswith("ov") for _, _, e, _ in v["sections"])
    if 0x02004000 <= addr < main_end:
        return "main-other", None
    if main_end <= addr < ov_end:
        return "overlay", None
    return "not-addr", None   # 0x02000000-style fx32 values, flags, sizes


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--json")
    ap.add_argument("--repo", help="tree to scan (default: this repo)")
    args = ap.parse_args()
    mods = modules()
    sym_index = {m: ([r[0] for r in v["symbols"]], v["symbols"]) for m, v in mods.items()}
    owner = source_modules()

    # --- symbols ---
    symstat = collections.Counter()
    unnamed_by_mod = collections.Counter()
    for m, v in mods.items():
        for a, name, kind, size in v["symbols"]:
            sc = sym_class(name)
            symstat[(kind, sc is not None)] += 1
            if kind == "function" and sc:
                unnamed_by_mod[m] += 1

    # --- sources ---
    G = collections.defaultdict(collections.Counter)
    uniq = collections.defaultdict(lambda: collections.defaultdict(set))
    addr_examples = collections.defaultdict(list)
    files = [p for p in list((REPO / "src").rglob("*")) + list((REPO / "include").rglob("*"))
             if p.suffix in (".c", ".cpp", ".h", ".hpp", ".inc", ".s") and p.is_file()]
    for p in files:
        rel = p.relative_to(REPO).as_posix()
        g = coarse(group_of(rel))
        text = p.read_text(encoding="utf-8", errors="replace")
        code, com = strip_comments(text)
        G[g]["files"] += 1
        G[g]["lines"] += text.count("\n")
        for key, rx in (("func_", FUNC_ID), ("data_", DATA_ID), ("unk", UNK_ID),
                        ("field", FIELD_ID), ("pad", PAD_ID)):
            hits = rx.findall(code)
            G[g][key] += len(hits)
            uniq[g][key].update(hits)
        G[g]["offset_casts"] += len(OFFSET_CAST.findall(code))
        if rel.startswith("include/") and (PAD_ID.search(code) or UNK_ID.search(code) or FIELD_ID.search(code)):
            G[g]["headers_with_placeholder_members"] += 1
        G[g]["addr_in_comments"] += len(ADDR.findall(com))
        om = owner.get(rel)
        for h in ADDR.findall(code):
            cls, what = classify(int(h, 16), om, mods, sym_index)
            G[g]["addr:" + cls] += 1
            G[g]["addr_code"] += 1
            if len(addr_examples[cls]) < 6:
                addr_examples[cls].append(f"{rel}: 0x{h} -> {what}")

    groups = sorted(G, key=lambda g: -G[g]["addr_code"] - G[g]["func_"] - G[g]["unk"])
    tot = collections.Counter()
    for g in groups:
        tot.update(G[g])
    U = collections.defaultdict(set)
    for g in groups:
        for k, s in uniq[g].items():
            U[k] |= s

    print("## Symbols (config/arm9/**/symbols.txt)\n")
    print("| kind | named | placeholder (func_/data_/unk, mangled too) |\n|---|---:|---:|")
    for kind in ("function", "data", "bss", "label"):
        print(f"| {kind} | {symstat[(kind, False)]:,} | {symstat[(kind, True)]:,} |")
    top = ", ".join(f"{m} {n}" for m, n in unnamed_by_mod.most_common(12))
    print(f"\nunnamed functions by module (top 12): {top}\n")

    cols = ["files", "headers_with_placeholder_members", "func_", "data_", "unk", "field", "pad", "offset_casts", "addr_code",
            "addr:sym-named", "addr:sym-placeh", "addr:in-table", "addr:overlay",
            "addr:main-other", "addr:not-addr", "addr:shared", "addr:tcm", "addr:mmio", "addr_in_comments"]
    print("## Sources (comments stripped; counts are occurrences)\n")
    print("| group | " + " | ".join(c.replace("addr:", "") for c in cols) + " |")
    print("|---|" + "---:|" * len(cols))
    for g in groups + ["TOTAL"]:
        row = tot if g == "TOTAL" else G[g]
        print(f"| {g} | " + " | ".join(f"{row[c]:,}" for c in cols) + " |")
    print("\nunique names in code: " + ", ".join(f"{k} {len(v):,}" for k, v in sorted(U.items())))
    print("\nexamples:")
    for cls, ex in sorted(addr_examples.items()):
        for e in ex[:3]:
            print(f"  [{cls}] {e}")
    if args.json:
        pathlib.Path(args.json).write_text(json.dumps({
            "symbols": {f"{k}:{'placeholder' if ph else 'named'}": v for (k, ph), v in symstat.items()},
            "groups": {g: dict(G[g]) for g in groups}, "total": dict(tot),
            "unique": {k: len(v) for k, v in U.items()}}, indent=1))


if __name__ == "__main__":
    main()
