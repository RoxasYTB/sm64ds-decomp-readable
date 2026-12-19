#!/usr/bin/env python3
"""Address literals in the source: the part of the shift to-do list a compiler cannot see.

A number in the code that is a RAM address stays put when the code around it moves.
This scans src/ and include/ (comments stripped) for 7-8 digit hex literals and sorts
them by what the value points at:

  module   main RAM inside the ARM9 modules (0x02004000..0x023bffff): moves with the
           code, so every one is a bug in a shifted build unless it names a register
           or a fixed table on purpose
  tcm      ITCM 0x01ff8000.. / DTCM 0x023c0000..: fixed by the boot code, but the
           linker places what is in them, so they should be link symbols
  shared   the shared area 0x027c0000..0x027fffff and its mirrors: fixed by the
           system, should be HW_* names
  mmio     0x04xxxxxx I/O registers: fixed by the hardware, should be REG_* names
  hw       palette, VRAM, OAM, cartridge (0x05..0x0a): fixed hardware, HW_* names
  other    everything else (flags, fx32 constants, colours...): not an address

The definitions themselves are where those names are made and are counted apart, as
`defs`: a `#define NAME value` in include/nitro/hw/ (`#define REG_X (*(vu16 *)0x04...)`),
and, anywhere, a named definition (a `#define NAME` or an enumerator `NAME = value`) of a
value outside main RAM. Such a value is fixed hardware (a register, a VRAM bank) or no
address at all (a flag bit like 0x04000000, a fixed-point distance like 0x07d00000):
written once under a name, it does not stay put by accident when the code moves. A
named definition in main RAM (`module`) still counts: RAM moves, only a symbol follows it.
A negative literal (`-0x2048000`, a fixed-point coordinate) is never an address and is
not counted.

Address-like numbers in comments are counted too (`comments`): a reader sees them,
the build does not. One is 8 hex digits in main RAM or ITCM, with or without 0x, outside
an identifier; 0x02000000 itself and a value after `&` are masks and do not count.

    python3 tools/modbuild/srcaddr.py [--list CLASS] [--json out.json]
"""
import argparse
import collections
import json
import pathlib
import re

REPO = pathlib.Path(__file__).resolve().parents[2]
ROOTS = ("src", "include")
EXTS = {".c", ".cpp", ".h", ".inc", ".s"}
# owned by another brief tonight (N1: ov007 -> src/game/dsmt), reported apart
OTHER_OWNER = ("src/unnamed/ov007/", "src/game/dsmt/")
DEF_DIRS = ("include/nitro/hw/",)

HEX = re.compile(r"(?<![\w.])0[xX]([0-9a-fA-F]{7,8})(?![\w.])")
# An address in a comment: 8 hex digits in main RAM (0x02000000..0x023fffff) or ITCM
# (0x01ff8000..), with or without 0x, never inside an identifier (func_ov002_020c1e44 is
# a name, counted as one). 7 digits (0x2000000) is a flag, and so is 0x02000000 itself
# or any value after `&`: those are masks, not addresses.
COMMENT_ADDR = re.compile(r"(?<![\w])(?:0[xX])?(02[0-3][0-9a-fA-F]{5}|01[fF][fF][89a-fA-F][0-9a-fA-F]{3})(?![\w])")
MASK_ONLY = {0x02000000}


def comment_addresses(com):
    """The address-like numbers in comment text, by COMMENT_ADDR and its two exceptions."""
    out = []
    for m in COMMENT_ADDR.finditer(com):
        v = int(m[1], 16)
        if v in MASK_ONLY or com[:m.start()].rstrip(" \t(").endswith("&"):
            continue
        out.append(m)
    return out


def classify(v):
    if 0x01FF8000 <= v <= 0x01FFFFFF or 0x023C0000 <= v <= 0x023C3FFF:
        return "tcm"
    if 0x02004000 <= v <= 0x023BFFFF:
        return "module"
    if 0x027C0000 <= v <= 0x027FFFFF or 0x023FF000 <= v <= 0x023FFFFF or 0x02FFF000 <= v <= 0x02FFFFFF:
        return "shared"
    if 0x04000000 <= v <= 0x04FFFFFF:
        return "mmio"
    if 0x05000000 <= v <= 0x0AFFFFFF:
        return "hw"
    return "other"


NAMED_DEF = re.compile(r"^\s*(?:#\s*define\s+[A-Za-z_]\w*\b|[A-Za-z_]\w*\s*=(?!=))")
NEGATIVE = re.compile(r"(?:^|[=(,?:+*/&|<>!~\[{]|return|case)\s*-\s*$")


def site_class(rel, line, m):
    """The class of the hex literal m on this (comment-blanked) code line, or "other"."""
    cls = classify(int(m[1], 16))
    if cls == "other":
        return cls
    if NEGATIVE.search(line[:m.start()]):
        return "other"
    if line.lstrip().startswith("#define") and rel.startswith(DEF_DIRS):
        return "defs"
    if cls != "module" and NAMED_DEF.match(line):
        return "defs"
    return cls


def split_code_comments(text):
    """(code, comments): the text with comments blanked, and the comments alone.
    Strings and char literals are kept in the code (a hex digit in a string is not a
    literal, but none of the address classes appear in strings here)."""
    code, com = [], []
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if c == "/" and i + 1 < n and text[i + 1] == "/":
            j = text.find("\n", i)
            j = n if j < 0 else j
            com.append(text[i:j]); code.append(" " * (j - i)); i = j
        elif c == "/" and i + 1 < n and text[i + 1] == "*":
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            seg = text[i:j]
            com.append(seg); code.append(re.sub(r"[^\n]", " ", seg)); i = j
        elif c in "\"'":
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == "\\" else 1
            code.append(text[i:j + 1]); i = j + 1
        else:
            code.append(c); i += 1
    return "".join(code), "\n".join(com)


def scan(repo=REPO):
    sites = []          # (class, rel, line, value, text)
    comments = collections.Counter()
    for root in ROOTS:
        for p in sorted((repo / root).rglob("*")):
            if p.suffix not in EXTS or not p.is_file():
                continue
            rel = p.relative_to(repo).as_posix()
            if rel.startswith("src/data/"):
                continue
            text = p.read_text(encoding="utf-8", errors="replace")
            code, com = split_code_comments(text)
            owner = "N1" if rel.startswith(OTHER_OWNER) else "self"
            comments[owner] += len(comment_addresses(com))
            lines = code.split("\n")
            for ln, line in enumerate(lines, 1):
                for m in HEX.finditer(line):
                    v = int(m[1], 16)
                    cls = site_class(rel, line, m)
                    if cls == "other":
                        continue
                    sites.append((cls, owner, rel, ln, v, line.strip()))
    return sites, comments


def summary(sites, comments):
    c = collections.Counter((s[1], s[0]) for s in sites)
    out = {}
    for owner in ("self", "N1"):
        out[owner] = {k: c[(owner, k)] for k in ("module", "tcm", "shared", "mmio", "hw", "defs")}
        out[owner]["comments"] = comments[owner]
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--list", help="print the sites of one class (module, tcm, shared, mmio, hw, defs)")
    ap.add_argument("--json")
    args = ap.parse_args()
    sites, comments = scan()
    s = summary(sites, comments)
    for owner, row in s.items():
        name = "this tree" if owner == "self" else "ov007/dsmt (N1)"
        print(f"source address literals, {name}: " + ", ".join(f"{k} {v}" for k, v in row.items()))
    if args.list:
        for cls, owner, rel, ln, v, line in sites:
            if cls == args.list:
                print(f"  {rel}:{ln}: 0x{v:08x}  {line[:110]}")
    if args.json:
        pathlib.Path(args.json).write_text(json.dumps(s, indent=1) + "\n")


if __name__ == "__main__":
    main()
