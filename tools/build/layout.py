"""The module map of the ROM: which source owns which address ranges, and the
symbol and relocation tables every module carries under config/rom/<module>/."""
import functools
import pathlib
import re

REPO = pathlib.Path(__file__).resolve().parents[2]
CONFIG = REPO / "config" / "rom"
UNITS, LABELS, POINTERS = "units.txt", "labels.txt", "pointers.txt"


def module_dirs():
    for name in ("main", "itcm", "dtcm"):
        yield name, CONFIG / name
    for d in sorted(CONFIG.glob("ov*")):
        if d.is_dir():
            yield d.name, d


class Unit:
    __slots__ = ("path", "module", "ranges", "complete")

    def __init__(self, path, module):
        self.path, self.module, self.ranges, self.complete = path, module, {}, False

    def owns(self, addr):
        return any(lo <= addr < hi for lo, hi in self.ranges.values())

    def __repr__(self):
        return f"Unit({self.path}@{self.module})"


RANGE = re.compile(r"^\s+(\.[\w.]+)\s+start:0x([0-9a-fA-F]+)\s+end:0x([0-9a-fA-F]+)")


@functools.lru_cache(None)
def units():
    out = []
    for mod, d in module_dirs():
        cur = None
        f = d / UNITS
        if not f.is_file():
            continue
        for line in f.read_text(encoding="utf-8").splitlines():
            if line and not line[0].isspace() and line.endswith(":"):
                cur = Unit(line[:-1], mod)
                out.append(cur)
            elif cur is not None:
                m = RANGE.match(line)
                if m:
                    cur.ranges[m.group(1)] = (int(m.group(2), 16), int(m.group(3), 16))
                elif line.strip() == "complete":
                    cur.complete = True
    return tuple(out)


@functools.lru_cache(None)
def module_sections(mod):
    d = dict(module_dirs())[mod]
    out = {}
    for line in (d / UNITS).read_text(encoding="utf-8").splitlines():
        if line and not line[0].isspace():
            break
        m = RANGE.match(line)
        if m:
            out[m.group(1)] = (int(m.group(2), 16), int(m.group(3), 16))
    return out


class Sym:
    __slots__ = ("name", "kind", "addr", "size", "thumb", "local")

    def __init__(self, name, kind, addr, size, thumb, local):
        self.name, self.kind, self.addr, self.size, self.thumb, self.local = \
            name, kind, addr, size, thumb, local


SYM = re.compile(r"^(\S+)\s+kind:(\w+)(?:\(([^)]*)\))?\s+addr:0x([0-9a-fA-F]+)(.*)$")


@functools.lru_cache(None)
def symbols(mod):
    d = dict(module_dirs())[mod]
    by_name, by_addr = {}, {}
    for line in (d / LABELS).read_text(encoding="utf-8").splitlines():
        m = SYM.match(line)
        if not m:
            continue
        name, kind, attrs, addr, rest = m.groups()
        attrs = attrs or ""
        size = re.search(r"size=0x([0-9a-fA-F]+)", attrs)
        s = Sym(name, kind, int(addr, 16), int(size.group(1), 16) if size else None,
                "thumb" in attrs, "local" in rest)
        by_name.setdefault(name, s)
        by_addr.setdefault(s.addr, []).append(s)
    return by_name, by_addr


@functools.lru_cache(None)
def all_symbol_names():
    out = {}
    for mod, _ in module_dirs():
        if (dict(module_dirs())[mod] / LABELS).is_file():
            for name, s in symbols(mod)[0].items():
                out.setdefault(name, []).append((mod, s))
    return out


EXTRACTED = REPO / "extracted" / "dsd"


@functools.lru_cache(None)
def image(mod):
    """(base address, bytes) of a module as the cartridge loads it."""
    if mod in ("main", "itcm", "dtcm"):
        name = "arm9" if mod == "main" else mod
        meta = (EXTRACTED / "arm9" / f"{name}.yaml").read_text()
        base = int(re.search(r"base_address:\s*(\d+)", meta).group(1))
        return base, (EXTRACTED / "arm9" / f"{name}.bin").read_bytes()
    meta = (EXTRACTED / "arm9_overlays" / "overlays.yaml").read_text()
    ident = int(mod[2:])
    block = re.search(rf"- id: {ident}\n((?:    .*\n)+)", meta).group(1)
    base = int(re.search(r"base_address:\s*(\d+)", block).group(1))
    return base, (EXTRACTED / "arm9_overlays" / f"{mod}.bin").read_bytes()


def rom_bytes(mod, addr, size):
    base, blob = image(mod)
    off = addr - base
    if off < 0 or off + size > len(blob):
        return None
    return blob[off:off + size]


def module_of_spec(spec):
    if spec == "main":
        return ("main",)
    if spec in ("itcm", "dtcm"):
        return (spec,)
    m = re.match(r"overlays?\(([\d,\s]+)\)", spec)
    if m:
        return tuple("ov%03d" % int(x) for x in m.group(1).split(","))
    return ()


RELOC = re.compile(r"^from:0x([0-9a-fA-F]+)\s+kind:(\S+)\s+to:0x([0-9a-fA-F]+)(?:\s+add:(-?0x[0-9a-fA-F]+|-?\d+))?\s+module:(\S+)")


@functools.lru_cache(None)
def relocs(mod):
    d = dict(module_dirs())[mod]
    out = {}
    f = d / POINTERS
    if not f.is_file():
        return out
    for line in f.read_text(encoding="utf-8").splitlines():
        m = RELOC.match(line)
        if m:
            out[int(m.group(1), 16)] = (m.group(2), int(m.group(3), 16), module_of_spec(m.group(5)))
    return out


@functools.lru_cache(None)
def sorted_symbols(mod):
    import bisect  # noqa: F401
    rows = sorted(((s.addr, s) for s in symbols(mod)[0].values()), key=lambda x: x[0])
    return [a for a, _ in rows], [s for _, s in rows]


def symbol_at(mod, addr, exact=False):
    """The symbol of `mod` that starts at addr, else the one whose extent holds it."""
    import bisect
    starts = symbols(mod)[1].get(addr)
    if starts:
        prefer = [s for s in starts if not s.local] or starts
        return prefer[0]
    if exact:
        return None
    addrs, syms = sorted_symbols(mod)
    i = bisect.bisect_right(addrs, addr) - 1
    while i >= 0:
        s = syms[i]
        if s.size and s.addr <= addr < s.addr + s.size:
            return s
        if addr - s.addr > 0x10000:
            break
        i -= 1
    return None
