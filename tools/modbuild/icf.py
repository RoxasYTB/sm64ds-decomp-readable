#!/usr/bin/env python3
"""Intra-module Identical Code Folding (ICF) for the `mod --opt` target.

Operates on copies of `build/src/*.o` before mwldarm links them:
  * Groups eligible `.text` sections within each memory region (ARM9, ITCM, OVnnn)
    by exact (mode, alignment, machine-code bytes, normalized relocations).
  * Folds duplicates onto one canonical section in the same region:
      - In the duplicate `.o`: empties the duplicate `.text` section (and its
        relocation section) and turns its `STT_FUNC` symbol into `SHN_UNDEF`
        (or aliases it directly if canonical is in the same `.o`).
      - In the canonical `.o`: appends a global `STT_FUNC` alias with the
        duplicate's symbol name pointing to the canonical section at offset 0.
  * Never touches `delinks/*.o`, boot objects (up to `crt0_cp15_setup.o`), or any `.o`
    whose `.text` contribution carries a relative pin in `reloc.lcf`.
  * Writes only modified `.o` copies under `out_dir` and emits an updated
    `objects.txt`, leaving `build/src/*.o` untouched.
"""
import collections
import pathlib
import re
import struct

SHT_PROGBITS = 1
SHT_SYMTAB = 2
SHT_STRTAB = 3
SHT_RELA = 4
SHT_REL = 9

SHF_EXECINSTR = 4

STB_LOCAL = 0
STB_GLOBAL = 1
STB_WEAK = 2

STT_FUNC = 2
STT_SECTION = 3

SHN_UNDEF = 0
SHN_ABS = 0xFFF1
SHN_COMMON = 0xFFF2

EHDR_FMT = "<16sHHIIIIIHHHHHH"
EHDR_SIZE = struct.calcsize(EHDR_FMT)
SHDR_FMT = "<IIIIIIIIII"
SHDR_SIZE = struct.calcsize(SHDR_FMT)
SYM_FMT = "<IIIBBH"
SYM_SIZE = struct.calcsize(SYM_FMT)
REL_FMT = "<II"
REL_SIZE = struct.calcsize(REL_FMT)
RELA_FMT = "<IIi"
RELA_SIZE = struct.calcsize(RELA_FMT)

SEC_HDR_RE = re.compile(r"^    (\.[A-Za-z0-9_.]+) : \{")
SEC_END_RE = re.compile(r"^    \} > (\S+)")
CONTRIB_RE = re.compile(r"^\s+([^\s()]+\.o)\((\.[A-Za-z0-9_.]+)\)\s*$")
ASSIGN_RE = re.compile(r"^\s+[A-Za-z_.$@][\w.$@]*\s*=")


def parse_lcf_regions(lcf_text):
    """Map object basename -> (region, has_text_pin, is_boot) for `.text`."""
    info = {}
    multi_region = set()
    buf = []
    in_sec = False
    boot_done = False

    for line in lcf_text.splitlines():
        if SEC_HDR_RE.match(line):
            in_sec = True
            buf = []
            continue
        if in_sec:
            m_end = SEC_END_RE.match(line)
            if m_end:
                region = m_end.group(1)
                for idx, bline in enumerate(buf):
                    mc = CONTRIB_RE.match(bline)
                    if not mc or mc.group(2) != ".text":
                        continue
                    base = mc.group(1)
                    has_pin = False
                    j = idx + 1
                    while j < len(buf):
                        s = buf[j].strip()
                        if not s:
                            j += 1
                            continue
                        if CONTRIB_RE.match(buf[j]):
                            break
                        if ASSIGN_RE.match(buf[j]):
                            has_pin = True
                        j += 1
                    is_boot = (region == "ARM9" and not boot_done)
                    if base == "crt0_cp15_setup.o":
                        boot_done = True
                        is_boot = True
                    prev = info.get(base)
                    if prev is not None and prev[0] != region:
                        multi_region.add(base)
                    elif prev is not None:
                        info[base] = (region, prev[1] or has_pin, prev[2] or is_boot)
                    else:
                        info[base] = (region, has_pin, is_boot)
                in_sec = False
                buf = []
            else:
                buf.append(line)

    for b in multi_region:
        info.pop(b, None)
    return info


def _cstr(blob, off):
    if off >= len(blob):
        return ""
    end = blob.find(b"\x00", off)
    if end < 0:
        end = len(blob)
    return blob[off:end].decode("utf-8", errors="replace")


def _parse_elf(raw):
    if len(raw) < EHDR_SIZE or raw[:4] != b"\x7fELF" or raw[4] != 1 or raw[5] != 1:
        return None
    eh = struct.unpack_from(EHDR_FMT, raw, 0)
    e_shoff = eh[6]
    e_shentsize = eh[11]
    e_shnum = eh[12]
    e_shstrndx = eh[13]
    if e_shoff == 0 or e_shnum == 0 or e_shentsize != SHDR_SIZE:
        return None
    shdrs = []
    for i in range(e_shnum):
        shdrs.append(list(struct.unpack_from(SHDR_FMT, raw, e_shoff + i * SHDR_SIZE)))
    shstr_off = shdrs[e_shstrndx][4]
    shstr_sz = shdrs[e_shstrndx][5]
    shstrtab = raw[shstr_off:shstr_off + shstr_sz]
    sec_names = [_cstr(shstrtab, sh[0]) for sh in shdrs]

    sym_idx = None
    for i, sh in enumerate(shdrs):
        if sh[1] == SHT_SYMTAB:
            sym_idx = i
            break
    if sym_idx is None:
        return None
    str_idx = shdrs[sym_idx][6]
    sym_off, sym_sz = shdrs[sym_idx][4], shdrs[sym_idx][5]
    str_off, str_sz = shdrs[str_idx][4], shdrs[str_idx][5]
    strtab = raw[str_off:str_off + str_sz]
    nsyms = sym_sz // SYM_SIZE
    syms = []
    for i in range(nsyms):
        st_name, st_value, st_size, st_info, st_other, st_shndx = struct.unpack_from(
            SYM_FMT, raw, sym_off + i * SYM_SIZE)
        syms.append({
            "idx": i,
            "name": _cstr(strtab, st_name),
            "st_name": st_name,
            "st_value": st_value,
            "st_size": st_size,
            "bind": st_info >> 4,
            "type": st_info & 0xF,
            "st_info": st_info,
            "st_other": st_other,
            "st_shndx": st_shndx,
        })
    return {
        "raw": raw,
        "eh": eh,
        "shdrs": shdrs,
        "sec_names": sec_names,
        "sym_idx": sym_idx,
        "str_idx": str_idx,
        "syms": syms,
    }


def _scan_object(path, region, has_text_pin, is_boot):
    raw = path.read_bytes()
    elf = _parse_elf(raw)
    if elf is None:
        return []
    shdrs = elf["shdrs"]
    sec_names = elf["sec_names"]
    syms = elf["syms"]

    rel_by_target = {}
    sec_sym_referenced_externally = set()

    for i, sh in enumerate(shdrs):
        if sh[1] not in (SHT_REL, SHT_RELA):
            continue
        target = sh[7]
        rel_by_target[target] = i
        entry_sz = RELA_SIZE if sh[1] == SHT_RELA else REL_SIZE
        off, sz = sh[4], sh[5]
        for pos in range(off, off + sz, entry_sz):
            if sh[1] == SHT_RELA:
                _, r_info, _ = struct.unpack_from(RELA_FMT, raw, pos)
            else:
                _, r_info = struct.unpack_from(REL_FMT, raw, pos)
            r_sym = r_info >> 8
            if r_sym < len(syms):
                s = syms[r_sym]
                if s["type"] == STT_SECTION and s["st_shndx"] != target:
                    sec_sym_referenced_externally.add(s["st_shndx"])

    syms_by_sec = collections.defaultdict(list)
    for s in syms:
        shndx = s["st_shndx"]
        if shndx not in (SHN_UNDEF, SHN_ABS, SHN_COMMON) and shndx < len(shdrs):
            syms_by_sec[shndx].append(s)

    candidates = []
    for sec_idx, sh in enumerate(shdrs):
        if sec_names[sec_idx] != ".text":
            continue
        if sh[1] != SHT_PROGBITS or not (sh[2] & SHF_EXECINSTR):
            continue
        size = sh[5]
        if size < 4:
            continue
        if sec_idx in sec_sym_referenced_externally:
            continue

        sec_syms = syms_by_sec.get(sec_idx, [])
        func_syms = []
        mapping_syms = []
        ok = True
        for s in sec_syms:
            if s["type"] == STT_SECTION:
                continue
            name = s["name"]
            if name in ("$a", "$t", "$d") or name.startswith(("$a.", "$t.", "$d.")):
                mapping_syms.append(s)
                continue
            if s["type"] == STT_FUNC and s["bind"] in (STB_GLOBAL, STB_WEAK) and (s["st_value"] & ~1) == 0:
                if not name or name.startswith(("@", ".")):
                    ok = False
                    break
                func_syms.append(s)
            else:
                ok = False
                break
        if not ok or len(func_syms) != 1:
            continue

        fsym = func_syms[0]
        func_name = fsym["name"]
        mode = "thumb" if (fsym["st_value"] & 1) else "arm"
        for ms in mapping_syms:
            if ms["st_value"] == 0:
                if ms["name"].startswith("$t"):
                    mode = "thumb"
                elif ms["name"].startswith("$a"):
                    mode = "arm"

        code = raw[sh[4]:sh[4] + size]
        rel_sec = rel_by_target.get(sec_idx)
        norm_relocs = []
        if rel_sec is not None:
            rsh = shdrs[rel_sec]
            is_rela = (rsh[1] == SHT_RELA)
            entry_sz = RELA_SIZE if is_rela else REL_SIZE
            roff, rsz = rsh[4], rsh[5]
            for pos in range(roff, roff + rsz, entry_sz):
                if is_rela:
                    r_offset, r_info, r_addend = struct.unpack_from(RELA_FMT, raw, pos)
                else:
                    r_offset, r_info = struct.unpack_from(REL_FMT, raw, pos)
                    r_addend = 0
                r_sym = r_info >> 8
                r_type = r_info & 0xFF
                if r_sym >= len(syms):
                    ok = False
                    break
                ts = syms[r_sym]
                if ts["type"] == STT_SECTION and ts["st_shndx"] == sec_idx:
                    norm_relocs.append(("SELF_SEC", r_offset, r_type, r_addend))
                elif ts["bind"] == STB_LOCAL:
                    ok = False
                    break
                else:
                    tname = ts["name"]
                    if not tname or tname.startswith(("@", ".")):
                        ok = False
                        break
                    if tname == func_name:
                        norm_relocs.append(("SELF_FUNC", r_offset, r_type, r_addend))
                    else:
                        norm_relocs.append(("SYM", tname, r_offset, r_type, r_addend))
            if not ok:
                continue

        candidates.append({
            "path": path,
            "region": region,
            "has_text_pin": has_text_pin,
            "is_boot": is_boot,
            "sec_idx": sec_idx,
            "rel_sec": rel_sec,
            "sym_idx": fsym["idx"],
            "func_name": func_name,
            "st_value": fsym["st_value"],
            "st_size": fsym["st_size"],
            "st_other": fsym["st_other"],
            "bind": fsym["bind"],
            "mapping_sym_idxs": [m["idx"] for m in mapping_syms],
            "size": size,
            "align": sh[8],
            "key": (region, mode, sh[8], code, tuple(norm_relocs)),
        })
    return candidates


def _patch_object(src_path, dst_path, drops, same_obj_aliases, add_aliases):
    """Apply drops (emptied sections), intra-object aliases, and new global aliases."""
    raw = bytearray(src_path.read_bytes())
    eh = list(struct.unpack_from(EHDR_FMT, raw, 0))
    e_shoff = eh[6]
    e_shnum = eh[12]
    shdrs = [list(struct.unpack_from(SHDR_FMT, raw, e_shoff + i * SHDR_SIZE)) for i in range(e_shnum)]

    sym_sec = next(i for i, sh in enumerate(shdrs) if sh[1] == SHT_SYMTAB)
    str_sec = shdrs[sym_sec][6]
    sym_off, sym_sz = shdrs[sym_sec][4], shdrs[sym_sec][5]
    str_off, str_sz = shdrs[str_sec][4], shdrs[str_sec][5]

    for dup in drops:
        # Empty duplicate .text and its reloc section
        shdrs[dup["sec_idx"]][5] = 0
        shdrs[dup["sec_idx"]][8] = 1
        if dup["rel_sec"] is not None:
            shdrs[dup["rel_sec"]][5] = 0
        # Zero mapping symbols inside the emptied section
        for midx in dup["mapping_sym_idxs"]:
            moff = sym_off + midx * SYM_SIZE
            st_name, _, _, st_info, st_other, st_shndx = struct.unpack_from(SYM_FMT, raw, moff)
            struct.pack_into(SYM_FMT, raw, moff, st_name, 0, 0, st_info, st_other, st_shndx)
        # Turn dup's function symbol into SHN_UNDEF (unless handled as same-obj alias)
        if dup["sym_idx"] not in same_obj_aliases:
            soff = sym_off + dup["sym_idx"] * SYM_SIZE
            st_name, _, _, st_info, st_other, _ = struct.unpack_from(SYM_FMT, raw, soff)
            struct.pack_into(SYM_FMT, raw, soff, st_name, 0, 0, st_info, st_other, SHN_UNDEF)

    for sym_idx, (canon_sec, st_value, st_size) in same_obj_aliases.items():
        soff = sym_off + sym_idx * SYM_SIZE
        st_name, _, _, st_info, st_other, _ = struct.unpack_from(SYM_FMT, raw, soff)
        # size 0: mwldarm refuses a section whose symbols' sizes add up past its own
        struct.pack_into(SYM_FMT, raw, soff, st_name, st_value, 0, st_info, st_other, canon_sec)

    if add_aliases:
        new_str = bytearray(raw[str_off:str_off + str_sz])
        new_sym = bytearray(raw[sym_off:sym_off + sym_sz])
        for func_name, canon_sec, st_value, st_size, st_other, bind in add_aliases:
            name_off = len(new_str)
            new_str.extend(func_name.encode("utf-8") + b"\x00")
            st_info = ((STB_WEAK if bind == STB_WEAK else STB_GLOBAL) << 4) | STT_FUNC
            new_sym.extend(struct.pack(SYM_FMT, name_off, st_value, 0, st_info, st_other, canon_sec))

        # Place extended .strtab, .symtab, and section header table at end of file
        while len(raw) % 4:
            raw.append(0)
        new_str_off = len(raw)
        raw.extend(new_str)
        shdrs[str_sec][4] = new_str_off
        shdrs[str_sec][5] = len(new_str)

        while len(raw) % 4:
            raw.append(0)
        new_sym_off = len(raw)
        raw.extend(new_sym)
        shdrs[sym_sec][4] = new_sym_off
        shdrs[sym_sec][5] = len(new_sym)

        while len(raw) % 4:
            raw.append(0)
        new_shoff = len(raw)
        for sh in shdrs:
            raw.extend(struct.pack(SHDR_FMT, *sh))
        eh[6] = new_shoff
        struct.pack_into(EHDR_FMT, raw, 0, *eh)
    else:
        for i, sh in enumerate(shdrs):
            struct.pack_into(SHDR_FMT, raw, e_shoff + i * SHDR_SIZE, *sh)

    dst_path.parent.mkdir(parents=True, exist_ok=True)
    dst_path.write_bytes(bytes(raw))


def run_icf(lcf_text, objects_txt, out_dir, out_objects_txt, repo):
    """Run intra-module ICF on copies of `build/src/*.o`.

    Returns (report_dict, out_objects_txt_path).
    """
    repo = pathlib.Path(repo)
    out_dir = pathlib.Path(out_dir)
    out_objects_txt = pathlib.Path(out_objects_txt)
    region_info = parse_lcf_regions(lcf_text)

    obj_lines = pathlib.Path(objects_txt).read_text(encoding="utf-8").splitlines()
    by_key = collections.defaultdict(list)
    scanned = 0

    for line in obj_lines:
        s = line.strip()
        if not s:
            continue
        p = pathlib.Path(s)
        if not p.is_absolute():
            p = repo / p
        norm = s.replace("\\", "/")
        if "/src/" not in norm and not norm.startswith("build/src/"):
            continue
        base = p.name
        if base not in region_info:
            continue
        region, has_text_pin, is_boot = region_info[base]
        if not p.is_file():
            continue
        cands = _scan_object(p, region, has_text_pin, is_boot)
        scanned += len(cands)
        for c in cands:
            by_key[c["key"]].append(c)

    drops_by_obj = collections.defaultdict(list)
    same_aliases_by_obj = collections.defaultdict(dict)
    add_aliases_by_obj = collections.defaultdict(list)
    by_region = collections.defaultdict(lambda: {"folded": 0, "bytes": 0, "groups": 0})
    total_folded = 0
    total_bytes = 0
    total_groups = 0

    for key, group in by_key.items():
        if len(group) < 2:
            continue
        # Prefer a pinned or boot candidate as canonical survivor
        group.sort(key=lambda c: (not c["is_boot"], not c["has_text_pin"], str(c["path"]), c["sec_idx"]))
        canon = group[0]
        group_folded = 0
        seen_names = {canon["func_name"]}
        for dup in group[1:]:
            if dup["has_text_pin"] or dup["is_boot"]:
                continue
            if dup["func_name"] in seen_names:
                continue
            seen_names.add(dup["func_name"])
            drops_by_obj[dup["path"]].append(dup)
            if dup["path"] == canon["path"]:
                same_aliases_by_obj[dup["path"]][dup["sym_idx"]] = (
                    canon["sec_idx"], canon["st_value"], canon["st_size"])
            else:
                add_aliases_by_obj[canon["path"]].append((
                    dup["func_name"], canon["sec_idx"], canon["st_value"],
                    canon["st_size"], dup["st_other"], dup["bind"]))
            group_folded += 1
            total_folded += 1
            total_bytes += dup["size"]
            r = by_region[dup["region"]]
            r["folded"] += 1
            r["bytes"] += dup["size"]
        if group_folded:
            total_groups += 1
            by_region[canon["region"]]["groups"] += 1

    modified_objs = set(drops_by_obj) | set(add_aliases_by_obj)
    remapped = {}
    for src_path in sorted(modified_objs):
        try:
            rel = src_path.relative_to(repo / "build")
        except ValueError:
            rel = pathlib.Path(src_path.name)
        dst_path = out_dir / rel
        _patch_object(
            src_path, dst_path,
            drops_by_obj.get(src_path, []),
            same_aliases_by_obj.get(src_path, {}),
            add_aliases_by_obj.get(src_path, []),
        )
        remapped[src_path.resolve()] = dst_path

    new_lines = []
    for line in obj_lines:
        s = line.strip()
        if not s:
            new_lines.append(line)
            continue
        p = pathlib.Path(s)
        if not p.is_absolute():
            p = repo / p
        rp = p.resolve()
        if rp in remapped:
            try:
                new_lines.append(str(remapped[rp].relative_to(repo)))
            except ValueError:
                new_lines.append(str(remapped[rp]))
        else:
            new_lines.append(line)

    out_objects_txt.parent.mkdir(parents=True, exist_ok=True)
    out_objects_txt.write_text("\n".join(new_lines) + "\n", encoding="utf-8")

    return {
        "scannedFunctions": scanned,
        "groupsFolded": total_groups,
        "functionsFolded": total_folded,
        "bytesSaved": total_bytes,
        "modifiedObjects": len(modified_objs),
        "byRegion": dict(sorted(by_region.items())),
    }, out_objects_txt
