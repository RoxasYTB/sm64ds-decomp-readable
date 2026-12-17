#!/usr/bin/env python3
"""Name the module of ambiguous relocations where the symbols settle it.

relocs.txt marks a pointer whose value lies in several overlays (they share
a load address) as module:overlays(a,b,...). The delinker then binds it to
the first overlay listed, which is right only while all of them move by the
same amount. A row is rewritten as module:overlay(N) when exactly one of the
listed overlays has, at that address,
  - an actor profile (g_profile_*), for a data pointer, or
  - a function, for a call.
The bytes of the matching build do not change (same address); ./build.sh
check proves it. Usage: attribute_relocs.py [--write]
"""
import pathlib
import re
import sys

REPO = pathlib.Path(__file__).resolve().parents[2]
ROOT = REPO / "config" / "arm9"
ROW = re.compile(r"^(from:0x\w+ kind:(\S+) to:0x(\w+) )module:overlays\(([\d,]+)\)(.*)$")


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


def owner(kind, to, cands, syms):
    if kind.endswith("call"):
        hit = [n for n in cands if any(k.startswith("function") for _, k in syms[n].get(to, ()))]
    else:
        hit = [n for n in cands if any(s.startswith("g_profile_") for s, _ in syms[n].get(to, ()))]
    return hit[0] if len(hit) == 1 else None


def main():
    write = "--write" in sys.argv[1:]
    syms = overlay_symbols()
    total = named = 0
    for f in [ROOT / "relocs.txt"] + sorted((ROOT / "overlays").glob("ov*/relocs.txt")):
        lines = f.read_text(encoding="utf-8").split("\n")
        changed = False
        for i, l in enumerate(lines):
            m = ROW.match(l)
            if not m:
                continue
            total += 1
            n = owner(m[2], int(m[3], 16), [int(x) for x in m[4].split(",")], syms)
            if n is not None:
                lines[i] = f"{m[1]}module:overlay({n}){m[5]}"
                named += 1
                changed = True
        if changed and write:
            f.write_text("\n".join(lines), encoding="utf-8")
    print(f"{total} ambiguous relocation(s), {named} named by a profile or a function"
          + ("" if write else " (dry run: --write to apply)"))


if __name__ == "__main__":
    main()
