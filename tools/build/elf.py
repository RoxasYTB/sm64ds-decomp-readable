"""A small ELF32 little-endian object model: read an mwccarm object, change it,
write it back out. Only what relocatable ARM objects use."""
import struct

SHT_NULL, SHT_PROGBITS, SHT_SYMTAB, SHT_STRTAB, SHT_RELA, SHT_NOBITS, SHT_REL = 0, 1, 2, 3, 4, 8, 9
SHF_ALLOC, SHF_EXEC = 0x2, 0x4
SHN_UNDEF, SHN_ABS, SHN_COMMON = 0, 0xFFF1, 0xFFF2
STB_LOCAL, STB_GLOBAL, STB_WEAK = 0, 1, 2
STT_NOTYPE, STT_OBJECT, STT_FUNC, STT_SECTION, STT_FILE = 0, 1, 2, 3, 4


class Section:
    __slots__ = ("name", "type", "flags", "addr", "link", "info", "align", "entsize", "data", "size", "index")

    def __init__(self, name, type, flags, addr, link, info, align, entsize, data, size):
        self.name, self.type, self.flags, self.addr = name, type, flags, addr
        self.link, self.info, self.align, self.entsize = link, info, align, entsize
        self.data, self.size = data, size
        self.index = None

    @property
    def alloc(self):
        return bool(self.flags & SHF_ALLOC)

    def __repr__(self):
        return f"<{self.name} #{self.index} {self.size:#x}>"


class Symbol:
    __slots__ = ("name", "value", "size", "bind", "type", "other", "section", "shndx")

    def __init__(self, name, value, size, bind, type, other, section, shndx):
        self.name, self.value, self.size, self.bind, self.type = name, value, size, bind, type
        self.other, self.section, self.shndx = other, section, shndx

    @property
    def defined(self):
        return self.section is not None or self.shndx in (SHN_ABS, SHN_COMMON)

    def __repr__(self):
        return f"<sym {self.name} {self.section.name if self.section else self.shndx}+{self.value:#x}>"


class Reloc:
    __slots__ = ("offset", "type", "symbol", "addend")

    def __init__(self, offset, type, symbol, addend):
        self.offset, self.type, self.symbol, self.addend = offset, type, symbol, addend

    def __repr__(self):
        return f"<rel {self.offset:#x} t{self.type} {self.symbol.name}{self.addend:+#x}>"


class Object:
    """sections: content sections in file order (no symtab/strtab/rela).
    relocs: {section: [Reloc]}; symbols: list, locals first when written."""

    def __init__(self, header, sections, symbols, relocs, extra):
        self.header, self.sections, self.symbols, self.relocs, self.extra = header, sections, symbols, relocs, extra

    @classmethod
    def read(cls, raw):
        raw = bytes(raw)
        if raw[:4] != b"\x7fELF":
            raise ValueError("not an ELF file")
        header = raw[:52]
        shoff, = struct.unpack_from("<I", raw, 0x20)
        shentsize, shnum, shstrndx = struct.unpack_from("<HHH", raw, 0x2E)
        heads = [struct.unpack_from("<10I", raw, shoff + i * shentsize) for i in range(shnum)]
        shstr = heads[shstrndx]
        strings = raw[shstr[4]:shstr[4] + shstr[5]]

        def cstr(table, off):
            return table[off:table.index(b"\0", off)].decode("latin-1")

        all_secs = []
        for i, h in enumerate(heads):
            name, typ, flags, addr, off, size, link, info, align, entsize = h
            data = b"" if typ in (SHT_NOBITS, SHT_NULL) else raw[off:off + size]
            s = Section(cstr(strings, name), typ, flags, addr, link, info, align, entsize, data, size)
            s.index = i
            all_secs.append(s)
        symtab = next(s for s in all_secs if s.type == SHT_SYMTAB)
        strtab = all_secs[symtab.link].data
        symbols = []
        for i in range(len(symtab.data) // 16):
            name, value, size, info, other, shndx = struct.unpack_from("<IIIBBH", symtab.data, i * 16)
            sec = all_secs[shndx] if 0 < shndx < SHN_ABS - 0x10 + 0x10 and shndx < len(all_secs) else None
            if shndx >= 0xFF00:
                sec = None
            symbols.append(Symbol(cstr(strtab, name), value, size, info >> 4, info & 15, other, sec, shndx))
        relocs, content, extra = {}, [], []
        for s in all_secs[1:]:
            if s.type in (SHT_RELA, SHT_REL):
                target = all_secs[s.info]
                rows = []
                step = 12 if s.type == SHT_RELA else 8
                for j in range(len(s.data) // step):
                    if s.type == SHT_RELA:
                        off, inf, add = struct.unpack_from("<IIi", s.data, j * step)
                    else:
                        (off, inf), add = struct.unpack_from("<II", s.data, j * step), None
                    rows.append(Reloc(off, inf & 0xFF, symbols[inf >> 8], add))
                relocs[target] = (s.type, s.name, rows)
            elif s.type in (SHT_SYMTAB, SHT_STRTAB):
                continue
            else:
                content.append(s)
        obj = cls(header, content, symbols, relocs, extra)
        obj.symtab_info = symtab.info
        return obj

    def symbols_in(self, section):
        return [s for s in self.symbols if s.section is section]

    def write(self):
        secs = [s for s in self.sections]
        locals_ = [s for s in self.symbols if s.bind == STB_LOCAL]
        globals_ = [s for s in self.symbols if s.bind != STB_LOCAL]
        if self.symbols and self.symbols[0].name == "" and self.symbols[0].shndx == 0 and self.symbols[0] in locals_:
            locals_.remove(self.symbols[0])
            null = self.symbols[0]
        else:
            null = Symbol("", 0, 0, 0, 0, 0, None, 0)
        order = [null] + locals_ + globals_
        index_of = {id(s): i for i, s in enumerate(order)}
        # final section list: NULL, .symtab, .strtab, .shstrtab, content (with rela after each)
        layout = [None, "symtab", "strtab", "shstrtab"]
        for s in secs:
            layout.append(s)
            if s in self.relocs:
                layout.append(("rela", s))
        sec_index = {}
        for i, item in enumerate(layout):
            if isinstance(item, Section):
                sec_index[id(item)] = i
        strtab = bytearray(b"\0")
        str_off = {}

        def add_str(table, cache, text):
            if text == "":
                return 0
            if text in cache:
                return cache[text]
            cache[text] = len(table)
            table.extend(text.encode("latin-1") + b"\0")
            return cache[text]

        symdata = bytearray()
        for s in order:
            if s.section is not None:
                shndx = sec_index[id(s.section)]
            elif s.shndx >= 0xFF00:
                shndx = s.shndx
            else:
                shndx = SHN_UNDEF
            symdata += struct.pack("<IIIBBH", add_str(strtab, str_off, s.name), s.value, s.size,
                                   (s.bind << 4) | s.type, s.other, shndx)
        shstr = bytearray(b"\0")
        shstr_off = {}
        heads, blobs = [], []
        for item in layout:
            if item is None:
                heads.append((0, 0, 0, 0, 0, 0, 0, 0)); blobs.append(b""); continue
            if item == "symtab":
                heads.append((add_str(shstr, shstr_off, ".symtab"), SHT_SYMTAB, 0, 0, 2, len(locals_) + 1, 4, 16))
                blobs.append(None); continue
            if item == "strtab":
                heads.append((add_str(shstr, shstr_off, ".strtab"), SHT_STRTAB, 0, 0, 0, 0, 1, 0))
                blobs.append(None); continue
            if item == "shstrtab":
                heads.append((add_str(shstr, shstr_off, ".shstrtab"), SHT_STRTAB, 0, 0, 0, 0, 1, 0))
                blobs.append(None); continue
            if isinstance(item, tuple):
                target = item[1]
                typ, name, rows = self.relocs[target]
                data = bytearray()
                for r in rows:
                    if typ == SHT_RELA:
                        data += struct.pack("<IIi", r.offset, (index_of[id(r.symbol)] << 8) | r.type, r.addend)
                    else:
                        data += struct.pack("<II", r.offset, (index_of[id(r.symbol)] << 8) | r.type)
                heads.append((add_str(shstr, shstr_off, name), typ, 0, 0, 1, sec_index[id(target)], 4,
                              12 if typ == SHT_RELA else 8))
                blobs.append(bytes(data)); continue
            heads.append((add_str(shstr, shstr_off, item.name), item.type, item.flags, item.addr,
                          item.link, item.info, item.align, item.entsize))
            blobs.append(item if item.type == SHT_NOBITS else bytes(item.data))
        blobs[1], blobs[2], blobs[3] = bytes(symdata), bytes(strtab), bytes(shstr)
        out = bytearray(self.header[:52])
        out += b"\0" * ((-len(out)) % 16)
        records = []
        for h, b in zip(heads, blobs):
            if isinstance(b, Section):
                records.append((len(out), b.size))
                continue
            if h[1] == SHT_NULL:
                records.append((0, 0)); continue
            align = max(4, h[6] or 1)
            out += b"\0" * ((-len(out)) % align)
            records.append((len(out), len(b)))
            out += b
        out += b"\0" * ((-len(out)) % 4)
        shoff = len(out)
        for h, (off, size) in zip(heads, records):
            name, typ, flags, addr, link, info, align, entsize = h
            out += struct.pack("<10I", name, typ, flags, addr, off, size, link, info, align, entsize)
        struct.pack_into("<I", out, 0x20, shoff)
        struct.pack_into("<HHH", out, 0x2E, 40, len(heads), 3)
        return bytes(out)
