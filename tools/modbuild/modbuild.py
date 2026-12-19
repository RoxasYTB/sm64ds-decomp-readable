#!/usr/bin/env python3
"""The `mod` target: the same objects as `matching`, linked so that code can move.

`build.sh matching` links every object at its retail address: the lcf that `dsd lcf`
writes pins ~2,800 labels at absolute addresses, and each overlay starts where the
retail one did. That is a decompilation that cannot grow. This tool takes the very
same inputs (the objects, the gap objects and the lcf of a `rombuild.py` stock link)
and links them the way Nintendo's own build did, by position:

  1. relative pins: every `name = 0x<addr>;` becomes `name = . - 0x<n>;` after the
     object that holds it (relative_pins.py), so labels follow their code;
  2. a first link with the overlays chained by AFTER(), to measure how much each
     module grew;
  3. overlay placement: each overlay starts at its retail address plus a shift D.
     Main holds pointers into address ranges that several overlays share (the actor
     spawn table points at profiles in 40 stage overlays that load at the same base;
     pointers.txt says `module:overlays(...)`). One stored value is only right for all
     of them if they all moved by the same amount, so overlays that share such a
     pointer get the same D (union-find over those sets), and an overlay never starts
     before the end of the ones it is loaded after. Without overlay growth this is
     the co-op's uniform shift: every overlay moves by the growth of main;
  4. the final link, and the checks: overlays do not overlap their parents, the ITCM
     fits under the exception stack, ambiguous pointers agree;
  5. `dsd rom config` + `dsd rom build` with the build's own config tree under
     build/mod/ (nothing of the matching build is touched but build/arm9.lcf, which
     the next matching build regenerates anyway).

The boot code reads the static layout through link symbols (SDK_MAIN_ARENA_LO,
SDK_SECTION_ARENA_ITCM_START, ARM9_CTOR_START, BuildInfo, OS_IrqHandler, ... see
lcfsyms.py and PLAN.md phase 4), so nothing is patched in the binaries.

`--shift` is the shift test (build.sh shift): it inserts bytes where nothing in the
retail ROM expects them, links, and the audit (audit.py) lists every place that did
not follow.

    tools/modbuild/modbuild.py [--prepared] [--shift text,data,ov] [--pad 0x40]
"""
import argparse
import json
import os
import pathlib
import re
import shutil
import subprocess
import sys
import time

REPO = pathlib.Path(__file__).resolve().parents[2]
BUILD = REPO / "build"
MOD = BUILD / "mod"
sys.path.insert(0, str(REPO / "tools"))
sys.path.insert(0, str(REPO / "tools" / "modbuild"))
sys.path.insert(0, str(REPO / "tools" / "readable"))

from elftools.elf.elffile import ELFFile  # noqa: E402

import relative_pins as RPIN  # noqa: E402
import icf as ICF  # noqa: E402

DSD = REPO / "tools" / "bin" / "dsd.exe"
MW = REPO / "tools" / "mwccarm"
LD = MW / "1.2" / "sp2p3" / "mwldarm.exe"
ITCM_END = 0x02000000
ITCM_SLACK = 0x200          # OSi_ExceptionHandler's stack grows down from 0x02000000
MAIN_ARENA_CEILING = 0x023C0000   # DTCM: the main arena ends there (OS_GetInitArenaHi)
_T0 = time.time()


def log(msg):
    print(f"      [{time.time() - _T0:6.1f}s] {msg}", flush=True)


def run(cmd, what):
    log(what)
    env = dict(os.environ, LM_LICENSE_FILE=str(MW / "license.dat"))
    r = subprocess.run(cmd, cwd=REPO, env=env, capture_output=True, text=True)
    if r.returncode:
        print(r.stdout[-4000:], r.stderr[-4000:])
        sys.exit(f"!! {what} failed (exit {r.returncode})")
    return r.stdout + r.stderr


def entry_symbol():
    for line in (REPO / "config" / "rom" / "main" / "labels.txt").read_text(encoding="utf-8").splitlines():
        p = line.split()
        if len(p) >= 3 and p[1].startswith("kind:function") and p[-1] == "addr:0x02004800":
            return p[0]
    sys.exit("modbuild: no function at the ARM9 entry 0x02004800")


LDFLAGS = ["-proc", "arm946e", "-nostdlib", "-interworking", "-m", None,
           "-map", "closure,unused", "-msgstyle", "gcc", "-nodead"]


def link(lcf, out, what, objects_txt=None):
    """mwldarm: the lcf's `> build/x.bin` land in <out's dir>/build/."""
    out = pathlib.Path(out)
    (out.parent / "build").mkdir(parents=True, exist_ok=True)
    launcher = os.environ.get("MWCCARM_LAUNCHER", "").split()
    flags = [entry_symbol() if f is None else f for f in LDFLAGS]
    objs = pathlib.Path(objects_txt) if objects_txt else (BUILD / "objects.txt")
    run([*launcher, str(LD), *flags, f"@{objs}", str(lcf), "-o", str(out)], what)
    return out


def symbols(elf):
    """Symbol values, plus `<REGION>@base` for each memory region's start (the
    linker drops some OVnnn_TEXT_START rows, the region section always has one)."""
    out = {}
    with open(elf, "rb") as f:
        e = ELFFile(f)
        for s in e.get_section_by_name(".symtab").iter_symbols():
            if s.name:
                out[s.name] = s["st_value"]
        for sec in e.iter_sections():
            if re.fullmatch(r"ARM9|ITCM|DTCM|OV\d{3}", sec.name):
                out[f"{sec.name}@base"] = sec["sh_addr"]
    return out


def overlay_ids(lcf_text):
    return re.findall(r"^    (OV\d{3}) : ORIGIN = ", lcf_text, re.M)


def parents_of(lcf_text):
    """{OVnnn: [parent regions]} from the MEMORY block's AFTER() lists."""
    out = {}
    for ov, ps in re.findall(r"^    (OV\d{3}) : ORIGIN = AFTER\(([^)]*)\)", lcf_text, re.M):
        out[ov] = [p.strip() for p in ps.split(",")]
    return out


# --- the shift test's insertions -------------------------------------------------

def insert_padding(text, kinds, pad):
    """`. = . + pad;` where nothing in the retail ROM expects bytes:
       text:   in main's .text right after the boot objects (crt0_cp15_setup, the last
               crt0 object: the entry point and the secure area stay put),
       data:   at the start of main's .data and .bss,
       ov:     at the start of every overlay's .text,
       ovdata: at the start of every overlay's .data and .bss."""
    n = 0
    lines = text.split("\n")
    out = []
    for l in lines:
        out.append(l)
        s = l.strip()
        hit = False
        if "text" in kinds and s == "crt0_cp15_setup.o(.text)":
            hit = True
        if "ov" in kinds and re.fullmatch(r"OV\d{3}_TEXT_START = \.;", s):
            hit = True
        if "data" in kinds and re.fullmatch(r"ARM9_(DATA|BSS)_START = \.;", s):
            hit = True
        if "ovdata" in kinds and re.fullmatch(r"OV\d{3}_(DATA|BSS)_START = \.;", s):
            hit = True
        if hit:
            out.append(f"        . = . + 0x{pad:x};")
            n += 1
    return "\n".join(out), n


# --- overlay placement -----------------------------------------------------------

def ambiguity_groups(config_root, ovs):
    """Union-find over the overlay sets of `module:overlays(...)` relocations: the
    overlays a single stored pointer has to be right for."""
    parent = {o: o for o in ovs}

    def find(x):
        while parent[x] != x:
            parent[x] = parent[parent[x]]
            x = parent[x]
        return x
    for p in sorted(pathlib.Path(config_root).rglob("pointers.txt")):
        for m in re.finditer(r"module:overlays\(([\d,]+)\)", p.read_text(encoding="utf-8")):
            ids = [f"OV{int(x):03d}" for x in m[1].split(",")]
            ids = [i for i in ids if i in parent]
            for a in ids[1:]:
                parent[find(a)] = find(ids[0])
    groups = {}
    for o in ovs:
        groups.setdefault(find(o), []).append(o)
    return groups


def place_overlays(ref, new, lcf_text, groups):
    """{OVnnn: base}: retail base + D(group), every overlay after its parents."""
    ovs = overlay_ids(lcf_text)
    pars = parents_of(lcf_text)
    size = {o: new[f"{o}_BSS_END"] - new[f"{o}@base"] for o in ovs}
    base_ref = {o: ref[f"{o}@base"] for o in ovs}
    grp = {o: g for g, members in groups.items() for o in members}
    d = {o: new["ARM9_BSS_END"] - ref["ARM9_BSS_END"] for o in ovs}
    # A group that holds an overlay and one loaded after it cannot share one D once
    # that overlay grows: the later one has to move further. Such a group is split
    # (each member chained on its own) and its pointers are left to the audit.
    anc = {}

    def ancestors(o):
        if o not in anc:
            anc[o] = set()
            for p in pars.get(o, ()):
                if p.startswith("OV"):
                    anc[o] |= {p} | ancestors(p)
        return anc[o]
    grown = {o for o in ovs if size[o] != ref[f"{o}_BSS_END"] - base_ref[o]}
    kept, split = {}, []
    for g, members in groups.items():
        ms = set(members)
        if len(ms) > 1 and any((ancestors(o) & ms) & grown for o in ms):
            split.append(sorted(ms))
        else:
            kept[g] = members
    groups = kept
    place_overlays.split = split

    def end(region):
        if region == "ARM9":
            return new["ARM9_BSS_END"]
        return base_ref[region] + d[region] + size[region]
    for _ in range(200):
        changed = False
        for o in ovs:
            for p in pars.get(o, ()):
                need = ((end(p) + 31) & ~31) - base_ref[o]
                if need > d[o]:
                    d[o], changed = need, True
        for g, members in groups.items():
            top = max(d[o] for o in members)
            for o in members:
                if d[o] != top:
                    d[o], changed = top, True
        if not changed:
            break
    else:
        sys.exit("!! overlay placement did not converge")
    return {o: base_ref[o] + d[o] for o in ovs}, d


def fixed_origins(lcf_text, bases):
    return re.sub(r"^(    (OV\d{3}) : ORIGIN = )AFTER\([^)]*\)",
                  lambda m: f"{m[1]}0x{bases[m[2]]:08x}", lcf_text, flags=re.M)


# --- checks ----------------------------------------------------------------------

def check_layout(final, lcf_text):
    s = symbols(final)
    bad = []
    for child, ps in parents_of(lcf_text).items():
        for p in ps:
            if p.startswith("OV") and s[f"{p}_BSS_END"] > s[f"{child}@base"]:
                bad.append(f"{p} ends 0x{s[p + '_BSS_END']:08x} > {child} starts 0x{s[child + '@base']:08x}")
            if p == "ARM9" and s["ARM9_BSS_END"] > s[f"{child}@base"]:
                bad.append(f"main ends 0x{s['ARM9_BSS_END']:08x} > {child} starts 0x{s[child + '@base']:08x}")
    if bad:
        sys.exit("!! overlay overlap: " + "; ".join(bad[:6]))
    itcm_lo = (s["ITCM_BSS_END"] + 31) & ~31
    if itcm_lo > ITCM_END - ITCM_SLACK:
        sys.exit(f"!! itcm: ends 0x{itcm_lo:08x}, over 0x{ITCM_END - ITCM_SLACK:08x} (the exception stack)")
    if s["ITCM@base"] != 0x01FF8000:
        sys.exit(f"!! itcm: starts 0x{s["ITCM@base"]:08x}, not 0x01ff8000")
    arena = s.get("SDK_MAIN_ARENA_LO")
    if arena is None:
        sys.exit("!! SDK_MAIN_ARENA_LO is not defined (tools/modbuild/lcfsyms.py)")
    if arena >= MAIN_ARENA_CEILING:
        sys.exit(f"!! main arena starts 0x{arena:08x}, at or above its end 0x{MAIN_ARENA_CEILING:08x}")
    return s, itcm_lo


# --- ROM -------------------------------------------------------------------------

def make_rom(final, rom_out):
    import romfix as ROMFIX
    sys.path.insert(0, str(REPO / "tools" / "build"))
    import config_tree
    config_yaml = config_tree.copy_for(MOD / "config", MOD)
    run([str(DSD), "rom", "config", "--elf", str(final), "--config", str(config_yaml)],
        "dsd rom config")
    ROMFIX.restore_overlay_signing(MOD / "build")
    # where dsd writes the overlays' HMAC table: dsd rom config keeps the extraction's
    # offset; the table (SDK_OVERLAY_DIGEST, main .data) moves with the layout
    s = symbols(final)
    y = MOD / "build" / "arm9.yaml"
    yt, n = re.subn(r"(?m)^overlay_signatures: \d+$",
                    f"overlay_signatures: {s['SDK_OVERLAY_DIGEST'] - s['ARM9@base']}", y.read_text())
    if n != 1:
        sys.exit("!! arm9.yaml: no overlay_signatures row")
    y.write_text(yt)
    cmd = [str(DSD), "rom", "build", "--config", str(MOD / "build" / "rom_config.yaml"),
           "--rom", str(rom_out), *ROMFIX.bios_args()]
    run(cmd, "dsd rom build")


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--shift", default="", help="comma list: text, data, ov, ovdata (the shift test)")
    ap.add_argument("--pad", type=lambda x: int(x, 0), default=0x40)
    ap.add_argument("--opt", action="store_true",
                    help="enable intra-module ICF on copies of .o files and report size savings")
    ap.add_argument("--rom-out")
    ap.add_argument("--report", default=str(MOD / "report.json"))
    args = ap.parse_args()
    kinds = {k for k in args.shift.split(",") if k}
    unknown = kinds - {"text", "data", "ov", "ovdata"}
    if unknown:
        ap.error(f"unknown --shift kinds {sorted(unknown)}")
    rom_out = pathlib.Path(args.rom_out or (BUILD / ("sm64ds-shift.nds" if kinds else "sm64ds-mod.nds")))

    for p in (BUILD / "arm9.lcf", BUILD / "objects.txt", BUILD / "final_link.o", BUILD / "final_link.o.xMAP"):
        if not p.is_file():
            sys.exit(f"!! {p.relative_to(REPO)} missing: run rombuild.py (build.sh does) first")
    shutil.rmtree(MOD, ignore_errors=True)
    (MOD / "ref").mkdir(parents=True)
    retail_ref = BUILD / "retail-ref"
    use_cached_ref = args.opt and (retail_ref / "reloc.lcf").is_file() and (retail_ref / "final.o").is_file()
    if use_cached_ref:
        shutil.copy(retail_ref / "arm9.lcf", MOD / "ref" / "arm9.lcf")
        shutil.copy(retail_ref / "final.o", MOD / "ref" / "final.o")
        shutil.copy(retail_ref / "final.o.xMAP", MOD / "ref" / "final.o.xMAP")
    else:
        # the retail-layout reference: the stock link rombuild.py just made
        shutil.copy(BUILD / "arm9.lcf", MOD / "ref" / "arm9.lcf")
        shutil.copy(BUILD / "final_link.o", MOD / "ref" / "final.o")
        shutil.copy(BUILD / "final_link.o.xMAP", MOD / "ref" / "final.o.xMAP")
    (MOD / "ref" / "build").mkdir()
    for b in (BUILD / "build").glob("*.bin"):
        shutil.copy(b, MOD / "ref" / "build" / b.name)
    ref_text = (MOD / "ref" / "arm9.lcf").read_text(encoding="utf-8")
    report = {"shift": sorted(kinds), "pad": args.pad, "opt": bool(args.opt),
              "pinsBefore": RPIN.count_pins(ref_text)}

    print("[mod 1/4] relative pins")
    lcf = MOD / "reloc.lcf"
    if use_cached_ref:
        text = (retail_ref / "reloc.lcf").read_text(encoding="utf-8")
        lcf.write_text(text, encoding="utf-8")
        report.update(pinsRelative=report["pinsBefore"] - RPIN.count_pins(text),
                      pinsKept=RPIN.count_pins(text), pinsKeptNames=[],
                      paddingReservations=0, pinsAfter=RPIN.count_pins(text),
                      usedRetailRef=True)
        print(f"      reused retail-ref reloc.lcf ({report['pinsAfter']} pin(s) kept absolute)")
    else:
        lcf.write_text(ref_text, encoding="utf-8")

        def marker_link(path, text):
            path.write_text(text, encoding="utf-8")
            return link(path, MOD / "markers" / "markers.o", "mwldarm (pin markers, retail layout)")
        converted, kept, pads = RPIN.patch(lcf, MOD / "ref" / "final.o.xMAP", marker_link)
        text = lcf.read_text(encoding="utf-8")
        report.update(pinsRelative=converted, pinsKept=len(kept), pinsKeptNames=kept[:50],
                      paddingReservations=pads, pinsAfter=RPIN.count_pins(text))
        print(f"      {converted} pin(s) made relative, {len(kept)} kept absolute"
              + (f": {kept[:8]}" if kept else ""))
        if not args.opt:
            retail_ref.mkdir(parents=True, exist_ok=True)
            shutil.copy(MOD / "ref" / "arm9.lcf", retail_ref / "arm9.lcf")
            shutil.copy(MOD / "ref" / "final.o", retail_ref / "final.o")
            shutil.copy(MOD / "ref" / "final.o.xMAP", retail_ref / "final.o.xMAP")
            shutil.copy(lcf, retail_ref / "reloc.lcf")

    objects_txt = BUILD / "objects.txt"
    if args.opt and not os.environ.get("SM64DS_NO_ICF"):
        print("[mod opt] intra-module ICF")
        icf_report, objects_txt = ICF.run_icf(
            text, BUILD / "objects.txt", MOD / "icf_objs", MOD / "objects.txt", REPO)
        report["icf"] = icf_report
        print(f"      ICF folded {icf_report['functionsFolded']} function(s) across "
              f"{icf_report['groupsFolded']} group(s): {icf_report['bytesSaved']:,} bytes saved "
              f"({icf_report['modifiedObjects']} objects rewritten)")

    if kinds:
        text, n = insert_padding(text, kinds, args.pad)
        report["insertions"] = n
        print(f"      shift test: {n} insertion(s) of 0x{args.pad:x} bytes ({', '.join(sorted(kinds))})")
    lcf.write_text(text, encoding="utf-8")

    print("[mod 2/4] link with the overlays chained (measures the growth)")
    first = link(lcf, MOD / "chained" / "final.o", "mwldarm (relocatable, AFTER chain)",
                 objects_txt=objects_txt)
    ref, new = symbols(MOD / "ref" / "final.o"), symbols(first)
    ovs = overlay_ids(text)
    groups = ambiguity_groups(REPO / "config" / "rom", ovs)
    bases, d = place_overlays(ref, new, text, groups)
    report["mainGrowth"] = new["ARM9_BSS_END"] - ref["ARM9_BSS_END"]
    report["overlayShift"] = {o: d[o] for o in ovs}
    report["ambiguityGroups"] = sorted(sorted(g) for g in groups.values() if len(g) > 1)
    report["ambiguityGroupsSplit"] = place_overlays.split
    if place_overlays.split:
        print(f"      {len(place_overlays.split)} overlay group(s) split: an overlay that grew is in the same "
              f"pointer group as one loaded after it ({sum(map(len, place_overlays.split))} overlays); "
              "their unattributed pointers are in the audit")
    ds = sorted(set(d.values()))
    print(f"      main grew {report['mainGrowth']:+#x}; overlay shift D "
          + ("uniform " if len(ds) == 1 else f"{len(ds)} values, ")
          + ", ".join(f"{x:+#x}" for x in ds))

    print("[mod 3/4] final link (overlays at retail + D)")
    final_text = fixed_origins(text, bases)
    (MOD / "arm9.lcf").write_text(final_text, encoding="utf-8")
    final = link(MOD / "arm9.lcf", MOD / "final.o", "mwldarm (final)",
                 objects_txt=objects_txt)
    s, itcm_lo = check_layout(final, text)
    report.update(arenaLo=s["SDK_MAIN_ARENA_LO"], itcmFree=ITCM_END - itcm_lo,
                  itcmUsable=ITCM_END - ITCM_SLACK - itcm_lo)
    if args.opt:
        def reg_size(symtab, name):
            return symtab[f"{name}_BSS_END"] - symtab[f"{name}@base"]
        arm9_delta = reg_size(s, "ARM9") - reg_size(ref, "ARM9")
        itcm_delta = reg_size(s, "ITCM") - reg_size(ref, "ITCM")
        ov002_delta = reg_size(s, "OV002") - reg_size(ref, "OV002")
        ov_deltas = {o: reg_size(s, o) - reg_size(ref, o) for o in ovs}
        ov_total_delta = sum(ov_deltas.values())
        report["optSavings"] = {
            "arm9Delta": arm9_delta,
            "itcmDelta": itcm_delta,
            "ov002Delta": ov002_delta,
            "overlaysTotalDelta": ov_total_delta,
            "totalDelta": arm9_delta + itcm_delta + ov_total_delta,
            "nonZeroOverlays": {o: v for o, v in sorted(ov_deltas.items()) if v != 0},
            "retailBytes": reg_size(ref, "ARM9") + reg_size(ref, "ITCM") + sum(reg_size(ref, o) for o in ovs),
            "optBytes": reg_size(s, "ARM9") + reg_size(s, "ITCM") + sum(reg_size(s, o) for o in ovs),
            "overlays": len(ovs),
        }
        print(f"      opt size deltas vs retail: ARM9 {arm9_delta:+d} B, ITCM {itcm_delta:+d} B, "
              f"OV002 {ov002_delta:+d} B, all overlays {ov_total_delta:+d} B, "
              f"total {arm9_delta + itcm_delta + ov_total_delta:+d} B")
    print(f"      main arena from 0x{s['SDK_MAIN_ARENA_LO']:08x} (retail 0x{ref.get('SDK_MAIN_ARENA_LO', 0x0214eaa0):08x}), "
          f"itcm free {report['itcmFree']} bytes ({report['itcmUsable']} usable), no overlap")

    print("[mod 4/4] ROM")
    make_rom(final, rom_out)
    report["rom"] = str(rom_out)
    pathlib.Path(args.report).write_text(json.dumps(report, indent=1) + "\n", encoding="utf-8")
    print(f"      -> {rom_out.relative_to(REPO) if rom_out.is_relative_to(REPO) else rom_out}")


if __name__ == "__main__":
    main()
