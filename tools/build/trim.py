"""Fit a compiled object to the address ranges its unit owns in the ROM.

mwccarm emits more than one unit's share: inline functions and vague-linkage
data (RTTI of base classes, inline vtables) land in every object that uses them,
while the ROM holds one copy, in one unit. And the ROM is linked: every word a
relocation fills is known. This step uses both facts.

1. Place. A section holding a symbol the module map names is placed at that
   symbol's ROM address, if the address lies in this unit's range for the
   section's kind. A section with no such name (string literals, `@N` data,
   static locals) is placed through the relocations that point at it: a placed
   section's relocation site has a known ROM address, and the ROM's relocation
   table says which address the word holds. Repeat until nothing moves.
2. Keep what is placed, in address order; drop the rest.
3. Rebind. A relocation whose symbol is no longer defined here imports the
   ROM's own symbol at the address the ROM word holds.
4. Publish. Every ROM symbol whose address falls in a kept section is defined
   here, globally, so the gap objects bind to it.

Every kept section is checked against the ROM bytes (relocated words aside),
and the kept sections must tile the unit's ranges. A unit that does not fit is
an error, never a silent fallback.
"""
import argparse
import bisect
import collections
import pathlib
import re
import struct
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import elf  # noqa: E402
import layout  # noqa: E402

R_ARM_PC24, R_ARM_ABS32 = 1, 2
LINKER_SYMBOL = re.compile(r"^(SDK_\w+|OVERLAY_\d+_ID|(ARM9|ITCM|DTCM|OV\d{3})_\w+)$")
KINDS = (".text", ".rodata", ".data", ".bss", ".init", ".ctor", ".exception", ".exceptix")


class FitError(Exception):
    pass


def align_of(sec):
    return max(4, sec.align or 1)


def first_name(obj, sec):
    for s in obj.symbols_in(sec):
        if s.name and s.type in (elf.STT_FUNC, elf.STT_OBJECT, elf.STT_NOTYPE) and not s.name.startswith("$"):
            yield s


def is_compiler_local(name):
    return name.startswith("@") or name.startswith(".") or "$" in name or name == ""


def masked(data, offsets):
    b = bytearray(data)
    for o in offsets:
        b[o:o + 4] = b"\0\0\0\0"
    return bytes(b)


class Fit:
    def __init__(self, obj, unit):
        self.obj, self.unit, self.mod = obj, unit, unit.module
        self.names = layout.symbols(self.mod)[0]
        self.rom_relocs = layout.relocs(self.mod)
        self.place = {}
        self.kind = {}
        self.why = {}

    def kinds_of(self, sec):
        base = sec.name.split(".", 2)
        family = "." + base[1] if len(base) > 1 else sec.name
        out = []
        for kind, rng in self.unit.ranges.items():
            k = kind.split(".", 2)
            kfam = "." + k[1] if len(k) > 1 else kind
            if kind == sec.name or (family in (".data", ".rodata") and kfam in (".data", ".rodata")):
                out.append((kind, rng))
        return out

    def range_of(self, sec, addr=None):
        for kind, rng in self.kinds_of(sec):
            if addr is None or (rng[0] <= addr and addr + sec.size <= rng[1]):
                return kind, rng
        return None

    def try_place(self, sec, addr, why):
        hit = self.range_of(sec, addr)
        if hit is None:
            return False
        if sec.type == elf.SHT_NOBITS and not hit[0].startswith(".bss"):
            return False
        if sec.type != elf.SHT_NOBITS and hit[0].startswith(".bss"):
            return False
        old = self.place.get(id(sec))
        if old is not None and old != addr:
            raise FitError(f"{sec.name} #{sec.index} placed at {old:#x} and {addr:#x}")
        if old is None:
            self.place[id(sec)] = addr
            self.kind[id(sec)] = hit[0]
            self.why[id(sec)] = why
            return True
        return False

    def run(self):
        obj = self.obj
        secs = [s for s in obj.sections if s.alloc and s.size]
        self.secs = secs
        self.place_by_name(secs, functions=True)
        self.propagate(secs)
        self.place_by_name(secs, functions=False)
        self.propagate(secs)
        self.fill_gaps()
        self.pad_edges()
        self.check_tiling()
        return self

    def pad_edges(self):
        for kind, (lo, hi) in self.unit.ranges.items():
            kept = sorted(((self.place[id(s)], s) for s in self.secs if self.kind.get(id(s)) == kind),
                          key=lambda x: (x[0], x[1].index))
            if not kept or kept[0][1].type == elf.SHT_NOBITS:
                continue
            first_addr, first = kept[0]
            if 0 < first_addr - lo < 4:
                k = first_addr - lo
                self.extend(first, layout.rom_bytes(self.mod, lo, k), front=True)
                self.place[id(first)] = lo
            last_addr, last = kept[-1]
            end = self.place[id(last)] + last.size
            if 0 < hi - end < 4:
                tail = layout.rom_bytes(self.mod, end, hi - end)
                if tail is not None and any(tail):
                    self.extend(last, tail, front=False)

    def extend(self, sec, blob, front):
        if blob is None:
            raise FitError(f"{sec.name}: no ROM bytes to pad #{sec.index}")
        k = len(blob)
        sec.data = (blob + bytes(sec.data)) if front else (bytes(sec.data) + blob)
        sec.size += k
        sec.align = min(sec.align, 4) or 1
        if front:
            for s in self.obj.symbols_in(sec):
                s.value += k
            for r in self.obj.relocs.get(sec, (0, 0, []))[2]:
                r.offset += k

    def place_by_name(self, secs, functions):
        obj = self.obj
        for sec in secs:
            if not self.kinds_of(sec) or id(sec) in self.place:
                continue
            for s in first_name(obj, sec):
                if is_compiler_local(s.name) or (s.type == elf.STT_FUNC) != functions:
                    continue
                rom = self.names.get(s.name)
                if rom is None:
                    continue
                for bias in ((0, 8) if s.name.startswith("_ZTV") else (0,)):
                    addr = rom.addr - bias - s.value
                    if self.matches(sec, addr) and self.try_place(sec, addr, "name"):
                        break
                if id(sec) in self.place:
                    break

    def matches(self, sec, addr):
        if self.range_of(sec, addr) is None:
            return False
        if sec.type == elf.SHT_NOBITS:
            return True
        rom = layout.rom_bytes(self.mod, addr, sec.size)
        rel = [r.offset for r in self.obj.relocs.get(sec, (0, 0, []))[2]]
        return rom is not None and masked(rom, rel) == masked(sec.data, rel)

    def propagate(self, secs):
        obj = self.obj
        changed = True
        while changed:
            changed = False
            for sec in secs:
                base = self.place.get(id(sec))
                if base is None or sec not in obj.relocs:
                    continue
                for r in obj.relocs[sec][2]:
                    t = r.symbol.section
                    if t is None or id(t) in self.place or not t.alloc:
                        continue
                    rr = self.rom_relocs.get(base + r.offset)
                    if rr is None or self.mod not in rr[2]:
                        continue
                    if r.type == R_ARM_ABS32:
                        target = rr[1] - r.symbol.value - r.addend
                    elif r.type == R_ARM_PC24:
                        target = rr[1] - r.symbol.value
                    else:
                        continue
                    if self.try_place(t, target, "reloc"):
                        changed = True

    def fill_gaps(self):
        for kind, (lo, hi) in self.unit.ranges.items():
            placed = sorted(((self.place[id(s)], s) for s in self.secs
                             if self.kind.get(id(s)) == kind), key=lambda x: (x[0], x[1].index))
            loose = [s for s in self.secs if id(s) not in self.place
                     and any(k == kind for k, _ in self.kinds_of(s))
                     and (s.type == elf.SHT_NOBITS) == kind.startswith(".bss")
                     and not any(n.name in self.names for n in first_name(self.obj, s)
                                 if not is_compiler_local(n.name))]
            if not loose:
                continue
            cursor, gaps = lo, []
            for addr, s in placed:
                if addr > cursor:
                    gaps.append((cursor, addr))
                cursor = max(cursor, addr + s.size)
            if cursor < hi:
                gaps.append((cursor, hi))
            for g0, g1 in gaps:
                at = g0
                for s in list(loose):
                    a = at + (-at % align_of(s))
                    if a + s.size > g1:
                        continue
                    if s.type != elf.SHT_NOBITS:
                        rom = layout.rom_bytes(self.mod, a, s.size)
                        rel = [r.offset for r in self.obj.relocs.get(s, (0, 0, []))[2]]
                        if rom is None or masked(rom, rel) != masked(s.data, rel):
                            continue
                    self.place[id(s)] = a
                    self.kind[id(s)] = kind
                    self.why[id(s)] = "gap"
                    loose.remove(s)
                    at = a + s.size

    def check_tiling(self):
        for kind, (lo, hi) in self.unit.ranges.items():
            kept = sorted(((self.place[id(s)], s) for s in self.secs if self.kind.get(id(s)) == kind), key=lambda x: (x[0], x[1].index))
            cursor = lo
            for addr, s in kept:
                if addr < cursor:
                    raise FitError(f"{kind}: #{s.index} at {addr:#x} overlaps (cursor {cursor:#x})")
                if addr != cursor + (-cursor % align_of(s)):
                    raise FitError(f"{kind}: #{s.index} at {addr:#x}, the linker puts it at "
                                   f"{cursor + (-cursor % align_of(s)):#x}")
                if s.type != elf.SHT_NOBITS:
                    rom = layout.rom_bytes(self.mod, addr, s.size)
                    rel = [r.offset for r in self.obj.relocs.get(s, (0, 0, []))[2]]
                    if rom is None or masked(rom, rel) != masked(s.data, rel):
                        raise FitError(f"{kind}: #{s.index} bytes differ from the ROM at {addr:#x}")
                cursor = addr + s.size
            tail = layout.rom_bytes(self.mod, cursor, hi - cursor)
            if hi - cursor >= 4 and kept and not (hi - cursor < 32 and (tail is None or not any(tail))):
                raise FitError(f"{kind}: {hi - cursor:#x} bytes left at {cursor:#x}..{hi:#x}")
            if not kept and hi > lo:
                raise FitError(f"{kind}: nothing fits {lo:#x}..{hi:#x}")


def rom_symbol_for(mod_set, target):
    for m in mod_set:
        s = layout.symbol_at(m, target, exact=True)
        if s is not None:
            return m, s
    for m in mod_set:
        s = layout.symbol_at(m, target)
        if s is not None:
            return m, s
    return None, None


def apply(obj, fit):
    place = fit.place
    kept = [s for s in obj.sections if (not s.alloc) or (s.size and id(s) in place)]
    kept_ids = {id(s) for s in kept}
    alloc_kept = [s for s in kept if s.alloc]
    others = [s for s in kept if not s.alloc]
    for s in alloc_kept:
        s.name = fit.kind[id(s)]
    alloc_kept.sort(key=lambda s: place[id(s)])
    obj.sections = others + alloc_kept
    names = fit.names
    imports = {}

    def import_symbol(name):
        if name not in imports:
            sym = elf.Symbol(name, 0, 0, elf.STB_GLOBAL, elf.STT_NOTYPE, 0, None, elf.SHN_UNDEF)
            imports[name] = sym
        return imports[name]

    existing_undef = {s.name: s for s in obj.symbols if not s.defined and s.name}
    imports.update(existing_undef)
    delta = {}
    for s in obj.symbols:
        if s.section is not None and id(s.section) in kept_ids and s.section.alloc and s.bind != elf.STB_LOCAL:
            rom = names.get(s.name)
            if rom is not None:
                d = rom.addr - (place[id(s.section)] + s.value)
                if d:
                    if not (0 <= s.value + d <= s.section.size):
                        raise FitError(f"{s.name}: ROM address outside its section")
                    delta[id(s)] = d
    for sec in list(obj.relocs):
        if id(sec) not in kept_ids:
            del obj.relocs[sec]
            continue
        typ, rname, rows = obj.relocs[sec]
        base = place.get(id(sec))
        for r in rows:
            sym = r.symbol
            if sym.section is not None and id(sym.section) in kept_ids:
                if id(sym) in delta:
                    r.addend -= delta[id(sym)]
                continue
            if sym.section is None and not sym.defined and sym.name and not is_compiler_local(sym.name):
                if LINKER_SYMBOL.match(sym.name) or layout.all_symbol_names().get(sym.name) or base is None or \
                        fit.rom_relocs.get(base + r.offset) is None:
                    continue
            if sym.name and not is_compiler_local(sym.name) and sym.bind != elf.STB_LOCAL and \
                    layout.all_symbol_names().get(sym.name):
                r.symbol = import_symbol(sym.name)
                continue
            rr = fit.rom_relocs.get(base + r.offset) if base is not None else None
            if rr is None:
                raise FitError(f"{sec.name}+{r.offset:#x}: {sym.name or '?'} is dropped and the ROM has no relocation there")
            mod, rom = rom_symbol_for(rr[2], rr[1])
            if rom is None:
                raise FitError(f"{sec.name}+{r.offset:#x}: no ROM symbol at {rr[1]:#x}")
            if sym.section is None and sym.name and not is_compiler_local(sym.name) and sym.bind != elf.STB_LOCAL:
                fit.unknown_names.add(sym.name)
                fit.bound[sym.name] = rom.name
            r.symbol = import_symbol(rom.name)
            if r.type == R_ARM_ABS32:
                r.addend = rr[1] - rom.addr
    for sec, (typ, rname, rows) in obj.relocs.items():
        base = place.get(id(sec))
        for r in rows:
            if r.type != R_ARM_ABS32 or not r.symbol.name.startswith("_ZTV") or r.symbol.defined:
                continue
            rr = fit.rom_relocs.get(base + r.offset)
            homes = layout.all_symbol_names().get(r.symbol.name)
            if rr and homes and homes[0][1].addr + r.addend - 8 == rr[1]:
                r.addend -= 8
    for s in obj.symbols:
        if id(s) in delta:
            s.value += delta[id(s)]
    keep_syms = []
    defined_names = set()
    for s in obj.symbols:
        if s.section is not None and s.section.alloc and id(s.section) not in kept_ids:
            continue
        if not s.defined and s.name and s.name in imports and imports[s.name] is not s:
            continue
        keep_syms.append(s)
        if s.defined and s.name:
            defined_names.add(s.name)
    for name, sym in imports.items():
        if sym not in keep_syms and name not in defined_names:
            keep_syms.append(sym)
    by_sec_addr = []
    for sec in alloc_kept:
        by_sec_addr.append((place[id(sec)], place[id(sec)] + sec.size, sec))
    by_sec_addr.sort(key=lambda x: x[0])
    starts = [a for a, _, _ in by_sec_addr]
    published = 0
    for name, rom in names.items():
        i = bisect.bisect_right(starts, rom.addr) - 1
        if i < 0:
            continue
        lo, hi, sec = by_sec_addr[i]
        if not (lo <= rom.addr < hi or (rom.addr == hi and False)):
            continue
        offset = rom.addr - lo
        same = [s for s in keep_syms if s.name == name]
        if any(s.defined and s.section is sec and s.value == offset for s in same):
            for s in same:
                if s.defined and s.section is sec and s.value == offset:
                    s.bind = elf.STB_GLOBAL
            continue
        for s in same:
            if s.defined:
                s.name = s.name + "~"
            else:
                for target_rows in obj.relocs.values():
                    for r in target_rows[2]:
                        if r.symbol is s:
                            r.symbol = None
        typ = elf.STT_FUNC if rom.kind == "function" else elf.STT_OBJECT
        new = elf.Symbol(name, offset, 0, elf.STB_GLOBAL, typ, 0, sec, 1)
        for target_rows in obj.relocs.values():
            for r in target_rows[2]:
                if r.symbol is None:
                    r.symbol = new
        keep_syms = [s for s in keep_syms if s.defined or s.name != name]
        keep_syms.append(new)
        published += 1
    obj.symbols = keep_syms
    return published


def differs_from_stock(unit, raw):
    stock = (layout.REPO / "build" / "obj" / unit.path).with_suffix(".o")
    return not stock.is_file() or stock.read_bytes() != raw


def fit_object(raw, unit, relaxed=False):
    if relaxed:
        return fit_relaxed(raw, unit)
    obj = elf.Object.read(raw)
    fit = Fit(obj, unit).run()
    fit.unknown_names, fit.bound = set(), {}
    published = apply(obj, fit)
    return obj.write(), fit, published


def section_family(sec):
    if sec.type == elf.SHT_NOBITS:
        return ".bss"
    if sec.flags & 4:
        return ".text"
    return ".data" if sec.flags & 1 else ".rodata"


def fit_relaxed(raw, unit):
    """An object compiled differently from the stock one (mod --opt): its bytes cannot
    match the ROM, so it is cut by name instead. The stock object, fitted the usual
    way, says which of its sections belong to the unit and in what order; a section
    of this object is kept when it defines one of those names, or when a kept section
    refers to it, and follows the section that refers to it first."""
    stock = elf.Object.read((layout.REPO / "build" / "obj" / unit.path).with_suffix(".o").read_bytes())
    sfit = Fit(stock, unit).run()
    sfit.unknown_names, sfit.bound = set(), {}
    apply(stock, sfit)
    where = {}
    for sym in stock.symbols:
        if sym.defined and sym.section is not None and sym.section.alloc and sym.name and \
                not is_compiler_local(sym.name):
            where.setdefault(sym.name, (sfit.place[id(sym.section)] + sym.value, sym.section.name, sym))
    obj = elf.Object.read(raw)
    key, kind = {}, {}
    for sec in obj.sections:
        if not sec.alloc or not sec.size:
            continue
        hits = [where[s.name] for s in first_name(obj, sec) if s.name in where and s.defined]
        if hits:
            addr, k, _ = min(hits, key=lambda h: h[0])
            key[id(sec)], kind[id(sec)] = (addr, 0), k
    ranges = list(unit.ranges)
    queue = [sec for sec in obj.sections if id(sec) in key]
    while queue:
        sec = queue.pop(0)
        rows = obj.relocs.get(sec, (0, 0, []))[2]
        for n, r in enumerate(rows):
            t = r.symbol.section if r.symbol is not None else None
            if t is None or not t.alloc or id(t) in key or not t.size:
                continue
            if r.symbol.name and not is_compiler_local(r.symbol.name) and r.symbol.bind != elf.STB_LOCAL \
                    and layout.all_symbol_names().get(r.symbol.name) and r.symbol.name not in where:
                continue
            fam = section_family(t)
            k = next((x for x in ranges if x.startswith(fam)), None) or \
                next((x for x in ranges if fam in (".data", ".rodata") and x.startswith((".data", ".rodata"))), None)
            if k is None:
                raise FitError(f"{unit.path}: no {fam} range for #{t.index}, which {sec.name} needs")
            key[id(t)], kind[id(t)] = (key[id(sec)][0], key[id(sec)][1] + 1 + n), k
            queue.append(t)
    kept = [s for s in obj.sections if s.alloc and id(s) in key]
    kept_ids = {id(s) for s in kept}
    for s in kept:
        s.name = kind[id(s)]
    kept.sort(key=lambda s: (key[id(s)], s.index))
    obj.sections = [s for s in obj.sections if not s.alloc] + kept
    imports = {s.name: s for s in obj.symbols if not s.defined and s.name}
    for sec in list(obj.relocs):
        if id(sec) not in kept_ids:
            del obj.relocs[sec]
            continue
        for r in obj.relocs[sec][2]:
            sym = r.symbol
            if sym.section is not None and id(sym.section) in kept_ids:
                continue
            name = sfit.bound.get(sym.name, sym.name)
            if not name or is_compiler_local(name):
                raise FitError(f"{unit.path}: {sec.name}+{r.offset:#x} refers to a dropped local")
            if name not in imports:
                imports[name] = elf.Symbol(name, 0, 0, elf.STB_GLOBAL, elf.STT_NOTYPE, 0, None, elf.SHN_UNDEF)
            r.symbol = imports[name]
    syms = [s for s in obj.symbols if s.section is None or not s.section.alloc or id(s.section) in kept_ids]
    syms = [s for s in syms if s.defined or s is imports.get(s.name)]
    defined = {s.name for s in syms if s.defined and s.name}
    syms += [s for n, s in imports.items() if s not in syms and n not in defined]
    published = 0
    by_first = {}
    for sec in kept:
        for s in first_name(obj, sec):
            if s.name in where:
                by_first.setdefault(id(where[s.name][2].section), (sec, where[s.name][2].value - s.value))
    for name, (addr, k, ssym) in where.items():
        if name in defined:
            continue
        hit = by_first.get(id(ssym.section))
        if hit is None or hit[0].size != ssym.section.size:
            continue
        typ = ssym.type if ssym.type in (elf.STT_FUNC, elf.STT_OBJECT) else elf.STT_NOTYPE
        syms.append(elf.Symbol(name, ssym.value - hit[1], 0, elf.STB_GLOBAL, typ, 0, hit[0], 1))
        defined.add(name)
        published += 1
    local_def = {s.name: s for s in syms if s.defined and s.name}
    for sec in kept:
        for r in obj.relocs.get(sec, (0, 0, []))[2]:
            if not r.symbol.defined and r.symbol.name in local_def:
                r.symbol = local_def[r.symbol.name]
    obj.symbols = [s for s in syms if s.defined or s.name not in defined]
    return obj.write(), sfit, published


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("paths", nargs="*")
    ap.add_argument("--obj", default=str(layout.REPO / "build" / "obj"))
    ap.add_argument("--out", default=str(layout.REPO / "build"))
    a = ap.parse_args()
    units = {u.path: u for u in layout.units()}
    errors = 0
    for rel in a.paths or list(units):
        u = units[rel]
        src = pathlib.Path(a.obj) / pathlib.Path(rel).with_suffix(".o")
        try:
            out, fit, pub = fit_object(src.read_bytes(), u)
        except FitError as e:
            errors += 1
            print(f"!! {rel}: {e}")
            continue
        dst = pathlib.Path(a.out) / pathlib.Path(rel).with_suffix(".o")
        dst.parent.mkdir(parents=True, exist_ok=True)
        dst.write_bytes(out)
    print(f"trim: {len(a.paths or units) - errors} fitted, {errors} failed")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
