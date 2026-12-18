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

  4. otherwise, by scene: overlays 2, 3, 4 and 7 load at one base (player and
     level code, title and menus, minigame scene, DS Mario Tech demo), and the
     level overlays and actor banks (8 and up) overlap the minigames (5, 6). Level
     code (overlay 2, 8 and up) runs with overlay 2 loaded and never with 3-7; the
     minigames (4-6) run with overlay 4 and never with 2, 3, 7 or the level code.
     The row is named when exactly one listed overlay is left.

The tables are read from the retail main (extracted/arm9_dec.bin). The bytes
of the matching build do not change (same address); ./build.sh check proves
it. Rows inside source-owned sections take the same rules with --sources: the
relocs.txt row and the TU manifest row both get the overlay, and the source's
extern has to name that overlay's symbol (a dsd placeholder of another listed
overlay at the same address is respelled; ./build.sh check refuses any other).
Usage: attribute_relocs.py [--write] [--sources [--leave FILE ...]]
  --leave: source files to leave alone (another brief is editing them).
"""
import json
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


LEVEL_SCENE = 2       # player and level code
MINIGAME_SCENE = 4    # the minigame scene base, dScMgBase_c
SCENE_SWAPPED = {2, 3, 4, 7}
MINIGAMES = {4, 5, 6}


def by_scene(me, cands):
    """The one listed overlay the scene of `me` (an overlay id, None = main) loads."""
    if me is None:
        return None
    if me == LEVEL_SCENE or me >= 8:
        keep = [c for c in cands if not (c in SCENE_SWAPPED - {LEVEL_SCENE} or c in MINIGAMES)]
    elif me in MINIGAMES:
        keep = [c for c in cands if not (c in SCENE_SWAPPED - {MINIGAME_SCENE} or c >= 8)]
    else:
        return None
    return keep[0] if len(keep) == 1 else None


def source_owners(module_dir):
    """[(start, end, source file)] of the sections source files own (delinks.txt)."""
    out, cur = [], None
    for l in (module_dir / "delinks.txt").read_text(encoding="utf-8").splitlines():
        if l and not l[0].isspace():
            cur = l.rstrip(":")
        m = re.match(r"\s+(\.\S+)\s+start:0x(\w+)\s+end:0x(\w+)", l)
        if m and cur:
            out.append((int(m[2], 16), int(m[3], 16), cur))
    return out


PLACEHOLDER = re.compile(r"^(?:data|func)_ov\d{3}_[0-9a-f]{8}$")


def respell_source(path, to, n, cands, syms):
    """In `path`, the dsd placeholder of another listed overlay at `to` -> the name
    overlay n gives that address. Returns the pairs it replaced."""
    mine = [s for s, k in syms[n].get(to, ()) if not s.startswith("$")]
    if not mine:
        return []
    want = mine[0]
    src = REPO / path
    text = src.read_text(encoding="utf-8")
    done = []
    for c in cands:
        if c == n:
            continue
        for s, _ in syms[c].get(to, ()):
            if PLACEHOLDER.match(s) and re.search(rf"\b{s}\b", text):
                text = re.sub(rf"\b{s}\b", want, text)
                done.append((s, want))
    if done:
        src.write_text(text, encoding="utf-8")
    return done


def manifest_rows(module):
    """{(source address, target address): [(manifest path, index)]} of the TU
    manifest relocations that name several overlays."""
    out = {}
    d = REPO / "config" / "tu_manifest.d" / module
    if not d.is_dir():
        return out
    for f in sorted(d.glob("*.json")):
        for i, r in enumerate(json.loads(f.read_text(encoding="utf-8")).get("relocations", [])):
            if str(r.get("target_module", "")).startswith("overlays("):
                out.setdefault((int(r["source"], 16), int(r["target_address"], 16)), []).append((f, i))
    return out


def main():
    write = "--write" in sys.argv[1:]
    sources = "--sources" in sys.argv[1:]
    argv = sys.argv[1:]
    leave = set(argv[argv.index("--leave") + 1:]) if "--leave" in argv else set()
    syms = overlay_symbols()
    level_ov, loaded, coload = level_tables()
    table = symbol_addr("data_02092208")
    total = 0
    how = {"level table": 0, "loaded together": 0, "profile or function": 0, "scene": 0,
           "in source (left)": 0}
    respelled = []
    manifests = {}
    for f in [ROOT / "relocs.txt"] + sorted((ROOT / "overlays").glob("ov*/relocs.txt")):
        me = None if f.parent == ROOT else int(f.parent.name[2:])
        module = "arm9" if me is None else f"ov{me:03d}"
        owned = source_owners(f.parent)
        mrows = manifest_rows(module)
        lines = f.read_text(encoding="utf-8").split("\n")
        changed = False
        for i, l in enumerate(lines):
            m = ROW.match(l)
            if not m:
                continue
            total += 1
            frm, kind, to = int(m[1], 16), m[2], int(m[3], 16)
            owner = next((s for a, b, s in owned if a <= frm < b), None)
            if owner and (not sources or owner in leave):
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
            if n is None:
                n, why = by_scene(me, cands), "scene"
            if n is None:
                if owner:
                    how["in source (left)"] += 1
                continue
            if not syms[n].get(to):
                sys.exit(f"!! {l}: ov{n:03d} has no symbol at 0x{to:08x}")
            lines[i] = f"from:0x{m[1]} kind:{kind} to:0x{m[3]} module:overlay({n}){m[5]}"
            how[why] += 1
            changed = True
            if owner:
                for mf, k in mrows.get((frm, to), ()):
                    manifests.setdefault(mf, []).append((frm, to, f"ov{n:03d}"))
                if write:
                    respelled += [(module, owner, *r) for r in respell_source(owner, to, n, cands, syms)]
        if changed and write:
            f.write_text("\n".join(lines), encoding="utf-8")
    if write:
        for mf, rows in manifests.items():
            # textual, so the rest of the file keeps its spelling
            text = mf.read_text(encoding="utf-8")
            for frm, to, mod in rows:
                pat = re.compile(rf'("source": "0x0*{frm:x}",[^{{}}]*?"target_module": ")'
                                 rf'overlays\([\d,]+\)(",\s*"target_address": "0x0*{to:x}")')
                text, k = pat.subn(rf"\g<1>{mod}\g<2>", text)
                if k != 1:
                    sys.exit(f"!! {mf}: {k} rows from 0x{frm:08x} to 0x{to:08x}")
            mf.write_text(text, encoding="utf-8")
    for module, owner, old, new in sorted(set(respelled)):
        print(f"  {owner}: {old} -> {new}")
        # the TU manifests spell the symbol each relocation names
        for mf in sorted((REPO / "config" / "tu_manifest.d" / module).glob("*.json")):
            text = mf.read_text(encoding="utf-8")
            if f'"symbol": "{old}"' in text:
                mf.write_text(text.replace(f'"symbol": "{old}"', f'"symbol": "{new}"'),
                              encoding="utf-8")
    print(f"{total} ambiguous relocation(s): " + ", ".join(f"{v} {k}" for k, v in how.items())
          + f", {sum(len(v) for v in manifests.values())} manifest row(s)"
          + ("" if write else " (dry run: --write to apply)"))

if __name__ == "__main__":
    main()
