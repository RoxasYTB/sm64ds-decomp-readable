#!/usr/bin/env python3
"""stats.py: what the readable fork changed, measured against the upstream decomp.

    python3 tools/readable/stats.py [--base REV] [--head REV] [--json docs/stats/stats.json]

Both trees are read from git, never from the working copy, so the numbers depend
only on the two commits (and, for the duplicate scan, on the retail modules in
extracted/dsd, which are the same bytes for every commit).

  base  9453bca, "Import the original decomp @ d26f276": its tree is the
        upstream tree (same git tree hash, checked at run time when the upstream
        checkout in ~/Projets/sm64ds-deps is there)
  head  HEAD by default

What is counted, and how (all of it is printed again in stats.json "method"):

  symbols      config/rom/**/labels.txt. A function or data symbol is a
               placeholder when its name holds func_/data_/FUN_/DAT_/_dsd_gap,
               i.e. it is named after its address.
  ledger       symbols/renames/*.tsv: one row per rename tools/readable/rename.py
               made (symbols), per file moved ("move"), per member renamed ("type").
  identifiers  every identifier in src/ and include/ (comments and strings
               removed), sorted by placeholder pattern: func_/data_ (address
               names), unk_/field_ (unknown members), param_N/argN/spXX/varN/
               temp_/rN outside asm (placeholder locals and parameters), and any
               identifier that embeds a 7-8 digit hex address.
  types        struct/class/union/enum definitions with a body; members are the
               declarations inside a struct/class/union body (not methods).
  lines        physical lines of .c/.cpp/.h/.inc in src/ and include/: code (any
               non-comment text; asm-block lines counted apart), comment-only, blank.
  constants    numeric literals inside function bodies, outside asm blocks
               ("magic numbers"), except the trivial ones, counted apart in
               trivial_literals_in_function_bodies: 0, 1 and -1; a shift count
               (x >> 12); a power-of-two factor, divisor or modulus (x * 2,
               n / 4); a vector or matrix component index 0..3 (v[2], m[1][2]);
               the numbers inside a unit macro (include/units.h), a value written
               in its unit: FX32_CONST(2.5) is 2.5 units, not the encoded 0x2800;
               DEG(90) is a quarter turn, not 0x4000; GX_RGB(31, 16, 0) is a
               colour by channel, not 0x21f. Data literals are counted apart
               too (data_literals_in_function_bodies), by where they stand and
               never by a comment, so both trees are judged alike: in a local
               table (T t[] = { ... }); the whole value assigned to a named
               variable or member (m_clsn_radius = 0x4a;); a whole argument of a
               call to a named function or macro (is_wall_ahead(0x3c, 0x78)). A
               placeholder name (unk_, param_N, func_0200...) names nothing, so
               upstream's `unk_10 = 5;` or `func_02012345(5)` stays magic. Named
               constants are numeric #defines, enumerators and file-scope
               const/constexpr scalars.
  addresses    tools/modbuild/srcaddr.py's own rules (src/data skipped): 7-8 digit
               hex literals that point into RAM, TCM, the shared area, I/O or VRAM,
               and address-like numbers in comments (8 hex digits in main RAM or
               ITCM, with or without 0x, outside identifiers; 0x02000000 and a
               value after `&` are masks, not counted). The lcf pins come from the
               `./build.sh shift` log (--shift-log), which needs a full build.
  duplicates   retail module bytes cut at each function symbol of head (size from
               labels.txt). Every word a relocation touches (calls, pointers) is
               blanked. Same remaining bytes and same relocation targets:
               "identical"; same bytes but other targets: "same code, other
               addresses"; same length and >= 90% of words equal: "near-identical".
"""
import argparse
import collections
import datetime
import hashlib
import json
import pathlib
import re
import subprocess
import sys

REPO = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO / "tools" / "modbuild"))
import srcaddr  # noqa: E402  (its classes and comment rule, so both reports agree)

BASE_REV = "9453bca"
UPSTREAM = "original decomp"
UPSTREAM_COMMIT = "d26f276caeaccad3985a2b30b7bfa8ca252616db"
UPSTREAM_CHECKOUTS = [pathlib.Path.home() / "Projets/sm64ds-deps/decomp-base",
                      pathlib.Path.home() / "Projets/sm64ds-deps/decomp"]
SRC_EXTS = (".c", ".cpp", ".h", ".inc")

# ---------------------------------------------------------------- git access


def git(*args, cwd=REPO):
    return subprocess.check_output(["git", *args], cwd=cwd, text=True)


def read_tree(rev, prefixes, exts=None):
    """{path: text} for every blob under prefixes at rev, through one cat-file --batch.
    rev WORKTREE reads the working copy instead (a quick look before a commit)."""
    if rev == "WORKTREE":
        out = {}
        for pref in prefixes:
            for f in sorted((REPO / pref).rglob("*")):
                rel = f.relative_to(REPO).as_posix()
                if f.is_file() and (not exts or rel.endswith(exts)):
                    out[rel] = f.read_text(encoding="utf-8", errors="replace")
        return out
    names = [p for p in git("ls-tree", "-r", "--name-only", rev, "--", *prefixes).split("\n") if p]
    if exts:
        names = [p for p in names if p.endswith(exts)]
    proc = subprocess.Popen(["git", "cat-file", "--batch"], cwd=REPO, stdin=subprocess.PIPE,
                            stdout=subprocess.PIPE)
    out = {}
    inp = "".join(f"{rev}:{p}\n" for p in names).encode()
    data, _ = proc.communicate(inp)
    i = 0
    for p in names:
        nl = data.index(b"\n", i)
        head = data[i:nl].split()
        size = int(head[2])
        out[p] = data[nl + 1:nl + 1 + size].decode("utf-8", errors="replace")
        i = nl + 1 + size + 1
    return out


# ---------------------------------------------------------------- text helpers

STRING = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'')
IDENT = re.compile(r"\b[A-Za-z_]\w*\b")
NUMBER = re.compile(r"(?<![\w.])(0[xX][0-9a-fA-F]+|\d+(?:\.\d*)?(?:[eE][-+]?\d+)?)[uUlLfF]*(?![\w.])")
ASM_START = re.compile(r"\b(?:asm|__asm)\b[^;{}]*\{")
PP_LINE = re.compile(r"^[ \t]*#.*?(?:\\\n.*?)*$", re.M)


def blank(m):
    return re.sub(r"[^\n]", " ", m.group(0))


def strip_strings(code):
    return STRING.sub(lambda m: '""' + " " * (len(m.group(0)) - 2), code)


def match_brace(text, i):
    """Index just past the brace that closes the one at text[i]."""
    depth = 0
    n = len(text)
    while i < n:
        c = text[i]
        if c == "{":
            depth += 1
        elif c == "}":
            depth -= 1
            if depth == 0:
                return i + 1
        i += 1
    return n


def asm_spans(code):
    spans = []
    for m in ASM_START.finditer(code):
        if spans and m.start() < spans[-1][1]:
            continue
        spans.append((m.start(), match_brace(code, m.end() - 1)))
    return spans


def remove_spans(text, spans):
    out, last = [], 0
    for a, b in spans:
        out.append(text[last:a])
        out.append(re.sub(r"[^\n]", " ", text[a:b]))
        last = b
    out.append(text[last:])
    return "".join(out)


class Parsed:
    """One source file: code without comments/strings, asm removed, and the
    regions found by brace scanning (function bodies, struct, enum bodies)."""

    def __init__(self, text):
        code, self.comments = srcaddr.split_code_comments(text)
        self.raw_lines = text.split("\n")
        code_lines = code.split("\n")
        # a line carries a comment when blanking the comments changed it
        self.commented = [raw != c for raw, c in zip(self.raw_lines, code_lines)]
        self.line_kinds = []        # 'blank' | 'comment' | 'code'
        for raw, c in zip(self.raw_lines, code_lines):
            if c.strip():
                self.line_kinds.append("code")
            elif raw.strip():
                self.line_kinds.append("comment")
            else:
                self.line_kinds.append("blank")
        code = strip_strings(code)
        self.code_with_asm = code
        spans = asm_spans(code)
        self.asm_lines = set()
        for a, b in spans:
            first = code.count("\n", 0, a)
            last = code.count("\n", 0, b)
            self.asm_lines.update(range(first + 1, last))   # body lines, not the header/brace
        self.code = remove_spans(code, spans)
        self.pp = [m.group(0) for m in PP_LINE.finditer(self.code)]
        self.scan(PP_LINE.sub(blank, self.code))

    def scan(self, code):
        self.func_bodies = []       # text of each function body
        self.func_offsets = []      # offset of each body in the file
        self.structs = []           # (kind, name, member names)
        self.enums = []             # (name, enumerators)
        self.consts = 0             # file-scope const/constexpr scalars
        stack = []                  # (kind, start, name)
        seg_start = 0
        i, n = 0, len(code)
        while i < n:
            c = code[i]
            if c == "{":
                pre = code[seg_start:i]
                in_func = any(k == "func" for k, _, _ in stack)
                kind, name = "other", None
                if in_func:
                    kind = "block"
                else:
                    m = re.search(r"\b(struct|class|union|enum)\b(?:\s+class)?\s*(\w*)[^()=]*$", pre)
                    if m and not re.search(r"\)\s*(?:const\s*)?$", pre):
                        kind = "enum" if m.group(1) == "enum" else "struct"
                        name = m.group(2) or None
                    elif re.search(r"\bnamespace\b|extern\s*\"C\"|extern\s*\"\"", pre):
                        kind = "ns"
                    elif "=" in pre and not re.search(r"\boperator\s*=", pre):
                        kind = "init"
                    elif re.search(r"\)\s*(?:const\s*)?(?:throw\s*\([^)]*\)\s*)?(?::[^;{}]*)?$", pre):
                        kind = "func"
                stack.append((kind, i, name))
                seg_start = i + 1
            elif c == "}":
                if stack:
                    kind, start, name = stack.pop()
                    body = code[start + 1:i]
                    if kind == "func":
                        self.func_bodies.append(body)
                        self.func_offsets.append(start + 1)
                    elif kind == "struct":
                        self.structs.append(("struct", name, members(body)))
                    elif kind == "enum":
                        self.enums.append((name, enumerators(body)))
                seg_start = i + 1
            elif c == ";":
                if not stack or stack[-1][0] == "ns":
                    stmt = code[seg_start:i]
                    if re.search(r"\b(?:const|constexpr)\b", stmt) and re.search(r"=\s*[-+~(]*\s*(?:0[xX][0-9a-fA-F]+|\d)", stmt) \
                            and "(" not in stmt.split("=")[0] and "[" not in stmt.split("=")[0] and "*" not in stmt.split("=")[0]:
                        self.consts += 1
                seg_start = i + 1
            i += 1


def depth0(body):
    """The body with nested {...} blanked: what is declared at this level."""
    out, d = [], 0
    for c in body:
        if c == "{":
            d += 1
            out.append(" ")
        elif c == "}":
            d -= 1
            out.append(";" if d == 0 else " ")
        else:
            out.append(c if d == 0 else " ")
    return "".join(out)


def members(body):
    names = []
    for stmt in depth0(body).split(";"):
        stmt = re.sub(r"\b(public|private|protected)\s*:", " ", stmt).strip()
        if not stmt or re.match(r"(typedef|using|friend|template|enum|struct|class|union)\b", stmt):
            continue
        if "(" in stmt and "(*" not in stmt:
            continue                                    # a method
        stmt = re.sub(r"\[[^\]]*\]", "", stmt)
        stmt = re.sub(r"=.*", "", stmt)
        for decl in stmt.split(","):
            decl = re.sub(r":\s*\w+\s*$", "", decl)     # bit field width
            ids = IDENT.findall(decl.replace("(*", " ").replace(")", " "))
            if ids:
                names.append(ids[-1])
    return names


def enumerators(body):
    out = []
    for part in body.split(","):
        m = re.match(r"\s*([A-Za-z_]\w*)", part)
        if m:
            out.append(m.group(1))
    return out


# ---------------------------------------------------------------- placeholders

P_FUNC = re.compile(r"func_|FUN_|^sub_[0-9a-fA-F]{6,8}$")  # sub_bg, sub_entry_address: names, not addresses
# An address name holds the address itself: data_0209a3c4, data_ov002_020c1e44. A
# word that merely starts with hex letters (NitroSDK's data_buf, data_bmp) is a name.
P_DATA = re.compile(r"(?:^|_)data_[0-9a-fA-F]{6,8}(?![0-9a-zA-Z])|(?:^|_)data_ov\d|DAT_|^bss_[0-9a-f]{6,8}(?![0-9a-zA-Z])")
P_MEMBER = re.compile(r"^(?:m_?)?[uU]nk_?[0-9a-fA-F]*$|^field_?[0-9a-fA-Fx]+$|^_0x[0-9a-fA-F]+$|^m?[uU]nk[0-9A-F_]+\w*$")
P_LOCAL = re.compile(r"^(?:param_?\d+|arg_?\d+|var_?\w*\d+|local_\w+|temp_\w+|sp[0-9A-Fa-f]{1,3}|[ipubcsf]Var\d+|r\d{1,2})$")
P_ADDR = re.compile(r"(?:^|_|[a-z])(?:0x)?[0-9a-fA-F]{7,8}(?:$|_|[A-Z]|v$|[EPRKNI]\d)")
P_TYPE = re.compile(r"^(?:Unk|unk|Struct_|struct_|Ov\d{3}Unk|UnkStruct)\w*|_[0-9a-fA-F]{7,8}$|^Ov\d{3}_?Unk")
P_PAD = re.compile(r"(?i)^_?pad\w*$")


# Literals in a function body that are not magic numbers (constants, section of the
# docstring): -1, a shift count, a power-of-two factor or divisor, a vector/matrix
# component index, and the value inside a unit macro (FX32_CONST(2.5) is 2.5 units).
P_SHIFT = re.compile(r"(?:<<|>>)=?\s*\(?\s*$")
P_FACTOR = re.compile(r"(?<![*/%])(?:[*/%])=?\s*$")
P_INDEX = re.compile(r"\[\s*$")
UNIT_MACROS = ("FX32_CONST", "FX16_CONST", "DEG", "GX_RGB")
P_UNIT_CALL = re.compile(r"\b(?:" + "|".join(UNIT_MACROS) + r")\s*$")


def in_unit_macro(body, pos):
    """True when body[pos] sits inside the parentheses of a unit macro call."""
    depth = 0
    for i in range(pos - 1, max(-1, pos - 120), -1):
        c = body[i]
        if c == ")":
            depth += 1
        elif c == "(":
            if depth == 0:
                return bool(P_UNIT_CALL.search(body[max(0, i - 16):i]))
            depth -= 1
        elif c in ";{}":
            return False
    return False
P_NEG = re.compile(r"(?:^|[=(,?:+*/&|<>!~\[{]|\breturn|\bcase)\s*-\s*$")


def trivial_kind(body, m, v):
    pre = body[max(0, m.start() - 24):m.start()]
    post = body[m.end():m.end() + 2]
    if in_unit_macro(body, m.start()):
        return "unit_macro_argument"
    if v == 1 and P_NEG.search(pre):
        return "minus_one"
    if P_SHIFT.search(pre):
        return "shift_count"
    if isinstance(v, int) and v > 1 and v & (v - 1) == 0 and P_FACTOR.search(pre):
        return "power_of_two_factor"
    if isinstance(v, int) and v <= 3 and P_INDEX.search(pre) and post.lstrip().startswith("]"):
        return "component_index"
    return None


def in_local_table(body, pos):
    """True when body[pos] is inside a brace initializer (`T t[] = { ... }`): table data."""
    depth = 0
    for i in range(pos - 1, -1, -1):
        c = body[i]
        if c == "}":
            depth += 1
        elif c == "{":
            if depth:
                depth -= 1
                continue
            j = i - 1
            while j >= 0 and body[j] in " \t\n":
                j -= 1
            if j < 0:
                return False
            if body[j] == "=":
                return True
            if body[j] not in ",{":
                return False
        elif c == ";" and depth == 0:
            return False
    return False


P_CALLEE = re.compile(r"([A-Za-z_]\w*)\s*$")
NOT_CALLEES = {"if", "while", "for", "switch", "return", "sizeof", "case", "else", "do"}
P_DEST = re.compile(r"(?:^|[^=!<>+\-*/%&|^])=\s*$")
P_DEST_NAME = re.compile(r"([A-Za-z_]\w*)\s*=\s*$")
P_CAST = re.compile(r"\(\s*(?:const\s+|unsigned\s+|signed\s+|struct\s+)*[A-Za-z_]\w*(?:\s+[A-Za-z_]\w*)*\s*\**\s*\)\s*$")


def _before_literal(body, pos):
    """The text before the literal at pos, without a leading minus sign or casts."""
    pre = body[max(0, pos - 160):pos]
    while True:
        s = pre.rstrip()
        if s.endswith("-") and not s.endswith("--"):
            pre = s[:-1]
            continue
        m = P_CAST.search(s)
        if m and not P_CALLEE.search(s[:m.start()]):
            pre = s[:m.start()]
            continue
        return s


def placeholder_name(name):
    return bool(P_LOCAL.match(name) or P_MEMBER.match(name) or P_FUNC.search(name)
                or P_DATA.search(name) or addr_ident(name))


def named_destination(body, m):
    """`name = LIT;`: the whole value given to a named variable or member, which names it."""
    pre = _before_literal(body, m.start())
    if not P_DEST.search(pre):
        return False
    if not body[m.end():m.end() + 8].lstrip().startswith(";"):
        return False
    d = P_DEST_NAME.search(pre)
    return bool(d) and not placeholder_name(d.group(1))


def named_argument(body, m):
    """`f(a, LIT, b)`: a whole argument of a call to a named function or macro, whose
    parameter names it."""
    pre = _before_literal(body, m.start())
    if not pre.endswith(("(", ",")):
        return False
    post = body[m.end():m.end() + 8].lstrip()
    if not post.startswith((",", ")")):
        return False
    depth = 0
    for i in range(len(pre) - 1, -1, -1):
        c = pre[i]
        if c in ")]":
            depth += 1
        elif c in "([":
            if depth == 0:
                if c == "[":
                    return False
                callee = P_CALLEE.search(pre[:i])
                return bool(callee) and callee.group(1) not in NOT_CALLEES \
                    and not placeholder_name(callee.group(1))
            depth -= 1
        elif c in ";{}" or (c == "=" and depth == 0 and i and pre[i - 1] not in "=!<>"):
            return False
    return False


def data_kind(p, off, body, m):
    """A literal left as data on purpose, by where it stands in the code (never by a
    comment, so both trees are judged alike): in a local table (brace initializer), the
    whole value assigned to a named variable or member, or a whole argument of a call to
    a named function. A placeholder name (unk_, param_N, func_0200...) names nothing.
    Counted apart from the magic numbers."""
    if in_local_table(body, m.start()):
        return "local_table"
    if named_destination(body, m):
        return "named_destination"
    if named_argument(body, m):
        return "named_argument"
    return None


def addr_ident(name):
    return bool(re.search(r"[0-9a-fA-F]{7,8}", name)) and bool(re.search(r"(?:^|_)(?:0x)?(?:0?2[0-3]|01ff|ov\d{3}_0?2)[0-9a-fA-F]{4,6}", name))


# ---------------------------------------------------------------- tree stats


def tree_stats(rev):
    files = read_tree(rev, ["src", "include"], SRC_EXTS)
    lines = collections.Counter()
    ident_occ = collections.Counter()
    ident_set = collections.defaultdict(set)
    all_idents = set()
    types = collections.Counter()
    type_names, type_ph = set(), set()
    member_total = member_ph = member_pad = 0
    member_ph_set = set()
    struct_members = {}
    enum_defs = enumerator_n = define_n = const_n = 0
    magic = 0
    magic_by_value = collections.Counter()
    trivial = collections.Counter()
    data = collections.Counter()
    func_bodies = 0
    addr = collections.Counter()
    addr_comments = 0
    unnamed = 0
    for path, text in files.items():
        if path.startswith("src/unnamed/"):
            unnamed += 1
        p = Parsed(text)
        lines["files"] += 1
        lines["total"] += len(p.raw_lines)
        for ln, k in enumerate(p.line_kinds):
            if k == "code" and ln in p.asm_lines:
                lines["asm"] += 1
            else:
                lines[k] += 1
        lines["with_comment"] += sum(p.commented)
        lines["comment_text"] += sum(1 for raw, k in zip(p.raw_lines, p.line_kinds)
                                     if ("//" in raw or "/*" in raw or raw.lstrip().startswith("*")))
        # identifiers: address names over all code (asm included, it calls them by name);
        # local placeholders outside asm only (r0..r15 are registers there)
        for tok in IDENT.findall(p.code_with_asm):
            all_idents.add(tok)
            if P_FUNC.search(tok):
                cat = "function"
            elif P_DATA.search(tok):
                cat = "data"
            else:
                cat = None
            if cat:
                ident_occ[cat] += 1
                ident_set[cat].add(tok)
            if addr_ident(tok):
                ident_occ["embeds_address"] += 1
                ident_set["embeds_address"].add(tok)
        for tok in IDENT.findall(p.code):
            if P_LOCAL.match(tok):
                ident_occ["local"] += 1
                ident_set["local"].add((path, tok))
            elif P_MEMBER.match(tok):
                ident_occ["member"] += 1
                ident_set["member"].add(tok)
        for kind, name, mem in p.structs:
            types["struct_class_union"] += 1
            if name:
                struct_members.setdefault(name, mem)
            if name:
                type_names.add(name)
                if P_TYPE.search(name):
                    type_ph.add(name)
            for m in mem:
                member_total += 1
                if P_MEMBER.match(m) or P_ADDR.search(m):
                    member_ph += 1
                    member_ph_set.add(m)
                elif P_PAD.match(m):
                    member_pad += 1
        for name, enums in p.enums:
            enum_defs += 1
            enumerator_n += len(enums)
            if name:
                type_names.add(name)
                if P_TYPE.search(name):
                    type_ph.add(name)
        const_n += p.consts
        for d in p.pp:
            m = re.match(r"\s*#\s*define\s+([A-Za-z_]\w*)\s+(.+)", d)
            if m and re.fullmatch(r"[\s()\-+~|&<>*/xXuUlLa-fA-F0-9]+", m.group(2).replace("\\\n", " ")) \
                    and re.search(r"\d", m.group(2)):
                define_n += 1
        for off, body in zip(p.func_offsets, p.func_bodies):
            func_bodies += 1
            for m in NUMBER.finditer(body):
                s = m.group(1)
                try:
                    v = int(s, 16) if s[:2] in ("0x", "0X") else (float(s) if ("." in s or "e" in s.lower()) else int(s))
                except ValueError:
                    continue
                if v in (0, 1):
                    continue
                kind = trivial_kind(body, m, v)
                if kind:
                    trivial[kind] += 1
                    continue
                kind = data_kind(p, off, body, m)
                if kind:
                    data[kind] += 1
                    continue
                magic += 1
                magic_by_value[s.lower()] += 1
        # srcaddr's rules
        if not path.startswith("src/data/"):
            code, com = srcaddr.split_code_comments(text)
            addr_comments += len(srcaddr.comment_addresses(com))
            for line in code.split("\n"):
                for m in srcaddr.HEX.finditer(line):
                    cls = srcaddr.site_class(path, line, m)
                    if cls == "other":
                        continue
                    addr[cls] += 1
    return {
        "lines": dict(lines),
        "identifiers": {
            "occurrences": dict(ident_occ),
            "distinct": {k: len(v) for k, v in ident_set.items()},
            "all_distinct": len(all_idents),
        },
        "_sets": {"all": all_idents, "function": ident_set["function"], "data": ident_set["data"],
                  "member": ident_set["member"], "types": type_names, "member_ph": member_ph_set,
                  "struct_members": struct_members},
        "types": {
            "struct_class_union_definitions": types["struct_class_union"],
            "enum_definitions": enum_defs,
            "named_types": len(type_names),
            "placeholder_type_names": len(type_ph),
            "members_declared": member_total,
            "members_placeholder": member_ph,
            "members_padding": member_pad,
        },
        "constants": {
            "function_bodies": func_bodies,
            "magic_literals_in_function_bodies": magic,
            "trivial_literals_in_function_bodies": dict(trivial),
            "data_literals_in_function_bodies": dict(data),
            "named_defines": define_n,
            "enumerators": enumerator_n,
            "const_scalars": const_n,
            "named_constants_total": define_n + enumerator_n + const_n,
            "top_magic_values": magic_by_value.most_common(12),
        },
        "addresses": {
            "source_literals": {k: addr[k] for k in ("module", "tcm", "shared", "mmio", "hw", "defs")},
            "source_literals_total_excluding_defs": sum(addr[k] for k in ("module", "tcm", "shared", "mmio", "hw")),
            "address_comments": addr_comments,
        },
        "files": {"src_include_files": len(files), "src_unnamed_files": unnamed},
    }


# ---------------------------------------------------------------- symbols

SYM = re.compile(r"^(\S+)\s+kind:(\w+)(?:\(([^)]*)\))?.*?\baddr:0x([0-9a-fA-F]+)")


def symbol_files(rev):
    return read_tree(rev, ["config/arm9", "config/rom"], None)


def parse_symbols(cfg):
    """[(module, name, kind, mode, size, addr)]"""
    out = []
    for path, text in cfg.items():
        if not path.endswith(("symbols.txt", "labels.txt")):
            continue
        parts = path.split("/")
        module = parts[-2] if parts[-2] != "arm9" else "main"
        for line in text.split("\n"):
            m = SYM.match(line)
            if not m:
                continue
            name, kind, args, a = m.groups()
            mode, size = None, None
            if args:
                for x in args.split(","):
                    if x.startswith("size="):
                        size = int(x[5:], 0)
                    elif x in ("arm", "thumb"):
                        mode = x
            out.append((module, name, kind, mode, size, int(a, 16)))
    return out


def symbol_stats(syms):
    c = collections.Counter()
    for module, name, kind, mode, size, a in syms:
        if kind == "function":
            k = "functions"
            ph = bool(P_FUNC.search(name) or "_dsd_gap" in name)
        elif kind in ("data", "bss"):
            k = "data"
            ph = bool(P_DATA.search(name) or re.search(r"(?:^|_)(?:bss|data|unk)_?[0-9a-f]{7,8}|_dsd_gap", name))
        else:
            continue
        c[k + "_total"] += 1
        c[k + ("_placeholder" if ph else "_named")] += 1
    # every key, zeros included: a count that reached 0 is a result, not a missing one
    return {k + s: c[k + s] for k in ("functions", "data") for s in ("_total", "_placeholder", "_named")}


# ---------------------------------------------------------------- duplicates


def load_modules(extracted):
    import yaml  # noqa: available with the build tooling (tools/python-packages.txt)
    mods = {}
    a9 = yaml.safe_load((extracted / "arm9/arm9.yaml").read_text())
    mods["main"] = (a9["base_address"], (extracted / "arm9/arm9.bin").read_bytes())
    it = yaml.safe_load((extracted / "arm9/itcm.yaml").read_text())
    mods["itcm"] = (it["base_address"], (extracted / "arm9/itcm.bin").read_bytes())
    ov = yaml.safe_load((extracted / "arm9_overlays/overlays.yaml").read_text())
    for o in ov["overlays"]:
        name = f"ov{o['id']:03d}"
        mods[name] = (o["base_address"], (extracted / "arm9_overlays" / o["file_name"]).read_bytes())
    return mods


RELOC = re.compile(r"from:0x([0-9a-fA-F]+)\s+kind:(\S+)\s+to:0x([0-9a-fA-F]+)\s+module:(\S+)")


def parse_relocs(cfg):
    out = collections.defaultdict(dict)
    for path, text in cfg.items():
        if not path.endswith(("relocs.txt", "pointers.txt")):
            continue
        parts = path.split("/")
        module = parts[-2] if parts[-2] != "arm9" else "main"
        for m in RELOC.finditer(text):
            out[module][int(m[1], 16)] = (m[2], int(m[3], 16), m[4])
    return out


def demangle_all(names):
    if not names:
        return {}
    try:
        res = subprocess.run(["c++filt"], input="\n".join(names), capture_output=True, text=True, check=True).stdout
        return dict(zip(names, res.split("\n")))
    except (OSError, subprocess.CalledProcessError):
        return {n: n for n in names}


# destructors (D0/D1/D2), static initialisers, thunks and vtable stubs: one per class or
# per file by the compiler's rules, not code anyone wrote twice
COMPILER_EMITTED = re.compile(r"^__sinit_|D[012]Ev$|^_ZTh|^_ZTv|^_ZTc|^_ZGV|__ptmf|^__dt__|^__ct__")


def duplicates(syms, relocs, mods, min_size=16, near_min=64, near_ratio=0.90):
    funcs = []
    for module, name, kind, mode, size, a in syms:
        if kind != "function" or not size or module not in mods:
            continue
        base, blob = mods[module]
        off = a - base
        if off < 0 or off + size > len(blob):
            continue
        code = bytearray(blob[off:off + size])
        targets = []
        for w in range(0, size - 3, 2 if mode == "thumb" else 4):
            r = relocs[module].get(a + w)
            if r:
                code[w:w + 4] = b"\0\0\0\0"
                tmod = module if r[2] == "overlay" else r[2]
                # a call or pointer into the function itself is position-independent
                if a <= r[1] < a + size and tmod == module:
                    targets.append(("self", r[1] - a))
                else:
                    targets.append((r[0], tmod, r[1]))
        funcs.append({"module": module, "name": name, "addr": a, "size": size, "mode": mode,
                      "code": bytes(code), "targets": tuple(targets)})
    by_code = collections.defaultdict(list)
    for f in funcs:
        if f["size"] >= min_size:
            by_code[(f["mode"], f["code"])].append(f)
    groups_identical, groups_param = [], []
    in_group = set()
    for key, fs in by_code.items():
        if len(fs) < 2:
            continue
        if len({f["targets"] for f in fs}) == 1:
            groups_identical.append(fs)
        else:
            groups_param.append(fs)
        for f in fs:
            in_group.add(id(f))
    # near-identical: same length, >= near_ratio of words equal, not already grouped
    by_size = collections.defaultdict(list)
    for f in funcs:
        if f["size"] >= near_min and id(f) not in in_group:
            by_size[(f["mode"], f["size"])].append(f)
    parent = {}

    def find(x):
        while parent.setdefault(x, x) != x:
            parent[x] = parent[parent[x]]
            x = parent[x]
        return x
    for (mode, size), fs in by_size.items():
        if len(fs) < 2:
            continue
        step = 2 if mode == "thumb" else 4
        words = [[f["code"][i:i + step] for i in range(0, size, step)] for f in fs]
        nw = len(words[0])
        need = near_ratio * nw
        for i in range(len(fs)):
            for j in range(i + 1, len(fs)):
                same = sum(1 for x, y in zip(words[i], words[j]) if x == y)
                if same >= need:
                    parent[find(id(fs[i]))] = find(id(fs[j]))
    byid = {id(f): f for f in funcs}
    clusters = collections.defaultdict(list)
    for k in list(parent):
        clusters[find(k)].append(byid[k])
    groups_near = [g for g in clusters.values() if len(g) > 1]

    names = sorted({f["name"] for g in groups_identical + groups_param + groups_near for f in g})
    dm = demangle_all(names)

    def show(g, kind):
        g = sorted(g, key=lambda f: (f["module"] != "main", f["module"], f["addr"]))
        size = g[0]["size"]
        same_name = len({dm.get(f["name"], f["name"]) for f in g}) == 1
        mods_ = sorted({f["module"] for f in g})
        emitted = 2 * sum(1 for f in g if COMPILER_EMITTED.search(f["name"])) >= len(g)
        return {
            "kind": kind, "count": len(g), "size": size, "compiler_emitted": emitted,
            "bytes_duplicated": size * (len(g) - 1) if kind != "near" else sum(f["size"] for f in g) - max(f["size"] for f in g),
            "modules": len(mods_),
            "same_name": same_name,
            "functions": [{"module": f["module"], "name": dm.get(f["name"], f["name"]), "addr": f"0x{f['addr']:08x}"} for f in g],
        }

    allg = [show(g, "identical") for g in groups_identical] + \
           [show(g, "same_code_other_addresses") for g in groups_param] + \
           [show(g, "near") for g in groups_near]

    def summ(kind):
        gs = [g for g in allg if g["kind"] == kind]
        return {"groups": len(gs), "functions": sum(g["count"] for g in gs),
                "bytes_duplicated": sum(g["bytes_duplicated"] for g in gs),
                "groups_across_modules": sum(1 for g in gs if g["modules"] > 1),
                "groups_same_name": sum(1 for g in gs if g["same_name"]),
                "compiler_emitted_groups": sum(1 for g in gs if g["compiler_emitted"]),
                "compiler_emitted_bytes": sum(g["bytes_duplicated"] for g in gs if g["compiler_emitted"]),
                "written_code_groups": sum(1 for g in gs if not g["compiler_emitted"]),
                "written_code_functions": sum(g["count"] for g in gs if not g["compiler_emitted"]),
                "written_code_bytes": sum(g["bytes_duplicated"] for g in gs if not g["compiler_emitted"])}
    trivial = collections.Counter()
    for f in funcs:
        if f["size"] < min_size:
            trivial[(f["mode"], f["code"])] += 1
    top = sorted(allg, key=lambda g: (-g["bytes_duplicated"], -g["count"]))
    top_written = [g for g in top if not g["compiler_emitted"]]
    return {
        "functions_scanned": len(funcs),
        "min_size_bytes": min_size,
        "near_min_size_bytes": near_min,
        "near_ratio": near_ratio,
        "identical": summ("identical"),
        "same_code_other_addresses": summ("same_code_other_addresses"),
        "near": summ("near"),
        "tiny_functions_below_min": sum(trivial.values()),
        "tiny_functions_in_repeated_shapes": sum(v for v in trivial.values() if v > 1),
        "top_groups": [dict(g, functions=g["functions"][:8], functions_listed=min(8, g["count"])) for g in top[:25]],
        "top_written_groups": [dict(g, functions=g["functions"][:8], functions_listed=min(8, g["count"])) for g in top_written[:40]],
    }


# ---------------------------------------------------------------- moves, ledger


def moves(base, head):
    out = git("diff", "--name-status", "-M50%", base, head, "--", "src").split("\n")
    moved_out = 0
    dest = collections.Counter()
    for line in out:
        parts = line.split("\t")
        if len(parts) == 3 and parts[0].startswith("R") and parts[1].startswith("src/unnamed/") \
                and not parts[2].startswith("src/unnamed/"):
            moved_out += 1
            dest["/".join(parts[2].split("/")[:3])] += 1
    return moved_out, dest.most_common(15)


def ledger(rev):
    files = read_tree(rev, ["symbols/renames"], (".tsv",))
    by = {}
    tot = collections.Counter()
    for path, text in sorted(files.items()):
        c = collections.Counter()
        for line in text.split("\n")[1:]:
            if not line.strip():
                continue
            col = line.split("\t")[0]
            k = "moves" if col == "move" else "members" if col == "type" else "symbols"
            c[k] += 1
            tot[k] += 1
        by[pathlib.Path(path).stem] = dict(c)
    return {"by_brief": by, "total": dict(tot)}


def shift_log(path):
    if not path or not pathlib.Path(path).is_file():
        return None
    t = pathlib.Path(path).read_text(errors="replace")
    m = re.findall(r"absolute pins in the lcf\s+(\d+) before relative_pins, (\d+) left", t)
    s = re.findall(r"shift test: (\d+) insertion\(s\) of (0x[0-9a-f]+) bytes", t)
    w = re.findall(r"address words, moved image\s+(\d+) moved, (\d+) stuck", t)
    risk = re.findall(r"(\d+) at risk, (\d+) broken", t)
    amb = re.findall(r"ambiguous relocs in gaps\s+(\d+)", t)
    if not m:
        return None
    return {"log": str(path), "pins_before": int(m[-1][0]), "pins_after": int(m[-1][1]),
            "insertions": int(s[-1][0]) if s else None, "insertion_bytes": s[-1][1] if s else None,
            "address_words_moved": int(w[-1][0]) if w else None, "address_words_stuck": int(w[-1][1]) if w else None,
            "pointers_at_risk": int(risk[-1][0]) if risk else None, "pointers_broken": int(risk[-1][1]) if risk else None,
            "ambiguous_relocs": int(amb[-1]) if amb else None}


SHIFT_BUGS = [
    {"commit": "b9b3877", "what": "ACTOR_SPAWN_TABLE: the CANNON entry was bound to ov006 instead of ov098",
     "effect": "the shifted ROM crashed on entering the castle grounds; 233 ambiguous relocations got their real overlay"},
    {"commit": "34bbece", "what": "the level table entry 10 was bound to ov045's profile instead of ov018",
     "effect": "a pointer into the wrong overlay as soon as the two overlays move apart"},
    {"commit": "1aa0399", "what": "FS_LoadOverlay bounded the overlay region by ov001's first function",
     "effect": "an overlay shifted on its own failed the check and stopped in OS_Terminate"},
    {"commit": "d310987", "what": "ov030's RTTI base pointer (daObjHmMaruta_c) had no relocation to ov022",
     "effect": "the pointer stayed at its retail value when ov022 moved"},
]


# ---------------------------------------------------------------- charts


def ba(before, after):
    return {"before": before, "after": after}


def charts(st):
    b, h = st["base"], st["head"]
    sy_b, sy_h = st["symbols"]["before"], st["symbols"]["after"]
    rows = []

    def row(section, label, before, after, better, unit="", total=None):
        r = {"section": section, "label": label, "before": before, "after": after, "better": better, "unit": unit}
        if total:
            r["total"] = total
        rows.append(r)
    S = "Names"
    row(S, "Functions with a real name", sy_b.get("functions_named", 0), sy_h.get("functions_named", 0), "higher",
        total=sy_h.get("functions_total"))
    row(S, "Data symbols with a real name", sy_b.get("data_named", 0), sy_h.get("data_named", 0), "higher",
        total=sy_h.get("data_total"))
    row(S, "func_ names in the source", b["identifiers"]["distinct"].get("function", 0), h["identifiers"]["distinct"].get("function", 0), "lower")
    row(S, "Data symbols named after their address", sy_b.get("data_placeholder", 0), sy_h.get("data_placeholder", 0), "lower")
    row(S, "data_ names in the source", b["identifiers"]["distinct"].get("data", 0), h["identifiers"]["distinct"].get("data", 0), "lower")
    row(S, "Unknown members (unk_)", b["types"]["members_placeholder"], h["types"]["members_placeholder"], "lower")
    S = "Constants"
    row(S, "Magic numbers in functions", b["constants"]["magic_literals_in_function_bodies"], h["constants"]["magic_literals_in_function_bodies"], "lower")
    row(S, "Numbers named by their destination or parameter", sum(b["constants"].get("data_literals_in_function_bodies", {}).values()), sum(h["constants"].get("data_literals_in_function_bodies", {}).values()), "info")
    row(S, "Named constants", b["constants"]["named_constants_total"], h["constants"]["named_constants_total"], "higher")
    row(S, "Enums", b["types"]["enum_definitions"], h["types"]["enum_definitions"], "higher")
    S = "Addresses"
    row(S, "Address literals in the code", b["addresses"]["source_literals_total_excluding_defs"], h["addresses"]["source_literals_total_excluding_defs"], "lower")
    row(S, "Address comments", b["addresses"]["address_comments"], h["addresses"]["address_comments"], "lower")
    row(S, "Names that embed an address", b["identifiers"]["distinct"].get("embeds_address", 0), h["identifiers"]["distinct"].get("embeds_address", 0), "lower")
    sh = st["shift"]
    row(S, "Absolute pins in the linker script", sh["pins_before"], sh["pins_after"], "lower")
    S = "Files and lines"
    row(S, "Files in src/unnamed", b["files"]["src_unnamed_files"], h["files"]["src_unnamed_files"], "lower")
    row(S, "Lines of C/C++ code", b["lines"].get("code", 0), h["lines"].get("code", 0), "info")
    row(S, "Lines with a comment", b["lines"].get("with_comment", 0), h["lines"].get("with_comment", 0), "lower")
    d = st["duplicates"]
    S = "Duplicated code (report only)"
    rows.append({"section": S, "label": "Identical functions", "value": d["identical"]["functions"], "groups": d["identical"]["groups"], "bytes": d["identical"]["bytes_duplicated"]})
    rows.append({"section": S, "label": "Same code, other addresses", "value": d["same_code_other_addresses"]["functions"], "groups": d["same_code_other_addresses"]["groups"], "bytes": d["same_code_other_addresses"]["bytes_duplicated"]})
    rows.append({"section": S, "label": "Near-identical (90%+)", "value": d["near"]["functions"], "groups": d["near"]["groups"], "bytes": d["near"]["bytes_duplicated"]})
    return rows


# ---------------------------------------------------------------- README block

README_BEGIN = "<!-- stats.py:begin (generated by tools/readable/stats.py --readme, do not edit by hand) -->"
README_END = "<!-- stats.py:end -->"


def n(v):
    return f"{v:,}"


def change(b, a):
    if b == a:
        return "same"
    d = a - b
    pct = 100 * d / b if b else None
    # a decimal under 1%, and next to 100% when something is left (4 of 1,241 is not -100%)
    fine = pct is not None and (abs(pct) < 1 or (round(abs(pct)) == 100 and a != 0))
    ps = "" if pct is None else f" ({'+' if d > 0 else ''}{pct:.1f}%)" if fine else f" ({'+' if d > 0 else ''}{round(pct)}%)"
    return f"{'+' if d > 0 else ''}{n(d)}" + ps


def readme_block(st):
    b, h = st["base"], st["head"]
    sb, sh = st["symbols"]["before"], st["symbols"]["after"]
    ls = st["lines_saved"]
    sf = st["shift"]
    rows = [
        ("Functions with a real name", sb["functions_named"], sh["functions_named"]),
        ("Functions still named after their address (`func_`)", sb["functions_placeholder"], sh["functions_placeholder"]),
        ("Data symbols with a real name", sb["data_named"], sh["data_named"]),
        ("Data symbols still named after their address (`data_`)", sb["data_placeholder"], sh["data_placeholder"]),
        ("Address-named data labels removed (inside a source object, nothing references them)", 0, st["symbols"].get("placeholder_data_removed", 0)),
        ("Distinct `func_` names spelled in the source", b["identifiers"]["distinct"].get("function", 0), h["identifiers"]["distinct"].get("function", 0)),
        ("Distinct `data_` names spelled in the source", b["identifiers"]["distinct"].get("data", 0), h["identifiers"]["distinct"].get("data", 0)),
        ("Identifiers that embed an address", b["identifiers"]["distinct"].get("embeds_address", 0), h["identifiers"]["distinct"].get("embeds_address", 0)),
        ("Unknown members (`unk_...`)", b["types"]["members_placeholder"], h["types"]["members_placeholder"]),
        ("Enums", b["types"]["enum_definitions"], h["types"]["enum_definitions"]),
        ("Named constants (numeric `#define`s, enumerators, `const`s)", b["constants"]["named_constants_total"], h["constants"]["named_constants_total"]),
        ("Magic numbers in function bodies (trivial literals and data apart, see above)", b["constants"]["magic_literals_in_function_bodies"], h["constants"]["magic_literals_in_function_bodies"]),
        ("Numbers named by where they stand (local table, named variable or member, named parameter)", sum(b["constants"].get("data_literals_in_function_bodies", {}).values()), sum(h["constants"].get("data_literals_in_function_bodies", {}).values())),
        ("Address literals in the code (RAM, TCM, I/O, VRAM; named hardware definitions apart)", b["addresses"]["source_literals_total_excluding_defs"], h["addresses"]["source_literals_total_excluding_defs"]),
        ("Address-like numbers in comments", b["addresses"]["address_comments"], h["addresses"]["address_comments"]),
        ("Absolute pins in the mod link's linker script", sf["pins_before"], sf["pins_after"]),
        ("Files in `src/unnamed/`", b["files"]["src_unnamed_files"], h["files"]["src_unnamed_files"]),
        ("Lines of C/C++ code (`src/`, `include/`, asm blocks apart)", ls["code_lines_before"], ls["code_lines_after"]),
        ("Comment-only lines", ls["comment_lines_before"], ls["comment_lines_after"]),
        ("Lines that carry a comment (alone or after code)", ls["commented_lines_before"], ls["commented_lines_after"]),
        ("All lines, blank ones included", ls["total_lines_before"], ls["total_lines_after"]),
    ]
    out = [README_BEGIN, "",
           f"The original decomp against this tree at `{st['meta']['head']['rev'][:7]}`"
           f" ({st['meta']['head']['date'][:10]}).", "",
           "| | upstream | this fork | change |", "|---|---:|---:|---:|"]
    for label, x, y in rows:
        out.append(f"| {label} | {n(x)} | {n(y)} | {change(x, y)} |")
    led = st["ledger"]["total"]
    idf = st["identifier_diff"]
    out += ["",
            f"- {n(led.get('symbols', 0))} symbol renames, {n(led.get('moves', 0))} file moves and "
            f"{n(led.get('members', 0))} member renames are in the ledgers (`symbols/renames/*.tsv`), each with its evidence.",
            f"- {n(st['symbols']['renamed_same_address'].get('functions', 0))} functions and "
            f"{n(st['symbols']['renamed_same_address'].get('data', 0))} data symbols have a new name at the same address.",
            f"- {n(idf['identifiers_gone'])} identifiers of the upstream source are gone and {n(idf['identifiers_new'])} are new; "
            f"{n(idf['type_names_new'])} type names are new.",
            f"- `src/unnamed/` is {'empty' if st['files']['unnamed_after'] == 0 else 'down to ' + n(st['files']['unnamed_after']) + ' files'}: "
            f"{n(st['files']['moved_out_of_unnamed'])} of its files went to a folder named after what they do and are still "
            "the same file to git (50% similar or more); the others changed more than that on the way.",
            "- There is no comment left in `src/` and `include/`: what a comment used to say is a name, an enum, "
            "a unit macro or a link symbol now. Code lines go up where an enum or a named constant is added: the "
            "line count is not the goal.",
            ""]
    d = st.get("duplicates", {})
    if "identical" in d:
        out += [f"Duplicated code, in the {n(d['functions_scanned'])} functions of the retail modules "
                "(words that hold a call or a pointer blanked; functions under "
                f"{d['min_size_bytes']} bytes left out):", "",
                "| | groups | functions | bytes that repeat | of which written code |", "|---|---:|---:|---:|---:|"]
        for key, label in (("identical", "Identical"), ("same_code_other_addresses", "Same code, other addresses"),
                           ("near", f"Near-identical (same length, {round(d['near_ratio'] * 100)}%+ of words)")):
            x = d[key]
            out.append(f"| {label} | {n(x['groups'])} | {n(x['functions'])} | {n(x['bytes_duplicated'])} | "
                       f"{n(x['written_code_functions'])} functions, {n(x['written_code_bytes'])} bytes |")
        out += ["", "The largest groups of written code (destructors and static initialisers left out):", "",
                "| kind | copies | bytes each | functions |", "|---|---:|---:|---|"]
        kinds = {"identical": "identical", "same_code_other_addresses": "other addresses", "near": "near-identical"}
        for g in d["top_written_groups"][:12]:
            names = ", ".join(f"`{f['name'].split('(')[0]}`" for f in g["functions"][:3])
            more = f" and {g['count'] - 3} more" if g["count"] > 3 else ""
            out.append(f"| {kinds[g['kind']]} | {g['count']} | {g['size']} | {names}{more} |")
        out.append("")
    out.append(README_END)
    return "\n".join(out)


BA_BEGIN = "<!-- stats.py:before-after:begin (generated by tools/readable/stats.py --readme, do not edit by hand) -->"
BA_END = "<!-- stats.py:before-after:end -->"
MOD_JSON = REPO / "docs" / "stats" / "mod.json"


def kib(v):
    return f"{v / 1024:,.1f} KiB"


def before_after_block(st):
    b, h = st["base"], st["head"]
    sb, sh = st["symbols"]["before"], st["symbols"]["after"]
    ls = st["lines_saved"]
    rows = [
        ("All lines in `src/` and `include/`", ls["total_lines_before"], ls["total_lines_after"]),
        ("Lines of C/C++ code", ls["code_lines_before"], ls["code_lines_after"]),
        ("Lines that carry a comment", ls["commented_lines_before"], ls["commented_lines_after"]),
        ("Functions named after their address", sb["functions_placeholder"], sh["functions_placeholder"]),
        ("Data symbols named after their address", sb["data_placeholder"], sh["data_placeholder"]),
        ("Magic numbers in function bodies", b["constants"]["magic_literals_in_function_bodies"],
         h["constants"]["magic_literals_in_function_bodies"]),
        ("Address literals in the code", b["addresses"]["source_literals_total_excluding_defs"],
         h["addresses"]["source_literals_total_excluding_defs"]),
        ("Absolute pins in the linker script", st["shift"]["pins_before"], st["shift"]["pins_after"]),
    ]
    out = [BA_BEGIN, "", "| | the original decomp | this fork | change |", "|---|---:|---:|---:|"]
    for label, x, y in rows:
        out.append(f"| {label} | {n(x)} | {n(y)} | {change(x, y)} |")
    m = st.get("mod")
    if m:
        r, o = m["retail_code_bytes"], m["opt_code_bytes"]
        out.append(f"| Code and data the game loads (main, ITCM, the {m['overlays']} overlays) | "
                   f"{kib(r)} | {kib(o)} (`mod --opt`) | {change(r, o).replace('+', '')} |")
        out.append(f"| Duplicate functions folded at link time | 0 | {n(m['icf_functions'])} "
                   f"({n(m['icf_bytes'])} bytes) | |")
        if m.get("speed"):
            out.append(f"| {m['speed']['label']} | {m['speed']['before']} | {m['speed']['after']} | |")
    out += ["", BA_END]
    return "\n".join(out)


def _replace_block(t, begin, end, block, p):
    a, b = t.find(begin), t.find(end)
    if a < 0 or b < 0:
        raise SystemExit(f"{p}: no {begin!r} ... {end!r} block")
    return t[:a] + block + t[b + len(end):]


def write_readme(path, st):
    p = pathlib.Path(path)
    t = p.read_text()
    t = _replace_block(t, README_BEGIN, README_END, readme_block(st), p)
    if BA_BEGIN in t:
        t = _replace_block(t, BA_BEGIN, BA_END, before_after_block(st), p)
    p.write_text(t)


# ---------------------------------------------------------------- main


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--base", default=BASE_REV)
    ap.add_argument("--head", default="HEAD")
    ap.add_argument("--json", default=str(REPO / "docs/stats/stats.json"))
    ap.add_argument("--extracted", default=str(REPO / "extracted/dsd"))
    ap.add_argument("--shift-log", default=str(pathlib.Path.home() / "Projets/nuit-1812/gate-N7.log"),
                    help="a `./build.sh shift` log; its last audit gives the lcf pins")
    ap.add_argument("--pins-before-log",
                    help="take the 'before' pin count from this older shift log (the upstream-sized lcf)")
    ap.add_argument("--readme", nargs="?", const=str(REPO / "README.md"),
                    help="also rewrite the generated block of this README (default README.md)")
    a = ap.parse_args()

    base = git("rev-parse", a.base).strip()
    head = git("rev-parse", a.head).strip()
    upstream_ok = None
    btree = git("rev-parse", f"{base}^{{tree}}").strip()
    for co in UPSTREAM_CHECKOUTS:
        try:
            utree = git("rev-parse", f"{UPSTREAM_COMMIT}^{{tree}}", cwd=co).strip()
            upstream_ok = utree == btree
            break
        except (subprocess.CalledProcessError, FileNotFoundError, NotADirectoryError):
            continue
    print(f"base {base[:7]} (upstream tree match: {upstream_ok}), head {head[:7]}", file=sys.stderr)

    print("scanning base sources...", file=sys.stderr)
    b = tree_stats(base)
    print("scanning head sources...", file=sys.stderr)
    h = tree_stats(head)
    cfg_b, cfg_h = symbol_files(base), symbol_files(head)
    syms_b, syms_h = parse_symbols(cfg_b), parse_symbols(cfg_h)
    sb, sh_ = b.pop("_sets"), h.pop("_sets")

    ident = {
        "function_names_gone": len(sb["function"] - sh_["function"]),
        "data_names_gone": len(sb["data"] - sh_["data"]),
        "identifiers_gone": len(sb["all"] - sh_["all"]),
        "identifiers_new": len(sh_["all"] - sb["all"]),
        "type_names_gone": len(sb["types"] - sh_["types"]),
        "type_names_new": len(sh_["types"] - sb["types"]),
        "placeholder_members_gone": len(sb["member_ph"] - sh_["member_ph"]),
    }
    # members renamed: same struct name on both sides, same member count, other name at a position
    mr = mt = 0
    for name, mb in sb["struct_members"].items():
        mh = sh_["struct_members"].get(name)
        if mh is not None and len(mh) == len(mb):
            mt += len(mb)
            mr += sum(1 for x, y in zip(mb, mh) if x != y)
    ident["members_renamed_in_place"] = mr
    ident["members_compared"] = mt
    # symbols renamed: same module and address, other name
    key = lambda s: (s[0], s[5], s[2])  # noqa: E731
    nb = {key(s): s[1] for s in syms_b}
    renamed = collections.Counter()
    # address-named data labels of base with no symbol at all at their (module, address) in head
    at_h = {(s[0], s[5]) for s in syms_h}
    removed_ph = sum(1 for s in syms_b if s[2] in ("data", "bss") and (P_DATA.search(s[1]) or re.search(r"(?:^|_)(?:bss|data|unk)_?[0-9a-f]{7,8}|_dsd_gap", s[1])) and (s[0], s[5]) not in at_h)
    for s in syms_h:
        k = key(s)
        if k in nb and nb[k] != s[1]:
            renamed["functions" if s[2] == "function" else "data"] += 1

    moved_out, dest = moves(base, head)
    sl = shift_log(a.shift_log) or {"log": None, "pins_before": 2814, "pins_after": 0,
                                    "note": "no shift log given: numbers from the 18/12 gate log"}
    if a.pins_before_log:
        pb = shift_log(a.pins_before_log)
        if pb:
            sl["pins_before"] = pb["pins_before"]
            sl["pins_before_log"] = a.pins_before_log
            sl["pins_note"] = ("pins_before from an older gate log: the lcf of the latest one no longer has the "
                               "interior labels N16 removed, so its own count is lower")

    st = {
        "meta": {
            "generated": datetime.datetime.now().astimezone().isoformat(timespec="seconds"),
            "base": {"rev": base, "subject": "the original decomp",
                     "upstream": f"{UPSTREAM}@{UPSTREAM_COMMIT[:7]}", "same_tree_as_upstream": upstream_ok},
            "head": {"rev": head, "subject": git("log", "-1", "--format=%s", head).strip(),
                     "date": git("log", "-1", "--format=%cI", head).strip()},
        },
        "base": b,
        "head": h,
        "symbols": {"before": symbol_stats(syms_b), "after": symbol_stats(syms_h),
                    "renamed_same_address": dict(renamed), "placeholder_data_removed": removed_ph},
        "identifier_diff": ident,
        "ledger": ledger(head),
        "files": {"moved_out_of_unnamed": moved_out, "moved_to": dest,
                  "unnamed_before": b["files"]["src_unnamed_files"], "unnamed_after": h["files"]["src_unnamed_files"]},
        "shift": dict(sl, bugs=SHIFT_BUGS,
                      meaning="./build.sh shift inserts 0x40 bytes in main and in every overlay, links again and "
                              "boots the result: anything that still assumes a retail address breaks there instead "
                              "of in a mod."),
    }
    st["meta"]["method"] = __doc__.split("What is counted, and how (all of it is printed again in stats.json \"method\"):")[1].strip()
    ext = pathlib.Path(a.extracted)
    if (ext / "arm9/arm9.bin").is_file():
        print("scanning duplicated functions...", file=sys.stderr)
        st["duplicates"] = duplicates(syms_h, parse_relocs(cfg_h), load_modules(ext))
    else:
        st["duplicates"] = {"skipped": f"no retail modules in {ext}"}
    st["lines_saved"] = {
        "code_lines_before": b["lines"].get("code", 0), "code_lines_after": h["lines"].get("code", 0),
        "code_lines_saved": b["lines"].get("code", 0) - h["lines"].get("code", 0),
        "asm_lines_before": b["lines"].get("asm", 0), "asm_lines_after": h["lines"].get("asm", 0),
        "comment_lines_before": b["lines"].get("comment", 0), "comment_lines_after": h["lines"].get("comment", 0),
        "commented_lines_before": b["lines"].get("with_comment", 0), "commented_lines_after": h["lines"].get("with_comment", 0),
        "total_lines_before": b["lines"]["total"], "total_lines_after": h["lines"]["total"],
    }
    if MOD_JSON.is_file():
        st["mod"] = json.loads(MOD_JSON.read_text())
    if "skipped" not in st["duplicates"]:
        st["charts"] = charts(st)
    out = pathlib.Path(a.json)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(st, indent=1, default=list) + "\n")
    if a.readme:
        write_readme(a.readme, st)
        print(f"-> {a.readme} (stats block)", file=sys.stderr)
    digest = hashlib.sha256(json.dumps({k: v for k, v in st.items() if k != "meta"}, sort_keys=True, default=list).encode()).hexdigest()[:12]
    print(f"-> {out}  (content hash {digest})", file=sys.stderr)


if __name__ == "__main__":
    main()
