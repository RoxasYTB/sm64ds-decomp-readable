#!/usr/bin/env python3
"""What this tree still shares with the decomp it was seeded from.

    python3 tools/readable/rewrite_audit.py BASE [--md notes/rewrite-audit.md] [--json out.json]

BASE is a git checkout of the seed decomp. Both trees are read through
`git ls-files`, so build outputs and local files never count.

Seven measures, each split into what the ROM or the toolchain imposes and what
is a free choice:

  files     tracked paths, same path, same basename, same bytes
  tus       translation units cut at the same address ranges
  tools     build scripts and tools: lines also found in the seed's tools
  headers   header lines also found in the seed's headers
  names     symbol names at the same address; RTTI/debug strings and SDK APIs
            are imposed, the rest is free
  types     type names declared in headers, same split
  code      source lines found verbatim in the seed, and lines inside runs of
            WINDOW identical lines; asm bodies and literal-only lines are counted apart (imposed)
"""
import argparse
import collections
import hashlib
import json
import os
import pathlib
import re
import subprocess
import sys

WINDOW = 6
TEXT_EXT = {".c", ".cpp", ".h", ".hpp", ".inc", ".py", ".sh", ".txt", ".yaml", ".yml",
            ".json", ".jsonl", ".md", ".tsv", ".lcf", ".s", ".toml", ".cfg", ""}
SDK_PREFIX = re.compile(
    r"^_*(OS|OSi|GX|GXi|GXS|GXx|G2|G2x|G2S|DC|IC|G3|G3X|G3i|FX|FXi|MI|MIi|SVC|CARD|CARDi|FS|FSi|PXI|PXIi|SND|SNDi|"
    r"CP|CPi|CTRDG|CTRDGi|WM|WMi|WMSP|MB|MBi|NNS|NNSi|NNSG2d|NNSG3d|NNSSnd|NNSFnd|WBT|WBTi|PM|PMi|"
    r"TP|TPi|RTC|RTCi|SPI|SPIi|DGT|DGTi|MATH|MATHi|MTX|VEC|CRYPTO|ISD|ISDi|PAD|PADi|OS_|EXI|STD|"
    r"MBP|DWC|NHTTP|SOC|CPS|SSL|WFS|WFSi|WCM|G3OP|FX16|FX32|FX64|FX64C)_")
RUNTIME = re.compile(
    r"^(_|__|mem|str|sprintf|vsnprintf|snprintf|printf|abs|labs|sqrt|sin|cos|atan|atan2|fabs|"
    r"frexp|ldexp|copysign|floor|ceil|fmod|exp|log|pow|qsort|bsearch|rand|srand|malloc|free|"
    r"strtol|atoi|isdigit|isspace|toupper|tolower|scalbn|modf|nan|abort|exit|tan|asin|acos)")
SDK_TYPE = re.compile(
    r"^(OS|OSi|GX|GXS|FS|FSi|WM|WMi|MB|MBi|WBT|WFS|WFSi|PM|PMi|TP|TPi|PXI|CARD|CARDi|CTRDG|CTRDGi|CP|MI|MIi|"
    r"NVRAM|SND|SNDi|NNS|NNSi|RTC|SPI|DGT|MATH)[A-Z]|^(Vec|Mtx)Fx\d")
BASIC_TYPES = set("u8 u16 u32 u64 s8 s16 s32 s64 vu8 vu16 vu32 vu64 vs8 vs16 vs32 vs64 f32 f64 fx16 fx32 fx64 fx64c "
                  "size_t intptr_t uintptr_t ptrdiff_t wchar_t va_list FILE BOOL decform".split())
STANDARD = set("fflush raise wcstombs wctomb sqrt atan2 terminate abort exit abs type_info".split())
KEPT_FILES = {
    ".gitignore": "git reads it by this name",
    ".gitattributes": "git reads it by this name",
    ".clang-format": "clang-format looks for it by this name",
    "README.md": "GitHub shows it as the front page by this name",
    "LICENSE": "GitHub reads the licence from this name; its MIT text is the licence's own wording, and keeping it is the owner's call",
}
TOOLCHAIN = {
    "BuildInfo": "dsd rom looks it up by name",
    "AutoloadCallback": "dsd rom looks it up by name",
    "NitroMain": "the SDK crt0 calls it",
    "NitroStartUp": "the SDK crt0 calls it",
    "NitroStaticInit": "the SDK crt0 calls it",
}
OPERATORS = re.compile(r"^_Z(nw|na|dl|da)[jmPv]")
SDK_HW = re.compile(r"^(REG|HW|SDK|reg)_")
CONSTANTS = {"NULL", "TRUE", "FALSE"}
SDK_HEADER_DIRS = ("include/nitro/", "include/nnsys/", "include/msl/", "include/runtime/")


def rom_actor_names(root):
    """ACTOR_ names spelled from the actor name table in arm9 (KURIBO, WANWAN, OBJ_KEY...)."""
    data = (root / "extracted" / "dsd" / "arm9" / "arm9.bin").read_bytes()
    return {"ACTOR_" + m.group(1).decode() for m in re.finditer(rb"(?<=\x00)([A-Z][A-Z0-9_]{1,30})\x00", data)}


def rom_file_names(root):
    """ASSET_ names spelled from the cartridge's file names (packed archives included)."""
    names = set()
    for p in (root / "extracted" / "dsd" / "files").rglob("*"):
        if p.is_file():
            names.add(p.name)
            if p.suffix == ".narc":
                names.update(m.group().decode() for m in re.finditer(rb"[A-Za-z0-9_]+\.[a-z0-9]{2,4}", p.read_bytes()))
    return {"ASSET_" + re.sub(r"[^A-Za-z0-9]", "_", n).upper() for n in names}


def sdk_fields(root, files):
    """Member names of the SDK API structs (VecFx32 x/y/z, MtxFx43 m, FSArchive list...)."""
    out = set()
    for rel in files:
        if not rel.startswith(SDK_HEADER_DIRS) or not rel.endswith(".h"):
            continue
        text = re.sub(r"//.*|/\*.*?\*/", "", read(root, rel), flags=re.S)
        for m in re.finditer(r"\b(?:struct|union)\s*(\w*)\s*\{", text):
            depth, j = 0, m.end() - 1
            while j < len(text):
                depth += {"{": 1, "}": -1}.get(text[j], 0)
                if depth == 0:
                    break
                j += 1
            tail = re.match(r"\}\s*(\w*)", text[j:])
            if SDK_TYPE.match(m.group(1)) or tail and SDK_TYPE.match(tail.group(1) or ""):
                body = text[m.end():j]
                out.update(re.findall(r"(\w+)\s*(?:\[[^\]]*\]\s*)*(?::\s*\w+\s*)?[;,]", body))
    return out


def stdlib_import(n):
    m = re.match(r"^(?:import|from)\s+([A-Za-z_]\w*)[\w.]*(?:\s+import\s+[\w, ]+)?$", n)
    return bool(m) and m.group(1) in sys.stdlib_module_names


def imposed_line(n, words):
    """A line made only of words the C language, the SDK, the toolchain or the ROM fix."""
    if n.startswith("#pragma") or n.startswith("# pragma"):
        return True
    s = re.sub(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', "", n)
    s = re.sub(r"\b(?:0[xX][0-9a-fA-F]+|\d[\w.]*)\b", "", s)
    for w in re.findall(r"[A-Za-z_]\w*", s):
        if not (w in words or SDK_PREFIX.match(w) or SDK_TYPE.match(w) or SDK_HW.match(w)
                or w.startswith("__") or w in STANDARD or w in TOOLCHAIN or w in BASIC_TYPES or w in CONSTANTS):
            return False
    return True
TRIVIAL = re.compile(r"^[{}();,\s]*$|^(else|break;|return;|continue;|default:|do|#endif|#else|"
                     r"public:|private:|protected:|\}\s*while.*|\};?|#pragma once)$")


def tracked(root):
    out = subprocess.run(["git", "-C", str(root), "ls-files", "-z"], capture_output=True, check=True).stdout
    return [p for p in out.decode().split("\0") if p]


def read(root, rel):
    try:
        return (root / rel).read_text(encoding="utf-8", errors="replace")
    except (IsADirectoryError, FileNotFoundError):
        return ""


def norm(line):
    return " ".join(line.split())


def meaningful(line):
    n = norm(line)
    if len(n) < 8 or TRIVIAL.match(n):
        return None
    return n


def area(rel):
    top = rel.split("/", 1)[0]
    if "/" not in rel:
        return "root"
    return top


LITERAL_ONLY = re.compile(r"""^(?:\s|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|-?(?:0[xX][0-9a-fA-F]+|[0-9][0-9.]*)[uUlLfF]*|[{}(),;+|-])+$""")


def asm_lines(text):
    lines = text.split("\n")
    mask = [False] * len(lines)
    i = 0
    while i < len(lines):
        if re.match(r'^\s*(?:(?:static|extern|inline)\s+|"C"\s+)*asm\b', lines[i]) or \
                re.match(r"^\s*(asm|__asm)\s*\{", lines[i].strip()):
            depth, j, opened = 0, i, False
            while j < len(lines):
                depth += lines[j].count("{") - lines[j].count("}")
                opened = opened or "{" in lines[j]
                mask[j] = True
                if opened and depth <= 0:
                    break
                j += 1
            i = j + 1
            continue
        i += 1
    return mask


def module_configs(root, files):
    mods = {}
    for rel in files:
        m = re.match(r"config/arm9/(?:(itcm|dtcm)/|overlays/(ov\d+)/)?(delinks|symbols)\.txt$", rel)
        if m:
            mods.setdefault(m.group(1) or m.group(2) or "main", {})[m.group(3)] = rel
        m = re.match(r"config/rom/(main|itcm|dtcm|ov\d+)/(units|labels)\.txt$", rel)
        if m:
            mods.setdefault(m.group(1), {})[{"units": "delinks", "labels": "symbols"}[m.group(2)]] = rel
    return mods


def tus(root, rel):
    out, cur = {}, None
    for line in read(root, rel).split("\n"):
        if line and not line[0].isspace() and line.rstrip().endswith(":"):
            cur = line.rstrip()[:-1]
            out[cur] = set()
        elif cur and "start:" in line:
            m = re.search(r"(\.\w+)\s+start:(0x[0-9a-f]+)\s+end:(0x[0-9a-f]+)", line)
            if m:
                out[cur].add(m.groups())
    return {k: frozenset(v) for k, v in out.items() if v}


def symbols(root, rel):
    out = {}
    for line in read(root, rel).split("\n"):
        m = re.match(r"^(\S+)\s+kind:(\w+)\S*\s+addr:(0x[0-9a-f]+)", line)
        if m:
            out[(m.group(2), m.group(3))] = m.group(1)
    return out


def rom_strings(root, typeinfo_only=False):
    """Names the cartridge spells: the parts of its typeinfo name strings (7daTrs_c,
    N5dPa_c7level_cE) and, unless typeinfo_only, its zero-terminated strings that are
    a whole identifier (debug names)."""
    words = set()
    for p in (root / "extracted/dsd").rglob("*.bin"):
        for m in re.finditer(rb"(?<![\x21-\x7e])([\x21-\x7e]{2,})\x00", p.read_bytes()):
            s = m.group(1).decode()
            if not typeinfo_only and re.fullmatch(r"[A-Za-z_]\w*", s):
                words.add(s)
            i, parts = (1 if s.startswith("N") else 0), []
            while i < len(s) and s[i].isdigit():
                j = i
                while j < len(s) and s[j].isdigit():
                    j += 1
                w = s[j:j + int(s[i:j])]
                if len(w) != int(s[i:j]) or not re.fullmatch(r"[A-Za-z_]\w*", w):
                    parts = []
                    break
                parts.append(w)
                i = j + len(w)
            whole = i == len(s) and not s.startswith("N") or s.startswith("N") and s[i:] == "E"
            if parts and whole and all(len(w) >= 2 for w in parts) and max(map(len, parts)) >= 4:
                words.update(parts)
    return words


def rom_fact_table(text, romwords):
    """A units.txt / labels.txt made only of section ranges and SDK or ROM-spelled names."""
    for line in text.splitlines():
        if not line.strip() or re.match(r"^\s+\.\w+\s+start:0x[0-9a-f]+\s+end:0x[0-9a-f]+\s+kind:\w+\s+align:\d+$", line):
            continue
        m = re.match(r"^(\S+)\s+kind:", line)
        if m and classify_name(m.group(1), romwords) != "free":
            continue
        return False
    return True


def ident_parts(name):
    if not name.startswith("_Z"):
        return [name.split("$")[0]]
    parts, i, s = [], 0, name
    while i < len(s):
        if s[i].isdigit() and s[i - 1] in "CD" and s[i] in "0123" and s[i + 1:i + 2] in ("E", "I"):
            i += 1
        elif s[i].isdigit():
            j = i
            while j < len(s) and s[j].isdigit():
                j += 1
            n = int(s[i:j])
            parts.append(s[j:j + n])
            i = j + n
        else:
            i += 1
    return [p for p in parts if p]


def classify_name(name, romwords):
    name = re.sub(r"^_ZTh[nv]-?\d+_(?:-?\d+_)?", "_Z", name)
    if name in TOOLCHAIN or name in STANDARD or name in BASIC_TYPES or name.startswith("SDK_") or OPERATORS.match(name):
        return "sdk"
    if not name.startswith("_Z") and SDK_TYPE.match(name):
        return "sdk"
    if re.match(r"^(@\d+|\.L_?\w+|\w*\$\d+)$", name):
        return "sdk"
    if not name.startswith("_Z") and (SDK_PREFIX.match(name) or RUNTIME.match(name)):
        return "sdk"
    parts = [p for p in ident_parts(name) if not re.fullmatch(r"[A-Z]?\d*|E?v?|Ev", p)]
    if parts and all(p in TOOLCHAIN for p in parts):
        return "sdk"
    if parts and all(SDK_PREFIX.match(p) or SDK_TYPE.match(p) or p in STANDARD or p == "std"
                     or RUNTIME.match(p) and p.startswith("__") for p in parts):
        return "sdk"
    if parts and all(p in romwords or SDK_PREFIX.match(p) or SDK_TYPE.match(p) or p in STANDARD or p == "std"
                     or RUNTIME.match(p) and p.startswith("__") for p in parts):
        return "rom"
    return "free"


TYPE_DECL = re.compile(r"^\s*(?:typedef\s+)?(?:struct|class|union|enum(?:\s+class)?)\s+([A-Za-z_]\w*)\s*(?:[:{]|$)|"
                       r"^\s*typedef\b.*?\b([A-Za-z_]\w*)\s*(?:\[[^\]]*\])?\s*;\s*$|"
                       r"^\s*\}\s*([A-Za-z_]\w*)\s*;")


def type_names(root, files):
    """Names declared as types. `} name;` closes a typedef only when `typedef` opened the block;
    otherwise it declares a member or a variable of an unnamed struct, which is no type."""
    out = set()
    for rel in files:
        if rel.endswith((".h", ".hpp")) or rel.startswith(("include/", "lib/")) and rel.endswith(".h"):
            stack, stmt = [], ""
            for line in read(root, rel).split("\n"):
                m = TYPE_DECL.match(line)
                closing = re.match(r"^\s*\}\s*([A-Za-z_]\w*)\s*;", line)
                if m and not (closing and not (stack and stack[-1])):
                    out.add(next(g for g in m.groups() if g))
                for ch in re.sub(r'"(?:\\.|[^"\\])*"|//.*', "", line):
                    if ch == "{":
                        stack.append(bool(re.search(r"\btypedef\b", stmt)))
                        stmt = ""
                    elif ch == "}":
                        if stack:
                            stack.pop()
                        stmt = ""
                    elif ch == ";":
                        stmt = ""
                    else:
                        stmt += ch
                stmt += " "
    return out


def is_code(rel):
    return rel.endswith((".c", ".cpp", ".h", ".hpp", ".inc", ".s"))


def is_tool(rel):
    return (rel.startswith("tools/") or rel.endswith(".sh") or rel.endswith(".py")) and not is_code(rel)


def windows(seq, k):
    for i in range(len(seq) - k + 1):
        yield i, hashlib.blake2b("\n".join(seq[i:i + k]).encode(), digest_size=8).digest()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("base")
    ap.add_argument("--root", default=pathlib.Path(__file__).resolve().parents[2])
    ap.add_argument("--md")
    ap.add_argument("--json")
    a = ap.parse_args()
    ours, base = pathlib.Path(a.root), pathlib.Path(a.base)
    of, bf = tracked(ours), tracked(base)
    bset, bnames = set(bf), collections.Counter(pathlib.PurePath(p).name for p in bf)
    bhash = {}
    for rel in bf:
        p = base / rel
        if p.is_file():
            bhash.setdefault(hashlib.sha1(p.read_bytes()).hexdigest(), rel)

    R = {}
    per = collections.defaultdict(lambda: collections.Counter())
    for rel in of:
        p = ours / rel
        if not p.is_file():
            continue
        ar = area(rel)
        c = per[ar]
        c["files"] += 1
        c["same_path"] += rel in bset
        c["same_name"] += pathlib.PurePath(rel).name in bnames
        same_bytes = hashlib.sha1(p.read_bytes()).hexdigest() in bhash
        c["same_bytes"] += same_bytes
        if rel in bset:
            R.setdefault("same_paths", []).append(rel)
        if same_bytes:
            R.setdefault("same_bytes", []).append(rel)
    R["files"] = {k: dict(v) for k, v in sorted(per.items())}

    om, bm = module_configs(ours, of), module_configs(base, bf)
    tu = collections.Counter()
    sym = collections.Counter()
    romwords = rom_strings(ours)
    free_same = []
    for mod, cfg in om.items():
        bcfg = bm.get(mod, {})
        if "delinks" in cfg:
            ot = tus(ours, cfg["delinks"])
            bt = set(tus(base, bcfg["delinks"]).values()) if "delinks" in bcfg else set()
            bpaths = set(tus(base, bcfg["delinks"]).keys()) if "delinks" in bcfg else set()
            for path, ranges in ot.items():
                tu["tus"] += 1
                tu["same_ranges"] += ranges in bt
                tu["same_path"] += path in bpaths
        if "symbols" in cfg:
            os_ = symbols(ours, cfg["symbols"])
            bs = symbols(base, bcfg["symbols"]) if "symbols" in bcfg else {}
            for key, name in os_.items():
                kind = "func" if key[0] == "function" else "data"
                sym[kind + "_total"] += 1
                if bs.get(key) == name:
                    cls = classify_name(name, romwords)
                    sym[f"{kind}_same_{cls}"] += 1
                    if cls == "free":
                        free_same.append(name)
    R["tus"] = dict(tu)
    R["names"] = dict(sym)
    R["names_free_sample"] = sorted(free_same)[:60]

    ot, bt = type_names(ours, of), type_names(base, bf)
    same = ot & bt
    tc = collections.Counter(classify_name(n, romwords) for n in same)
    R["types"] = {"total": len(ot), "same": len(same), **{f"same_{k}": v for k, v in tc.items()},
                  "free_sample": sorted(n for n in same if classify_name(n, romwords) == "free")[:60]}

    def corpus(root, files, pred, words=None):
        lines, seqs = collections.Counter(), {}
        for rel in files:
            if not pred(rel) or not (root / rel).is_file():
                continue
            text = read(root, rel)
            mask = asm_lines(text) if is_code(rel) else None
            seq = []
            for i, line in enumerate(text.split("\n")):
                n = meaningful(line)
                if n is None:
                    continue
                kind = "asm" if mask and mask[i] or is_code(rel) and LITERAL_ONLY.match(n) else \
                    "api" if words is not None and is_code(rel) and imposed_line(n, words) else \
                    "api" if words is not None and rel.endswith(".py") and stdlib_import(n) else \
                    "api" if words is not None and rel == "LICENSE" else "code"
                seq.append((n, kind))
            seqs[rel] = seq
            lines.update(n for n, _ in seq)
        return lines, seqs

    def compare(pred_ours, pred_base, label):
        bl, bseq = corpus(base, bf, pred_base)
        bw = set()
        for seq in bseq.values():
            bw.update(h for _, h in windows([n for n, _ in seq], WINDOW))
        _, oseq = corpus(ours, of, pred_ours, imposed_words)
        c = collections.Counter()
        worst = []
        for rel, seq in oseq.items():
            texts = [n for n, _ in seq]
            covered = [False] * len(seq)
            for i, h in windows(texts, WINDOW):
                if h in bw:
                    for j in range(i, i + WINDOW):
                        covered[j] = True
            fc = collections.Counter()
            for (n, kind), cov in zip(seq, covered):
                is_asm = kind == "asm"
                k = "asm" if is_asm else "code"
                c[k + "_lines"] += 1
                c[k + "_same_line"] += n in bl
                c[k + "_in_block"] += cov
                c["api_in_block"] += cov and kind == "api"
                fc["n"] += not is_asm
                fc["b"] += cov and kind == "code"
            if fc["n"]:
                worst.append((fc["b"], fc["n"], rel))
        worst.sort(reverse=True)
        R[label] = dict(c)
        R[label + "_worst"] = [f"{b}/{n} {rel}" for b, n, rel in worst[:25]]

    import convention
    imposed_words = (set(convention.KEYWORDS) | rom_file_names(ours) | sdk_fields(ours, of)
                     | rom_strings(ours, typeinfo_only=True) | rom_actor_names(ours))
    for d in module_configs(ours, of).values():
        imposed_words.update(n for n in symbols(ours, d["symbols"]).values()
                             if not n.startswith("_Z") and classify_name(n, romwords) == "sdk")
    srcpred = lambda r: is_code(r) and not r.endswith((".h", ".hpp")) and not r.startswith(("tools/",))
    hdrpred = lambda r: r.endswith((".h", ".hpp")) and not r.startswith("tools/")
    compare(srcpred, srcpred, "code")
    compare(hdrpred, hdrpred, "headers")
    toolpred = lambda r: is_tool(r) or r.endswith((".lcf",)) or r in ("build.sh", "Makefile")
    compare(toolpred, lambda r: is_tool(r) or r.endswith(".lcf"), "tools")
    cfgpred = lambda r: r.startswith("config/") and not re.search(r"/(relocs|delinks|symbols|pointers|units|labels)\.txt$", r)
    compare(cfgpred, cfgpred, "config")
    otherpred = lambda r: r.startswith(("notes/", "docs/", "symbols/", "nearmiss/")) or "/" not in r and not r.endswith(".sh")
    compare(otherpred, otherpred, "docs")

    def pct(a, b):
        return 100.0 * a / b if b else 0.0

    totals = {}
    for k in ("code", "headers", "tools", "config", "docs"):
        d = R[k]
        totals[k] = (d.get("code_in_block", 0), d.get("code_lines", 0), d.get("api_in_block", 0))
    allb = sum(v[0] for v in totals.values())
    alln = sum(v[1] for v in totals.values())
    alla = sum(v[2] for v in totals.values())
    R["headline"] = {"lines": alln, "in_block": allb, "pct": round(pct(allb, alln), 2),
                     "imposed_in_block": alla, "free_in_block": allb - alla,
                     "free_pct": round(pct(allb - alla, alln), 2)}

    if a.json:
        pathlib.Path(a.json).write_text(json.dumps(R, indent=1))
    md = []
    md.append("# Rewrite audit: what is still taken from the seed decomp\n")
    md.append(f"Generated by `tools/readable/rewrite_audit.py` against the seed tree. "
              f"A line counts as taken when it sits in a run of {WINDOW} or more meaningful lines "
              f"(blank lines, braces and lone keywords skipped, whitespace collapsed) found verbatim in the seed. "
              f"asm bodies and lines made of literals only (string, number and byte tables) are the ROM's own bytes and are counted apart. "
              f"A copied line counts as imposed when every word on it is fixed from outside: C keywords, "
              f"the SDK API (prefixed names, its types and the members of its structs, REG_/HW_ registers), "
              f"the C and C++ standard and runtime (__) names, the names dsd and crt0 look up, class names in the "
              f"cartridge's typeinfo strings, ACTOR_ names from its actor name table, ASSET_ names spelled from its "
              f"file names, #pragma lines (they steer the compiler to the ROM's code), in the tools the imports of the "
              f"Python standard library, and the LICENSE text (the licence's own wording). The table at the end lists "
              f"each of these with what fixes it.\n")
    h = R["headline"]
    md.append(f"**Headline: {h['pct']:.1f} % of {h['lines']:,} meaningful lines (code, headers, tools, config, docs) "
              f"are inside a block copied from the seed; {h['free_pct']:.1f} % ({h['free_in_block']:,} lines) "
              f"hold a word of free choice, the other {h['imposed_in_block']:,} are imposed.**\n")
    md.append("## Lines\n")
    md.append("| area | lines | same line | in a copied block | of which free | copied, imposed words only | asm and literal-only lines (imposed) |")
    md.append("|---|---:|---:|---:|---:|---:|---:|")
    for k in ("code", "headers", "tools", "config", "docs"):
        d = R[k]
        n = d.get("code_lines", 0)
        free = d.get("code_in_block", 0) - d.get("api_in_block", 0)
        md.append(f"| {k} | {n:,} | {pct(d.get('code_same_line', 0), n):.1f} % | "
                  f"{pct(d.get('code_in_block', 0), n):.1f} % | {pct(free, n):.1f} % | {d.get('api_in_block', 0):,} | "
                  f"{d.get('asm_lines', 0):,} |")
    md.append("\n## Files\n")
    md.append("| area | files | same path | same basename | same bytes |")
    md.append("|---|---:|---:|---:|---:|")
    for k, d in R["files"].items():
        n = d["files"]
        md.append(f"| {k} | {n} | {pct(d['same_path'], n):.0f} % | {pct(d['same_name'], n):.0f} % | "
                  f"{pct(d['same_bytes'], n):.0f} % |")
    t = R["tus"]
    md.append("\n## Translation units\n")
    md.append(f"{t.get('tus', 0)} TUs; {pct(t.get('same_ranges', 0), t.get('tus', 0)):.1f} % cut at the same "
              f"address ranges as a seed TU, {pct(t.get('same_path', 0), t.get('tus', 0)):.1f} % at the same path. "
              f"Where a cut follows the ROM's own object boundaries it is imposed; the path never is.\n")
    s = R["names"]
    md.append("## Symbol names (same name at the same address)\n")
    md.append("| kind | total | same, SDK/runtime API or compiler-made | same, in ROM strings (RTTI, debug) | same, free choice |")
    md.append("|---|---:|---:|---:|---:|")
    for k in ("func", "data"):
        n = s.get(k + "_total", 0)
        md.append(f"| {k} | {n:,} | {pct(s.get(k + '_same_sdk', 0), n):.1f} % | {pct(s.get(k + '_same_rom', 0), n):.1f} % | "
                  f"{pct(s.get(k + '_same_free', 0), n):.1f} % |")
    ty = R["types"]
    md.append(f"\n## Type names\n\n{ty['total']} type names declared; {ty['same']} also in the seed "
              f"({ty.get('same_sdk', 0)} SDK, {ty.get('same_rom', 0)} in ROM strings, {ty.get('same_free', 0)} free choice).\n")
    md.append("## Files with the most copied lines\n")
    for k in ("code", "headers", "tools"):
        md.append(f"\n### {k} (lines holding a word of free choice)\n")
        for w in R[k + "_worst"][:15]:
            md.append(f"- {w}")
    md.append("\n## What is left, and what imposes it\n")
    md.append("Everything still shared with the seed falls in one of these. Each row says what fixes it from outside the source.\n")
    md.append("| what | fixed by | how to check |")
    md.append("|---|---|---|")
    for name, why in TOOLCHAIN.items():
        check = ("rename it: dsd rom stops (symbol not found)" if why.startswith("dsd")
                 else "the SDK's crt0 object in the ROM branches to it by name")
        md.append(f"| `{name}` | {why} | {check} |")
    md.append("| `SDK_*` linker symbols | the SDK's crt0 and overlay code read them | they are referenced from the SDK objects in the ROM |")
    md.append("| the SDK API: OS_/GX_/G3OP_/FX32_/FS_/WFSi_... names, OSThread/GXTexFmt... types and their members, "
              "REG_/HW_ registers, the basic typedefs | NitroSDK, NitroSystem and the CodeWarrior runtime: the library code in the ROM is theirs, "
              "and these are its public names | the prefixes in `SDK_PREFIX`, `SDK_TYPE`, `SDK_HW`; struct members from include/nitro, nnsys, msl, runtime |")
    md.append("| the C and C++ standard and runtime: " + ", ".join(f"`{n}`" for n in sorted(STANDARD))
              + ", `operator new`/`delete`, `std::`, `__` names | the C and C++ standards (`__` is reserved to the implementation) | ISO C / C++ |")
    md.append("| class names in the cartridge's typeinfo strings (`7daTrs_c`, `N5dPa_c7level_cE`) | the ROM: RTTI strings | `rom_strings(typeinfo_only=True)` reads them out of extracted/dsd |")
    md.append("| `ACTOR_` names | the ROM: arm9's actor name table (`KURIBO`, `WANWAN`, `OBJ_KEY`...) | `rom_actor_names` |")
    md.append("| `ASSET_` names | the ROM: the cartridge's file names, packed archives included (`kuribo__low_model.bmd`) | `rom_file_names` |")
    md.append("| compiler-made names (`@123`, `$1`, vtables, thunks) | mwccarm | the compiler spells them |")
    md.append("| asm bodies, literal-only lines (number, string and byte tables) | the ROM's own instructions and bytes | counted apart in the Lines table |")
    md.append("| `#pragma` lines | they steer mwccarm to the ROM's code | remove one: the SHA-1 changes |")
    md.append("| imports of the Python standard library in tools/ | Python | `sys.stdlib_module_names` |")
    md.append("| translation-unit cuts at the seed's address ranges | the ROM's own object boundaries | the matching build links each unit at its retail address |")
    md.append("| config/rom/*/pointers.txt rows | the ROM: every pointer dsd finds in the retail image (from, to, kind, module) | `dsd` regenerates the same rows from the ROM |")
    md.append("\n### Files at the seed's path or with its bytes\n")
    for rel in sorted(R.get("same_paths", [])):
        md.append(f"- `{rel}`: " + KEPT_FILES.get(rel, "**free choice**"))
    sb = [r for r in R.get("same_bytes", []) if r not in KEPT_FILES]
    tables = [r for r in sb if r.endswith("/pointers.txt")]
    facts = [r for r in sb if r not in tables and rom_fact_table(read(ours, r), romwords)]
    other = [r for r in sb if r not in tables and r not in facts]
    md.append(f"- same bytes under another path: {len(tables)} pointers.txt tables (ROM facts, above); "
              f"{len(facts)} units.txt/labels.txt of modules with no source of their own, holding only the module's "
              f"section ranges (start, end, alignment: read from the ROM) and SDK names"
              + ("; free choice: " + ", ".join(f"`{r}`" for r in other) if other else ""))
    md.append("\n## Free-choice names still shared (sample)\n")
    md.append(", ".join(f"`{n}`" for n in R["names_free_sample"][:40]) or "none")
    md.append("\n\nTypes: " + (", ".join(f"`{n}`" for n in ty["free_sample"][:40]) or "none"))
    text = "\n".join(md) + "\n"
    if a.md:
        pathlib.Path(a.md).write_text(text)
    print(text if not a.md else f"headline {h['pct']:.1f} % of {h['lines']} lines in copied blocks -> {a.md}")


if __name__ == "__main__":
    main()
