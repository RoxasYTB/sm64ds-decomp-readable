"""Make the absolute symbol pins of arm9.lcf follow their objects.

`dsd lcf` defines every label that no object exports (a symbol inside a gap object,
or an interior label of a source-built object) as `name = 0x<retail address>;`. That
is right only while every object stays at its retail address. To let code grow or
shrink, each pin is re-expressed against the end of the contribution that holds it:

        obj.o(.sec)
        name = . - 0x<end - addr>;

so the label moves with its object. `. = 0x<addr>;` paddings, if any, become
reservations of the same size (`. = . + 0x<n>;`).

Ported from the co-op's tools/relative_pins.py (same algorithm, same output).
`patch(lcf, map_path, link)` needs the xMAP of a link of the SAME lcf at retail
addresses: it tells which contribution holds each pinned address. `link(lcf) -> elf`
links a copy with a marker after every holder, which gives each holder's real end.
Returns (converted, kept): pins with no holder stay absolute and are listed in kept.
"""
import bisect
import pathlib
import re

from elftools.elf.elffile import ELFFile

PIN = re.compile(r"^(\s+)([A-Za-z_.$@][\w.$@]*) = 0x([0-9a-fA-F]{8});\s*$")
SEC_HDR = re.compile(r"^    (\.[A-Za-z0-9_.]+) : \{")
CONTRIB = re.compile(r"^\s+([^\s()]+\.o)\((\.[A-Za-z0-9_.]+)\)\s*$")
MAP_LINE = re.compile(r"^  ([0-9A-F]{8}) ([0-9A-F]{8}) (\.\S+)\s+(\S+)\t\((\S+\.o)\)")


def contributions(map_path):
    """{output_section: sorted [(start, obj, sec)]} from an mwldarm xMAP."""
    out, cur, prev = {}, None, None
    for line in pathlib.Path(map_path).read_text(encoding="latin-1").splitlines():
        if line.startswith("# ."):
            cur = line[2:].strip()
            out.setdefault(cur, [])
            prev = None
            continue
        m = MAP_LINE.match(line)
        if m and cur:
            key = (m[5], m[3])
            if key != prev:  # a new contribution starts at its first listed row
                out[cur].append((int(m[1], 16), m[5], m[3]))
                prev = key
    for v in out.values():
        v.sort()
    return out


def count_pins(lcf_text):
    """Absolute pins inside output sections (top-level constants are not addresses)."""
    n, sec = 0, None
    for l in lcf_text.splitlines():
        if SEC_HDR.match(l):
            sec = True
        elif l.startswith("    } >"):
            sec = None
        elif sec:
            m = PIN.match(l)
            if m and m[2] != ".":
                n += 1
    return n


def marked(lines):
    """The lcf with `__pinend_<i> = .;` after every contribution line i and
    `__padpre_<i> = .;` before every padding row: symbol rows move nothing."""
    out, sec = [], None
    for i, l in enumerate(lines):
        if SEC_HDR.match(l):
            sec = True
        m = PIN.match(l)
        if m and m[2] == ".":
            out.append(f"        __padpre_{i} = .;")
        out.append(l)
        if sec and CONTRIB.match(l):
            out.append(f"        __pinend_{i} = .;")
    return "\n".join(out) + "\n"


def patch(lcf, map_path, link):
    lcf = pathlib.Path(lcf)
    lines = lcf.read_text(encoding="utf-8").splitlines()
    contribs = contributions(map_path)
    where, sec = {}, None
    for i, l in enumerate(lines):
        m = SEC_HDR.match(l)
        if m:
            sec = m[1]
            continue
        m = CONTRIB.match(l)
        if m and sec:
            where[(sec, m[1], m[2])] = i
    pins, kept, sec = [], [], None   # (line, name, addr, holder line)
    for i, l in enumerate(lines):
        m = SEC_HDR.match(l)
        if m:
            sec = m[1]
            continue
        if l.startswith("    } >"):
            sec = None
            continue
        m = PIN.match(l)
        if not m or sec is None or m[2] == ".":
            continue
        name, addr = m[2], int(m[3], 16)
        lst = [c for c in contribs.get(sec, []) if (sec, c[1], c[2]) in where]
        k = bisect.bisect_right([c[0] for c in lst], addr) - 1
        if k < 0:
            kept.append(name)
            continue
        pins.append((i, name, addr, where[(sec, lst[k][1], lst[k][2])]))
    pads, ends = {}, {}
    for i, l in enumerate(lines):
        m = PIN.match(l)
        if m and m[2] == ".":
            pads[i] = int(m[3], 16)
    elf = link(lcf.with_suffix(".markers.lcf"), marked(lines))
    with open(elf, "rb") as f:
        for sym in ELFFile(f).get_section_by_name(".symtab").iter_symbols():
            if sym.name.startswith("__pinend_"):
                ends[int(sym.name[9:])] = sym["st_value"]
            elif sym.name.startswith("__padpre_"):
                ends[-int(sym.name[9:]) - 1] = sym["st_value"]
    drop, inserts = set(), {}
    for i, name, addr, h in pins:
        if h not in ends:
            kept.append(name)
            continue
        d = ends[h] - addr
        expr = f". - 0x{d:x}" if d >= 0 else f". + 0x{-d:x}"
        inserts.setdefault(h, []).append(f"        {name} = {expr};")
        drop.add(i)
    for i, to in pads.items():
        drop.add(i)
        inserts.setdefault(i, []).append(f"        . = . + 0x{to - ends[-i - 1]:x};")
    out = []
    for i, l in enumerate(lines):
        if i not in drop:
            out.append(l)
        out.extend(inserts.get(i, ()))
    lcf.write_text("\n".join(out) + "\n", encoding="utf-8")
    return len(drop) - len(pads), kept, len(pads)
