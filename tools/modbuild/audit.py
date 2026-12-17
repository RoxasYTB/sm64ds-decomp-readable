#!/usr/bin/env python3
"""The shift test's to-do list: every place that still assumes a fixed address.

Run after modbuild.py (build.sh shift does both). It compares the retail-layout link
(build/mod/ref) with the moved one (build/mod) and counts four things:

  pins       absolute `name = 0x...;` rows left in the final lcf (relative_pins.py
             converts them; any left is a label that cannot follow its object)
  source     address literals in src/ and include/ (srcaddr.py): the numbers a
             compiler cannot relocate
  relocs     `module:overlays(...)` relocations whose bytes come from the cartridge
             (gap objects): a pointer dsd could not attribute to one overlay. They stay
             right only while the overlays they name move together (modbuild.py's
             overlay groups); `disagree` counts the ones this layout broke
  stuck      words of the moved image that held an address in the retail image, and
             that should have moved with it but kept their retail value. That is the
             ground truth the other three predict: a raw address in code or data, a
             missing relocation, a literal. Listed by object and retail address.

    tools/modbuild/audit.py [--json build/mod/audit.json] [--list N]
"""
import argparse
import bisect
import collections
import json
import pathlib
import re
import struct
import sys

REPO = pathlib.Path(__file__).resolve().parents[2]
MOD = REPO / "build" / "mod"
sys.path.insert(0, str(REPO / "tools" / "modbuild"))
import relative_pins as RPIN  # noqa: E402
import srcaddr  # noqa: E402

from elftools.elf.elffile import ELFFile  # noqa: E402


def symbols(elf):
    out = {}
    with open(elf, "rb") as f:
        for s in ELFFile(f).get_section_by_name(".symtab").iter_symbols():
            if s.name:
                out[s.name] = s["st_value"]
    return out


def regions(lcf_text):
    """{REGION: bin file name} from the MEMORY block."""
    return dict(re.findall(r"^    (\w+) : ORIGIN = .*> build/(\S+\.bin)$", lcf_text, re.M))


class Layout:
    def __init__(self, elf, xmap, lcf_text):
        self.sym = symbols(elf)
        self.dir = pathlib.Path(elf).parent
        self.contrib = RPIN.contributions(xmap)      # {.sec: [(start, obj, sec)]}
        self.bins = regions(lcf_text)
        with open(elf, "rb") as f:
            self.base = {s.name: s["sh_addr"] for s in ELFFile(f).iter_sections()
                         if s.name in self.bins}

    def image(self, region):
        p = self.dir / "build" / self.bins[region]
        return p.read_bytes() if p.is_file() else b""

    def ranges(self):
        s = self.sym
        out = {"ARM9": (0x02004000, s["ARM9_BSS_END"]), "ITCM": (0x01FF8000, s["ITCM_BSS_END"]),
               "DTCM": (0x023C0000, s["DTCM_BSS_END"])}
        for r in self.bins:
            if r.startswith("OV"):
                out[r] = (self.base[r], s[f"{r}_BSS_END"])
        return out


def out_section(region):
    return "." + region.lower()


def build_maps(ref, new):
    """{REGION: (ref starts, new starts, keys)} for the contributions both links have."""
    maps = {}
    for region in ref.bins:
        sec = out_section(region)
        a = {(o, s): st for st, o, s in ref.contrib.get(sec, [])}
        b = {(o, s): st for st, o, s in new.contrib.get(sec, [])}
        rows = sorted((a[k], b[k], k) for k in a if k in b)
        maps[region] = ([r[0] for r in rows], [r[1] for r in rows], [r[2] for r in rows])
    return maps


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--json", default=str(MOD / "audit.json"))
    ap.add_argument("--list", type=int, default=40, help="stuck words to print")
    args = ap.parse_args()
    ref_lcf = (MOD / "ref" / "arm9.lcf").read_text(encoding="utf-8")
    new_lcf = (MOD / "arm9.lcf").read_text(encoding="utf-8")
    ref = Layout(MOD / "ref" / "final.o", MOD / "ref" / "final.o.xMAP", ref_lcf)
    new = Layout(MOD / "final.o", MOD / "final.o.xMAP", new_lcf)
    maps = build_maps(ref, new)
    rng = ref.ranges()
    statics = ("ARM9", "ITCM", "DTCM")

    def map_in(region, v):
        rs, ns, _ = maps[region]
        k = bisect.bisect_right(rs, v) - 1
        return None if k < 0 else ns[k] + v - rs[k]

    def expected(v, home):
        if home in rng and rng[home][0] <= v <= rng[home][1]:
            return map_in(home, v)
        for r in statics:
            if rng[r][0] <= v <= rng[r][1]:
                return map_in(r, v)
        hits = {map_in(r, v) for r in rng if r.startswith("OV") and rng[r][0] <= v <= rng[r][1]}
        hits.discard(None)
        if not hits:
            return None
        return next(iter(hits)) if len(hits) == 1 else frozenset(hits)

    froms = reloc_froms()
    starts = symbol_starts(MOD / "ref" / "final.o")

    def pointer_like(region, addr, v):
        """dsd saw a pointer there (relocs.txt), or the value is a symbol's address."""
        return addr in froms.get(region, ()) or v in starts or (v & 1 and v - 1 in starts)

    checked = not_pointers()
    counts = collections.Counter()
    stuck = []
    others = []
    risky = []
    for region in ref.bins:
        a_img, b_img = ref.image(region), new.image(region)
        if not a_img or not b_img:
            continue
        rs, ns, keys = maps[region]
        a0, b0 = ref.base[region], new.base[region]
        for k in range(len(rs)):
            lo = rs[k]
            hi = rs[k + 1] if k + 1 < len(rs) else a0 + len(a_img)
            for addr in range((lo + 3) & ~3, min(hi, a0 + len(a_img)) - 3, 4):
                v = struct.unpack_from("<I", a_img, addr - a0)[0]
                if not (0x01FF8000 <= v < 0x023C4000):
                    continue
                e = expected(v, froms.get(region, {}).get(addr) or region)
                if e is None or e == v:
                    continue
                nb = ns[k] + addr - lo - b0
                if nb < 0 or nb + 4 > len(b_img):
                    continue
                w = struct.unpack_from("<I", b_img, nb)[0]
                ptr = pointer_like(region, addr, v)
                if isinstance(e, frozenset):
                    if not ptr:
                        continue
                    if addr in checked.get(region, ()):
                        counts["checked"] += 1
                        continue
                    # the overlays it may point into moved apart: right only if the
                    # one the delinker bound it to is the one loaded
                    counts["ambiguousAtRisk" if w in e else "ambiguousBroken"] += 1
                    (risky if w in e else stuck).append((region, keys[k][0], keys[k][1], addr, v,
                                      "ambiguous: " + ", ".join(f"0x{x:08x}" for x in sorted(e))))
                elif w == e:
                    counts["moved"] += 1
                elif w == v and ptr and addr in checked.get(region, ()):
                    counts["checked"] += 1      # config/modbuild/not-pointers.txt
                elif w == v and ptr:
                    counts["stuck"] += 1
                    stuck.append((region, keys[k][0], keys[k][1], addr, v, f"want 0x{e:08x}"))
                elif w == v:
                    counts["stuckData"] += 1    # address-like, but no symbol there: data
                else:
                    counts["other"] += 1        # moved, but not by its own module's shift
                    others.append((region, keys[k][0], keys[k][1], addr, v, f"now 0x{w:08x}, want 0x{e:08x}"))

    # the static parts of the list
    sites, comments = srcaddr.scan()
    src = srcaddr.summary(sites, comments)
    gap_amb, gap_amb_by_mod = ambiguous_gap_relocs()
    res = {
        "pinsBefore": RPIN.count_pins(ref_lcf),
        "pinsAfter": RPIN.count_pins(new_lcf),
        "sourceLiterals": src,
        "ambiguousGapRelocs": gap_amb,
        "ambiguousGapRelocsByModule": gap_amb_by_mod,
        "words": dict(counts),
        "stuck": [dict(region=r, obj=o, sec=s, retail=f"0x{a:08x}", value=f"0x{v:08x}", note=n)
                  for r, o, s, a, v, n in stuck],
        "atRisk": [dict(region=r, obj=o, sec=s, retail=f"0x{a:08x}", value=f"0x{v:08x}", note=n)
                   for r, o, s, a, v, n in risky],
        "other": [dict(region=r, obj=o, sec=s, retail=f"0x{a:08x}", value=f"0x{v:08x}", note=n)
                  for r, o, s, a, v, n in others],
    }
    pathlib.Path(args.json).write_text(json.dumps(res, indent=1) + "\n", encoding="utf-8")

    by_obj = collections.Counter(f"{r}:{o}({s})" for r, o, s, *_ in stuck)
    print("shift test: what still assumes a fixed address")
    print(f"  absolute pins in the lcf    {res['pinsBefore']:5d} before relative_pins, {res['pinsAfter']} left")
    me = src["self"]
    print(f"  source address literals     module {me['module']}, tcm {me['tcm']}, shared {me['shared']}, "
          f"mmio {me['mmio']}, hw {me['hw']} (named definitions: {me['defs']}); "
          f"address comments {me['comments']}")
    n1 = src["N1"]
    print(f"    (ov007/dsmt, N1's)        module {n1['module']}, tcm {n1['tcm']}, shared {n1['shared']}, "
          f"mmio {n1['mmio']}, hw {n1['hw']}; address comments {n1['comments']}")
    print(f"  ambiguous relocs in gaps    {gap_amb} (module:overlays(...) from cartridge bytes); "
          f"broken in this layout: {counts['ambiguousBroken']}")
    print(f"  address words, moved image  {counts['moved']} moved, {counts['stuck']} stuck at their retail value "
          f"(+{counts['checked']} checked not pointers, +{counts['stuckData']} address-like data with no symbol there), "
          f"{counts['other']} other, "
          f"ambiguous pointers between overlays that moved apart: {counts['ambiguousAtRisk']} at risk, "
          f"{counts['ambiguousBroken']} broken")
    for (r, o, s, a, v, n) in stuck[:args.list]:
        print(f"    stuck {r:5s} retail 0x{a:08x} {o}({s}): 0x{v:08x} {n}")
    for (r, o, s, a, v, n) in others[:args.list]:
        print(f"    other {r:5s} retail 0x{a:08x} {o}({s}): 0x{v:08x} {n}")
    if len(stuck) > args.list:
        print(f"    ... {len(stuck) - args.list} more in {args.json}")
    risk_by = collections.Counter(f"{r}:{o}" for r, o, *_ in risky)
    if risk_by:
        print("  at-risk pointers by object: " + ", ".join(f"{k} {v}" for k, v in risk_by.most_common(12)))
    if by_obj:
        print("  stuck words by object: " + ", ".join(f"{k} {v}" for k, v in by_obj.most_common(12)))


def not_pointers():
    """{REGION: {retail addresses}} of config/modbuild/not-pointers.txt."""
    out = {}
    for l in (REPO / "config" / "modbuild" / "not-pointers.txt").read_text(encoding="utf-8").splitlines():
        p = l.split()
        if p and not p[0].startswith("#"):
            out.setdefault(p[0], set()).add(int(p[1], 16))
    return out


def reloc_froms():
    """{REGION: {retail from address: target region or None}}: where relocs.txt
    says a pointer is, and into which module when it names one."""
    root = REPO / "config" / "arm9"
    out = {}
    for m, region in [(root, "ARM9"), (root / "itcm", "ITCM"), (root / "dtcm", "DTCM")] + \
            [(p, p.name.upper()) for p in sorted((root / "overlays").iterdir())]:
        rows = {}
        for a, mod in re.findall(r"^from:0x(\w+) .*module:(\S+)", (m / "relocs.txt").read_text(
                encoding="utf-8"), re.M):
            o = re.fullmatch(r"overlay\((\d+)\)", mod)
            rows[int(a, 16)] = f"OV{int(o[1]):03d}" if o else {"main": "ARM9", "itcm": "ITCM",
                                                              "dtcm": "DTCM"}.get(mod)
        out[region] = rows
    return out


def symbol_starts(elf):
    out = set()
    with open(elf, "rb") as f:
        for s in ELFFile(f).get_section_by_name(".symtab").iter_symbols():
            if s.name and not s.name.startswith("$") and s["st_info"]["type"] != "STT_SECTION":
                out.add(s["st_value"])
    return out


def ambiguous_gap_relocs():
    """module:overlays(...) relocations whose `from` lies outside every source range."""
    root = REPO / "config" / "arm9"
    total, by = 0, collections.Counter()
    for m in [root, root / "itcm", root / "dtcm"] + sorted((root / "overlays").iterdir()):
        rngs, cur = [], None
        for l in (m / "delinks.txt").read_text(encoding="utf-8").splitlines():
            if l and not l[0].isspace():
                cur = l
            mm = re.match(r"\s+(\.\S+)\s+start:0x(\w+)\s+end:0x(\w+)", l)
            if mm and cur:
                rngs.append((int(mm[2], 16), int(mm[3], 16)))
        rngs.sort()
        st = [r[0] for r in rngs]
        for l in (m / "relocs.txt").read_text(encoding="utf-8").splitlines():
            if "module:overlays(" not in l:
                continue
            a = int(re.search(r"from:0x(\w+)", l)[1], 16)
            k = bisect.bisect_right(st, a) - 1
            if not (k >= 0 and rngs[k][0] <= a < rngs[k][1]):
                total += 1
                by["main" if m == root else m.name] += 1
    return total, dict(by.most_common())


if __name__ == "__main__":
    main()
