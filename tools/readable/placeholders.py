#!/usr/bin/env python3
"""List the names in src/ and include/ that still read as placeholders.

    python3 tools/readable/placeholders.py                 counts per class
    python3 tools/readable/placeholders.py --list          every name, its class, uses and files
    python3 tools/readable/placeholders.py --files         names per file
    python3 tools/readable/placeholders.py --json OUT      everything, for scripts

A placeholder is a name that says where a value sits instead of what it is:

  offset      an offset spelled in the name: unk_1c, m_unk3cc, word_d0, byte_b9, half34,
              m_particle_handle_3c_8, is_unk42_c_set, param08_mode_is2, v40, b9, f1c, slot_14,
              slot4; pad_12, reserved_14, unused, unread, dummy when
              code reads them as members (padding nobody reads, or that only receives a value, is padding)
              b9, w1, nib1 when code reads them as members
  address     a RAM address spelled in the name: Absorb0204405C, S0209Ee90
  register    a register or a stack slot: r6, sp_10, var_2c, lr, ip (outside asm bodies)
  position    a parameter, local or method named after its position: a1, arg2, param0, p3, m3
              (x0, y1, t2, v1 and the like stay: they are the usual letters of a formula)
  generic     tmp, temp, temp_vec, foo, thing, stuff, and numbered generics: data2, buf1, ptr3, flags2
  numbered    an enumerator or flag named by its value: KIND_5, STATE_2, MODE_1
  type        a declared type named by a letter or a size: T, Q, B72, S18A, Off9, Thing
  helper      a function named after its shape, not its job: helper, helper2, do_thing_1, sub_xx,
              func1, impl, routine

Code is read without comments, strings or asm bodies, so a register in an asm body or a
word in a comment never counts. A name the ROM spells as a string (typeinfo, debug names)
cannot change and is not listed.
"""
import argparse
import collections
import json
import pathlib
import re
import sys

REPO = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO / "tools" / "readable"))
from convention import code_files, tokens  # noqa: E402
from rewrite_audit import rom_strings  # noqa: E402

COMMENT = re.compile(r'("(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\')|//[^\n]*|/\*.*?\*/', re.S)

HEX = r"(?=[0-9a-f_]*[0-9])[0-9a-f]{1,4}(?:_[0-9a-f]{1,2})?"
TYPES = set("u8 u16 u32 u64 s8 s16 s32 s64 vu8 vu16 vu32 vs8 vs16 vs32 f32 f64 fx16 fx32 fx64 fx64c".split())
OFFSET = [
    re.compile(r"^(?:[msg]_)?unk(?:nown)?(?:_?[0-9a-fA-F]+[a-z]?)?(?:_[0-9a-f]+)*$", re.I),
    re.compile(r"^(?:[msg]_)?(?:field|member|offset|ofs|word|dword|half|hword|byte|slot|get|set|"
               r"u8|u16|u32|s8|s16|s32)_?(?=[0-9a-f]*[0-9])[0-9a-f]{2,4}$"),
    re.compile(r"^(?:[msg]_)?(?:word|dword|half|hword|byte|field|member)_?[0-9a-f]{1,4}$"),
    re.compile(r"^[bhwdf](?=[0-9a-f_]*[0-9])[0-9a-f]{2,4}(?:_[0-9a-f])?$"),
    re.compile(r"^(?:.*_)?unk(?:nown)?[0-9a-f]*(?:_.*)?$"),
    re.compile(r"^v(?=[0-9a-f]*[0-9])[0-9a-f]{2}$|^slot_?[0-9a-f]{1,2}$|^(?:.*_)?param[0-9a-f]{2}(?:_.*)?$"),
    re.compile(r"^(?:[msg]_)?[a-z][a-z0-9]*(?:_[a-z][a-z0-9]*)*_(?=[0-9a-f_]*[0-9])(?=[0-9a-f_]*[a-f]|[0-9]{3})"
               r"[0-9a-f]{2,4}(?:_[0-9a-f])?$"),
]
TAIL = re.compile(r"^(?:[msg]_)?([a-z]+)([0-9][0-9a-f]*)$")
WIDTHS = ("16", "32", "64", "128", "256", "512", "1024", "2048", "4096", "8000")
VIRTUAL = re.compile(r"^(?:virtual|vfunc|vf|method)_?[0-9a-f]+$|^(?:Entry|entry|rec)[0-9]+$")


def tail_offset(name):
    """A word and the offset it was found at: p39a, v40, e43c, old9c, state3a, b408."""
    m = TAIL.match(name)
    if not m:
        return False
    pre, run = m.groups()
    if run in WIDTHS:
        return False
    if re.search(r"[a-f]", run) or len(run) >= 3:
        return True
    return len(pre) <= 2 and len(run) == 2 and not re.match(r"^[mpa][0-3][0-3]$", name)


PAD = re.compile(r"^(?:[msg]_)?(?:pad|padding|reserved|unused|dummy|unread)(?:[0-9]*_?[0-9a-f]*)?$|"
                 r"^(?:[msg]_)?(?:pad|unused)[0-9]*_(?:byte_|word_)?[0-9a-f_]+$")
SHORT = re.compile(r"^(?:[bhwd][0-9a-f]|nib[0-9])$")
REGISTER = re.compile(r"^(?:r(?:[0-9]|1[0-5])|lr|ip|sp|sp_[0-9a-f]+|sp[0-9][0-9a-f]*|stack_[0-9a-f]+|"
                      r"var_[0-9a-f]+|arg_[0-9a-f]{2,}|loc_?[0-9a-f]+|local_?[0-9a-f]+)$")
POSITION = re.compile(r"^(?:a|arg|param|p|in|out|m)[0-9]$|^(?:a|arg|param)1[0-9]$|^(?:arg|param)_[0-9]$")
GENERIC = re.compile(r"^(?:[msg]_)?(?:tmp|temp|foo|bar|baz|thing|stuff|misc|something|whatever|"
                     r"blah|xxx|todo)[0-9]*$|^(?:[msg]_)?(?:data|buf|val|var|ptr|obj|value|item|flag|flags|off|"
                     r"offset)[0-9]$|^(?:[msg]_)?(?:tmp|temp)_[a-z0-9_]+$")
HELPER = re.compile(r"^(?:helper|helper_?[0-9]+|[a-z0-9_]*_helper[0-9]*|sub_[0-9a-f]*[0-9][0-9a-f]*|"
                    r"func[0-9]+|fn[0-9]+|impl[0-9]*|routine[0-9]*|do_(?:it|stuff|thing|work)[0-9]*|"
                    r"[a-z0-9_]*_part[0-9]+|[a-z0-9_]*_step[0-9]+|inline_fn|inline_func|"
                    r"(?:set|clear|clr|get|is|has|test|check)_(?:flag|bit|mode|state)_?(?=[0-9a-f]*[0-9])[0-9a-f]+)$")
ADDRESS = re.compile(r"^.*(?:^|[A-Za-z_])0[12][0-9A-Fa-f]{6}(?:[^0-9A-Fa-f].*)?$")
NUMBERED = re.compile(r"^(?:[A-Z][A-Z0-9]*_)*(?:KIND|TYPE|MODE|STATE|FLAG|CASE|PHASE|STEP|VARIANT|"
                      r"BIT)_?[0-9]+$|^(?:.*_)?(?:bit|flag)_?(?:0x_?)?[0-9a-f]*_?x?(?=[0-9a-f]*[0-9])[0-9a-f]{2,8}$|"
                      r"^(?:init_|enter_|update_|exit_)?(?:state|step|mode|phase)[0-9]+[a-z]?(?:_value)?$")
ALLOWED = {
    "on_face_1": "terrain edge labels: the face reached through edge 1, 2, 3",
    "on_face_2": "", "on_face_3": "",
    "on_vertex_12": "the vertex shared by edges 1 and 2", "on_vertex_23": "", "on_vertex_31": "",
    "denom_12": "the denominator of the edge from vertex 1 to vertex 2", "denom_23": "", "denom_31": "",
}
REGISTER_FILES = ("include/nitro/os/os_cpu_context.h", "src/lib/nitro/os/os_exceptions.c",
                  "src/lib/nitro/os/os_threads.c")
TYPE_DECL = re.compile(r"\b(?:class|struct|union|enum)\s+([A-Za-z_]\w*)\s*[:{]|\}\s*([A-Za-z_]\w*)\s*;")
TYPE_NAME = re.compile(r"^(?:[A-Z]|[A-Z][a-z]?[0-9][0-9A-Za-z]{0,3}|[A-Z]{1,3}[0-9]+[A-Za-z]?|Off[0-9]+|G[A-Z][a-z][0-9a-f]+|"
                       r"Thing|Stuff|Elem[A-Z]?|Obj|Tbl|Blk|Tmp|Temp|Sub|Src|Dst|Ctx|Desc|Unknown[A-Za-z]*|Unk[A-Za-z0-9]*)$")
CLASSES = (("offset", None), ("address", ADDRESS), ("register", REGISTER), ("position", POSITION), ("generic", GENERIC),
           ("helper", HELPER), ("numbered", NUMBERED), ("type", None))


VAGUE_TYPES = set()


def classify(name):
    if name in TYPES or name in ALLOWED:
        return None
    if name in VAGUE_TYPES:
        return "type"
    if ADDRESS.match(name):
        return "address"
    if PAD.match(name):
        return "pad"
    if SHORT.match(name):
        return "short"
    if any(p.match(name) for p in OFFSET) or VIRTUAL.match(name):
        return "offset"
    for cls, pat in CLASSES[1:]:
        if pat is not None and pat.match(name):
            return cls
    if tail_offset(name):
        return "offset"
    return None


def declared_types(texts):
    """Type names that say nothing (T, Q, B72, S18A, Off9, Thing, Unknown...), with the files declaring them."""
    out = collections.defaultdict(set)
    for rel, text in texts.items():
        for m in TYPE_DECL.finditer(text):
            name = m.group(1) or m.group(2)
            if TYPE_NAME.match(name):
                out[name].add(rel)
    return out


def stored(toks, i):
    """A member that only receives a value (x->pad = 0;) is not read."""
    nxt = [t[1] for t in toks[i + 1:i + 3]]
    if len(nxt) == 2 and nxt[0] == "=" and nxt[1] != "=":
        return True
    if not nxt or nxt[0] != ";":
        return False
    back = [t[1] for t in toks[max(0, i - 6):i]]
    if "=" not in back:
        return False
    j = len(back) - 1 - back[::-1].index("=")
    return j > 0 and classify(back[j - 1]) in ("pad", "short")


def scan():
    romwords = rom_strings(REPO)
    texts = {}
    for p in code_files():
        texts[str(p.relative_to(REPO))] = COMMENT.sub(lambda m: m.group(1) or " ", p.read_text(errors="replace"))
    declared = declared_types(texts)
    VAGUE_TYPES.update(n for n in declared if n not in romwords)
    uses = collections.defaultdict(collections.Counter)
    read = collections.defaultdict(collections.Counter)
    for rel, text in texts.items():
        prev = None
        toks = [t for t in tokens(text) if not (t[0] == "other" and t[1] in " \t\r\f\v")]
        for i, (kind, tok, in_asm, _) in enumerate(toks):
            if kind == "id" and not in_asm and tok not in romwords:
                cls = classify(tok)
                if cls == "register" and rel in REGISTER_FILES:
                    cls = None
                if cls == "type" and rel not in declared[tok]:
                    cls = None
                if cls:
                    uses[tok][rel] += 1
                    if cls in ("pad", "short") and prev in (".", ">") and not stored(toks, i):
                        read[tok][rel] += 1
            if kind != "nl":
                prev = tok
    return uses, read


def table(found):
    uses, read_pads = found
    rows = {}
    for name, files in uses.items():
        cls = classify(name)
        if cls in ("pad", "short"):
            if name not in read_pads:
                continue
            files = {f: files[f] for f in read_pads[name]}
            cls = "offset"
        rows[name] = {"class": cls, "uses": sum(files.values()), "files": dict(files)}
    return rows


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--list", action="store_true")
    ap.add_argument("--files", action="store_true")
    ap.add_argument("--json")
    a = ap.parse_args()
    rows = table(scan())
    if a.json:
        pathlib.Path(a.json).write_text(json.dumps(rows, indent=1, sort_keys=True))
    if a.list:
        for name in sorted(rows, key=lambda n: (rows[n]["class"], -rows[n]["uses"], n)):
            r = rows[name]
            print(f"{r['class']:9} {r['uses']:5} {name:40} {' '.join(sorted(r['files']))}")
    if a.files:
        per = collections.defaultdict(list)
        for name, r in rows.items():
            for f in r["files"]:
                per[f].append(name)
        for f in sorted(per):
            print(f"{f}: {' '.join(sorted(per[f]))}")
    by = collections.Counter(r["class"] for r in rows.values())
    occ = collections.Counter()
    pairs = collections.Counter()
    for r in rows.values():
        occ[r["class"]] += r["uses"]
        pairs[r["class"]] += len(r["files"])
    for cls, _ in CLASSES:
        print(f"{cls:9} {by[cls]:5} names {pairs[cls]:5} name-file pairs {occ[cls]:6} uses")
    print(f"{'total':9} {len(rows):5} names {sum(pairs.values()):5} name-file pairs {sum(occ.values()):6} uses")
    return 0


if __name__ == "__main__":
    sys.exit(main())
