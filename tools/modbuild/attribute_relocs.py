#!/usr/bin/env python3
"""Name the overlay of ambiguous relocations where the game settles it.

relocs.txt marks a pointer whose value lies in several overlays (they share
a load address) as module:overlays(a,b,...). The delinker then binds it to
the first overlay listed, which is right only while all of them move by the
same amount. A row becomes module:overlay(N) when one overlay is certain:

  1. the level table (data_02092208, one LevelInfo per level): entry i points
     into level i's overlay, sLevelOverlayIds[i];
  2. from an overlay the game loads for some levels only (a level overlay or
     an actor bank, sLevelActorBanks/sActorBankOverlayIds): exactly one
     listed overlay is loaded with it in one of those levels;
  3. otherwise, outside the level overlays: exactly one listed overlay has an
     actor profile (g_profile_*, for a data pointer) or a function (for a
     call) at that address. ACTOR_SPAWN_TABLE is the bulk of these.

The tables are read from the retail main (extracted/arm9_dec.bin). The bytes
of the matching build do not change (same address); ./build.sh check proves
it. Rows inside source-owned sections are left alone: there the name the
source uses decides (the audit lists the ones at risk).
Usage: attribute_relocs.py [--write]
"""
import pathlib
import re
import struct
import sys

REPO = pathlib.Path(__file__).resolve().parents[2]
ROOT = REPO / "config" / "arm9"
ROW = re.compile(r"^from:0x(\w+) kind:(\S+) to:0x(\w+) module:overlays\(([\d,]+)\)(.*)$")
MAIN_BASE = 0x02004000
LEVELS = 52
BANK_SLOTS = 7


def symbol_addr(name):
    for l in (ROOT / "symbols.txt").read_text(encoding="utf-8").splitlines():
        p = l.split()
        if p and p[0] == name:
            return int(re.search(r"addr:0x(\w+)", l)[1], 16)
    sys.exit(f"!! {name} not in config/arm9/symbols.txt")


def level_tables():
    """{level: overlay} and {overlay: {levels it is loaded in}}."""
    main = (REPO / "extracted" / "arm9_dec.bin").read_bytes()
    at = lambda name: symbol_addr(name) - MAIN_BASE
    level_ov = struct.unpack_from(f"<{LEVELS}i", main, at("sLevelOverlayIds"))
    bank_ov = [struct.unpack_from("<7I", main, at("sActorBankOverlayIds") + 28 * s) for s in range(BANK_SLOTS)]
    banks = at("sLevelActorBanks")
    loaded = {}
    for lv in range(LEVELS):
        ovs = {level_ov[lv]} if level_ov[lv] != -1 else set()
        for s in range(BANK_SLOTS):
            v = main[banks + BANK_SLOTS * lv + s]
            if v:
                ovs.add(bank_ov[s][v])
        for o in ovs:
            loaded.setdefault(o, set()).add(lv)
    coload = {lv: {o for o, lvs in loaded.items() if lv in lvs} for lv in range(LEVELS)}
    return level_ov, loaded, coload


def overlay_symbols():
    out = {}
    for p in (ROOT / "overlays").iterdir():
        d = {}
        for l in (p / "symbols.txt").read_text(encoding="utf-8").splitlines():
            m = re.search(r"kind:(\S+).*addr:0x(\w+)", l)
            if m:
                d.setdefault(int(m[2], 16), []).append((l.split()[0], m[1]))
        out[int(p.name[2:])] = d
    return out


def source_ranges(module_dir):
    """(start, end) of the sections that source files own (delinks.txt): their
    relocations come from the names the source uses, not from relocs.txt."""
    out, cur = [], None
    for l in (module_dir / "delinks.txt").read_text(encoding="utf-8").splitlines():
        if l and not l[0].isspace():
            cur = l
        m = re.match(r"\s+(\.\S+)\s+start:0x(\w+)\s+end:0x(\w+)", l)
        if m and cur:
            out.append((int(m[2], 16), int(m[3], 16)))
    return out


def by_symbol(kind, to, cands, syms):
    if kind.endswith("call"):
        hit = [n for n in cands if any(k.startswith("function") for _, k in syms[n].get(to, ()))]
    else:
        hit = [n for n in cands if any(s.startswith("g_profile_") for s, _ in syms[n].get(to, ()))]
    return hit[0] if len(hit) == 1 else None


def main():
    write = "--write" in sys.argv[1:]
    syms = overlay_symbols()
    level_ov, loaded, coload = level_tables()
    table = symbol_addr("data_02092208")
    total = 0
    how = {"level table": 0, "loaded together": 0, "profile or function": 0, "in source (left)": 0}
    for f in [ROOT / "relocs.txt"] + sorted((ROOT / "overlays").glob("ov*/relocs.txt")):
        me = None if f.parent == ROOT else int(f.parent.name[2:])
        owned = source_ranges(f.parent)
        lines = f.read_text(encoding="utf-8").split("\n")
        changed = False
        for i, l in enumerate(lines):
            m = ROW.match(l)
            if not m:
                continue
            total += 1
            frm, kind, to = int(m[1], 16), m[2], int(m[3], 16)
            if any(a <= frm < b for a, b in owned):
                how["in source (left)"] += 1
                continue
            cands = [int(x) for x in m[4].split(",")]
            n = None
            if me is None and table <= frm < table + 4 * LEVELS:
                n, why = level_ov[(frm - table) // 4], "level table"
                if n not in cands:
                    sys.exit(f"!! {l}: level {(frm - table) // 4} loads ov{n:03d}, not listed")
            elif me in loaded:
                both = {o for lv in loaded[me] for o in coload[lv]} & set(cands)
                if len(both) == 1:
                    n, why = both.pop(), "loaded together"
            else:
                n, why = by_symbol(kind, to, cands, syms), "profile or function"
            if n is not None:
                lines[i] = f"from:0x{m[1]} kind:{kind} to:0x{m[3]} module:overlay({n}){m[5]}"
                how[why] += 1
                changed = True
        if changed and write:
            f.write_text("\n".join(lines), encoding="utf-8")
    print(f"{total} ambiguous relocation(s): " + ", ".join(f"{v} {k}" for k, v in how.items())
          + ("" if write else " (dry run: --write to apply)"))


if __name__ == "__main__":
    main()
