"""Apply the repository's naming convention to every free identifier in src/ and include/.

    python3 tools/readable/convention.py plan  [--out build/convention.tsv]
    python3 tools/readable/convention.py apply [--map build/convention.tsv]

The convention:

    functions, methods, locals, parameters   snake_case          init_resources, half_height
    globals / file statics / members         g_ / s_ / m_ snake  g_player_count, s_timer, m_clsn
    global variables written in capitals     g_ snake            g_actor_spawn_table
    enumerators written kFoo                 SCREAMING_CASE      HEIGHT_MUL
    macros, constants already in capitals    unchanged
    types (class, struct, union, enum, typedef, namespace)   PascalCase

A name is never touched when the ROM, the SDK or the toolchain fixes it: C and C++
keywords, the NITRO-SDK, NitroSystem and MSL prefixes, the C runtime, every word
that appears as a string in the cartridge (RTTI type names, debug names), and every
identifier the SDK headers spell, and the linkage names the SDK sources
define; an SDK function's locals and parameters follow the convention. Inside
asm bodies only names that the C side also uses are rewritten, so mnemonics and
registers stay as they are. Strings, character constants, #include and #pragma lines are left alone.

The mapping is a renaming of tokens: it is applied the same way everywhere, it
is injective, and no target spelling exists anywhere in the tree beforehand, so
the program means exactly what it meant before. Linkage names change with it;
tools/readable/symsync.py carries the new names into config/arm9.
"""
import argparse
import collections
import pathlib
import re
import sys

REPO = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO / "tools" / "readable"))
from rewrite_audit import RUNTIME, SDK_PREFIX, rom_strings  # noqa: E402

CODE_SUFFIXES = {".c", ".cpp", ".h", ".hpp", ".inc", ".s"}
SDK_DIRS = ("nitro", "nnsys", "msl", "runtime")

KEYWORDS = set("""
alignas alignof and and_eq asm auto bitand bitor bool break case catch char char16_t char32_t
class compl const constexpr const_cast continue decltype default delete do double dynamic_cast
else enum explicit export extern false float for friend goto if inline int long mutable
namespace new noexcept not not_eq nullptr operator or or_eq private protected public register
reinterpret_cast return short signed sizeof static static_assert static_cast struct switch
template this thread_local throw true try typedef typeid typename union unsigned using virtual
void volatile wchar_t while xor xor_eq restrict _Bool _Complex _Imaginary
define undef include if ifdef ifndef elif else endif error warning line pragma defined
__declspec __attribute__ __inline __inline__ __asm __asm__ __volatile__ __typeof__ typeof
__FILE__ __LINE__ __DATE__ __TIME__ __func__ __cplusplus __STDC__ __option __va_start
nofralloc frfree fralloc entry opword sizeof__ __builtin_va_info va_list
NitroMain NitroStartUp NitroStaticInit main
""".split())

TOKEN = re.compile(r"""
    (?P<str>"(?:\\.|[^"\\\n])*")
  | (?P<chr>'(?:\\.|[^'\\\n])*')
  | (?P<id>[A-Za-z_$][A-Za-z0-9_$]*)
  | (?P<num>\.?[0-9](?:[0-9A-Za-z_.]|[eEpP][+-])*)
  | (?P<nl>\n)
  | (?P<other>.)
""", re.S | re.X)

TYPE_DECL = re.compile(r"\b(?:class|struct|union|enum|namespace)\s+([A-Za-z_]\w*)")
TYPEDEF_NAME = re.compile(r"\btypedef\b[^;{]*?(?:\(\s*\*\s*([A-Za-z_]\w*)\s*\)|([A-Za-z_]\w*)\s*(?:\[[^\]]*\])?\s*;)")
TEMPLATE_PARAM = re.compile(r"\b(?:typename|class)\s+([A-Za-z_]\w*)\s*[,>=]")
WORD = re.compile(r"[A-Z]+(?=[A-Z][a-z])\d*|[A-Z]?[a-z]+\d*|[A-Z]+\d*|\d+[a-z]*")


def code_files():
    for top in ("src", "include"):
        for p in sorted((REPO / top).rglob("*")):
            if p.is_file() and p.suffix in CODE_SUFFIXES:
                yield p


def is_sdk_file(p):
    rel = p.relative_to(REPO).parts
    return any(d in rel for d in SDK_DIRS) or bool(SDK_PREFIX.match(p.stem)) or p.stem.startswith("_")


def tokens(text):
    """(kind, text, in_asm, in_directive) for each token; directive is the name of the # line."""
    out = []
    directive = None
    at_line_start = True
    depth = 0
    asm_depth = None
    pending_asm = False
    for m in TOKEN.finditer(text):
        kind = m.lastgroup
        tok = m.group()
        if kind == "nl":
            if not text[max(0, m.start() - 1):m.start()] == "\\":
                directive = None
            at_line_start = True
            out.append((kind, tok, asm_depth is not None, directive))
            continue
        if kind == "other" and tok in " \t\r\f\v":
            out.append((kind, tok, asm_depth is not None, directive))
            continue
        if at_line_start and tok == "#":
            directive = ""
        elif directive == "" and kind == "id":
            directive = tok
        at_line_start = False
        if directive is None:
            if kind == "id" and tok in ("asm", "__asm", "__asm__"):
                pending_asm = True
            elif tok == ";" and pending_asm and asm_depth is None:
                pending_asm = False
            elif tok == "{":
                depth += 1
                if pending_asm and asm_depth is None:
                    asm_depth = depth
                    pending_asm = False
            elif tok == "}":
                if asm_depth is not None and depth == asm_depth:
                    asm_depth = None
                    out.append((kind, tok, False, directive))
                    depth -= 1
                    continue
                depth -= 1
        out.append((kind, tok, asm_depth is not None, directive))
    return out


def words(name):
    core = name.strip("_")
    parts = []
    for chunk in core.split("_"):
        parts.extend(WORD.findall(chunk) or ([chunk] if chunk else []))
    return parts


def snake(name):
    lead = name[:len(name) - len(name.lstrip("_"))]
    trail = name[len(name.rstrip("_")):]
    w = words(name)
    return lead + "_".join(x.lower() for x in w) + trail if w else name


def pascal(name):
    if name[:1].isupper() and "_" not in name:
        return name
    w = words(name)
    return "".join(x[:1].upper() + x[1:] if x[:1].isalpha() else x for x in w) if w else name


def target(name, types, caps_data=frozenset()):
    if name in caps_data:
        return "g_" + name.lower()
    if not any(c.islower() for c in name):
        return name
    if not any(c.isupper() for c in name) and "$" not in name:
        return name
    if name in types:
        return pascal(name)
    if re.match(r"^k[A-Z]", name):
        return "_".join(x.upper() for x in words(name[1:]))
    if re.match(r"^[gsm][A-Z]", name):
        return name[0] + "_" + snake(name[1:])
    return snake(name)


def imposed(name, romwords):
    return (name in KEYWORDS or name in romwords or "$" in name or name.startswith("_Z")
            or bool(SDK_PREFIX.match(name)) or bool(RUNTIME.match(name)))


def rom_names():
    """Every word of the cartridge, and every name inside its RTTI type strings (N5mHeap6Heap_tE)."""
    words = rom_strings(REPO)
    out = set(words)
    for w in words:
        for m in re.finditer(r"(?=(\d+)([A-Za-z_]\w*))", w):
            out.add(m.group(2)[:int(m.group(1))])
    return out


def linkage_names():
    """(names of every ROM symbol and of the parts of the mangled ones, the data subset)."""
    from rewrite_audit import ident_parts
    every, data = set(), set()
    for p in (REPO / "config" / "arm9").rglob("symbols.txt"):
        for line in p.read_text().splitlines():
            name, _, rest = line.partition(" ")
            parts = ident_parts(name)
            every.update(parts)
            if "kind:data" in rest:
                data.update(parts)
    return every, data


def plan():
    romwords = rom_names()
    linkage, data_names = linkage_names()
    sdk_api = set()
    sdk_tokens = set()
    seen = collections.Counter()
    asm_only = set()
    keep = set()
    types = set()
    member, called = set(), set()
    for p in code_files():
        text = p.read_text(encoding="utf-8", errors="replace")
        sdk = is_sdk_file(p)
        for m in TYPE_DECL.finditer(text):
            types.add(m.group(1))
        for m in TYPEDEF_NAME.finditer(text):
            types.add(m.group(1) or m.group(2))
        for m in TEMPLATE_PARAM.finditer(text):
            types.add(m.group(1))
        toks = [t for t in tokens(text) if t[0] not in ("nl",) and t[1].strip()]
        for i, (kind, tok, in_asm, directive) in enumerate(toks):
            if kind != "id":
                continue
            if directive == "include":
                continue
            if directive == "pragma":
                keep.add(tok)
                continue
            if i and toks[i - 1][1] in (".", ">") and (toks[i - 1][1] == "." or toks[i - 2][1] == "-"):
                member.add(tok)
            if i + 1 < len(toks) and toks[i + 1][1] == "(":
                called.add(tok)
            if in_asm:
                asm_only.add(tok)
                continue
            seen[tok] += 1
            if sdk:
                sdk_tokens.add(tok)
                if p.suffix in (".h", ".hpp"):
                    sdk_api.add(tok)
    keep |= sdk_api | (sdk_tokens & linkage)
    caps_data = {n for n in data_names if n in seen and not any(c.islower() for c in n)
                 and any(c.isupper() for c in n) and n not in keep}
    asm_only -= set(seen)
    universe = set(seen) | asm_only | keep
    mapping, skipped = {}, collections.Counter()
    for name in seen:
        if name in keep or imposed(name, romwords):
            continue
        new = target(name, types, caps_data)
        if new != name:
            mapping[name] = new
    by_target = collections.defaultdict(list)
    for a, b in mapping.items():
        by_target[b].append(a)
    for b, srcs in list(by_target.items()):
        if (len(srcs) != 1 or b not in seen or b in keep or b in mapping or imposed(b, romwords)
                or seen[b] > seen[srcs[0]] or not re.match(r"^[a-z][a-z0-9_]*$", b)):
            continue
        if b in member:
            options = ["m_" + b, "m_" + b + "_slot"]
        elif b not in called:
            options = [b + "_value"]
        else:
            continue
        for moved in options:
            if moved not in universe and moved not in by_target:
                mapping[b] = moved
                by_target[moved].append(b)
                universe.discard(b)
                break
    for b, srcs in by_target.items():
        if len(srcs) > 1 or b in universe or b in KEYWORDS or not re.match(r"^[A-Za-z_]\w*$", b):
            for a in srcs:
                del mapping[a]
                skipped[a] = 1
    return mapping, sorted(skipped), seen


def apply(mapping):
    changed = 0
    for p in code_files():
        text = p.read_text(encoding="utf-8", errors="replace")
        out = []
        for kind, tok, in_asm, directive in tokens(text):
            if kind == "id" and directive not in ("include", "pragma") and tok in mapping:
                out.append(mapping[tok])
            else:
                out.append(tok)
        new = "".join(out)
        if new != text:
            p.write_text(new, encoding="utf-8")
            changed += 1
    return changed


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("cmd", choices=["plan", "apply"])
    ap.add_argument("--out", default=str(REPO / "build" / "convention.tsv"))
    ap.add_argument("--map", default=str(REPO / "build" / "convention.tsv"))
    a = ap.parse_args()
    if a.cmd == "plan":
        mapping, skipped, seen = plan()
        out = pathlib.Path(a.out)
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text("".join(f"{k}\t{v}\n" for k, v in sorted(mapping.items())))
        uses = sum(seen[k] for k in mapping)
        print(f"{len(mapping)} names renamed ({uses} uses), {len(skipped)} left as they are "
              f"because the new spelling clashes -> {out}")
    else:
        mapping = dict(line.split("\t") for line in pathlib.Path(a.map).read_text().splitlines())
        print(f"{apply(mapping)} files rewritten")


if __name__ == "__main__":
    main()
