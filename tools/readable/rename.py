#!/usr/bin/env python3
"""Rename a symbol by (module, address), everywhere it is spelled.

    rename.py MODULE ADDR NEW [--old NAME] [--files F ...] [--why TEXT] [--dry-run]
    rename.py --ident OLD NEW [--files F ...] [--why TEXT] [--dry-run]   # a type/class name
    rename.py --move SRC DST [--dry-run]                                  # move a source file
    rename.py --batch FILE.tsv [--dry-run]    # rows: MODULE ADDR NEW [WHY] | ident OLD NEW [WHY]
                                              #       | move SRC DST
    rename.py --replay LEDGER.tsv --files F ...  # re-apply a ledger's word renames to F
                                                 # (merge conflicts: take theirs, replay ours)
  --owner Nk (or SM64DS_OWNER=Nk): refuse anything outside brief Nk (tools/readable/owners.py)
  and write the ledger to symbols/renames/Nk.tsv instead of symbols/readable_renames.tsv.

MODULE is main (or arm9), itcm, dtcm or ovNNN. Overlays share addresses (0x020ad660 is a
different function in ov000, ov002, ov003, ov004 and ov007), so a symbol is always named
by module AND address, never by address alone.

What a symbol rename does:
  1. config/arm9/<module>/symbols.txt: the symbol line. For C++ the identifier is the
     length-prefixed component of the mangled name (`_ZN7daPly_c19func_ov002_020cb474Ev`
     -> `_ZN7daPly_c9StWalkEndEv`); a local static keeps its `$NNNN` suffix.
  2. Every other text file under config/ that spells the exact old symbol (TU manifests,
     version overrides, exception lists).
  3. src/ and include/: the identifier, as a whole word, comments included. If the
     identifier is unique (no other symbol in any module uses it) this is tree-wide.
     If it is not (a member name like `Render`), --files is required and only those
     files are edited.
  4. the ledger (symbols/renames/Nk.tsv with --owner): module, address, old, new, evidence.
Refused: a name that already exists (a symbol in any module, or an identifier in
src/include), a non-identifier, any identifier that is part of an RTTI symbol
(_ZTS/_ZTI: class names stored in the ROM as strings), and the src/data/ placeholders
(tools/cartridge_resources.py fills them from the ROM at build time).

--ident renames a type (class/struct/enum/typedef without RTTI) or a struct field: every
mangled name that contains it as a component, in every module, plus the source words.
A word spelled in more than one header (a field name like `unk_1c`, shared by many
structs) needs --files: list the header and the users; a missed or extra file fails to
compile, which is how the build tells you (the new name is fresh, so a wrong
`x->newName` can never compile against another struct).
--move moves a source file with git mv and rewrites its path in config/ (delinks.txt,
TU manifests) and in src/include/notes references.

Byte-neutral by construction for names. The proof is still the build:
    ./build.sh check     (incremental)        ./build.sh matching     (full gate)
"""
import argparse
import os
import pathlib
import re
import subprocess
import sys

REPO = pathlib.Path(__file__).resolve().parents[2]
CFG = REPO / "config" / "arm9"
LEDGER = REPO / "symbols" / "readable_renames.tsv"
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import owners as OWN  # noqa: E402
IDENT = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")
SYMLINE = re.compile(r"^(\S+)(\s+kind:\S+.*\baddr:0x)([0-9a-fA-F]+)(.*)$")
TEXT_SUFFIXES = {".c", ".cpp", ".h", ".hpp", ".inc", ".s", ".txt", ".json", ".jsonl", ".md",
                 ".tsv", ".yaml", ".yml", ".lcf"}


COMMENT = re.compile(r'"(?:\\.|[^"\\\n])*"|//[^\n]*|/\*.*?\*/', re.S)


class RenameError(Exception):
    pass


def module_dir(module):
    m = module.lower()
    if m in ("main", "arm9"):
        return CFG
    if m in ("itcm", "dtcm"):
        return CFG / m
    if re.fullmatch(r"ov\d{3}", m):
        d = CFG / "overlays" / m
        if d.is_dir():
            return d
    raise RenameError(f"unknown module {module!r} (main, itcm, dtcm, ov000..ov102)")


def all_symbol_files():
    return [CFG / "symbols.txt", CFG / "itcm" / "symbols.txt", CFG / "dtcm" / "symbols.txt",
            *sorted((CFG / "overlays").glob("ov*/symbols.txt"))]


# --- Itanium mangling: just enough to find and swap one identifier component --------

def components(mangled):
    """[(start, end, name)] of the length-prefixed source names in a mangled symbol."""
    out, i, n = [], 0, len(mangled)
    while i < n:
        if mangled[i].isdigit() and (i == 0 or not mangled[i - 1].isdigit()):
            j = i
            while j < n and mangled[j].isdigit():
                j += 1
            ln = int(mangled[i:j])
            if 0 < ln <= n - j:
                name = mangled[j:j + ln]
                if IDENT.match(name):
                    out.append((i, j + ln, name))
                    i = j + ln
                    continue
        i += 1
    return out


def leaf_identifier(symbol):
    """The source identifier a symbol is named by."""
    base = symbol.split("$", 1)[0]
    if not base.startswith("_Z"):
        return base
    i = 2
    if base.startswith("_ZN"):
        i = 3
        while i < len(base) and base[i] in "rVK":
            i += 1
        last = None
        while i < len(base) and base[i] != "E":
            c = base[i]
            if c.isdigit():
                j = i
                while base[j].isdigit():
                    j += 1
                ln = int(base[i:j])
                last = base[j:j + ln]
                i = j + ln
            elif base[i:i + 2] in ("C1", "C2", "C3", "D0", "D1", "D2"):
                raise RenameError(f"{symbol!r} is a constructor/destructor: rename the class")
            elif base[i:i + 2] in ("St", "Sa", "Sb", "Ss"):
                i += 2
            else:
                raise RenameError(f"cannot read the mangled name {symbol!r} (template or operator)")
        if not last:
            raise RenameError(f"cannot read the mangled name {symbol!r}")
        return last
    if base.startswith("_ZL"):
        i = 3
    m = re.match(r"(\d+)", base[i:])
    if not m:
        raise RenameError(f"cannot read the mangled name {symbol!r} (operator?)")
    ln = int(m[1])
    return base[i + len(m[1]):i + len(m[1]) + ln]


def swap_component(symbol, old, new):
    """Replace every `<len(old)>old` component of a mangled symbol by `<len(new)>new`."""
    if not symbol.startswith("_Z"):
        base, sep, rest = symbol.partition("$")
        return (new if base == old else base) + sep + rest
    out, last = [], 0
    for start, end, name in components(symbol):
        if name == old:
            out.append(symbol[last:start] + f"{len(new)}{new}")
            last = end
    out.append(symbol[last:])
    return "".join(out)


# --- the tree ------------------------------------------------------------------------

def source_files():
    data = REPO / "src" / "data"
    for root in ("src", "include"):
        for p in (REPO / root).rglob("*"):
            if p.is_file() and p.suffix in (".c", ".cpp", ".h", ".hpp", ".inc", ".s") \
                    and data not in p.parents:
                yield p


def config_files():
    for p in (REPO / "config").rglob("*"):
        if p.is_file() and p.suffix in TEXT_SUFFIXES and p.name != "symbols.txt":
            yield p


def load_symbols(plan):
    """[(path, lineno, name, addr)] for every symbol of every module, as the plan has them."""
    rows = []
    for f in all_symbol_files():
        for i, line in enumerate(plan.text(f).splitlines()):
            m = SYMLINE.match(line)
            if m:
                rows.append((f, i, m[1], int(m[3], 16)))
    return rows


def word_re(word):
    # not inside a path: `src/unnamed/.../func_0201a2f8.cpp` moves with --move, not here
    return re.compile(r"(?<![A-Za-z0-9_/])" + re.escape(word) + r"(?![A-Za-z0-9_]|\.(?:c|cpp|h|o)\b)")


class Plan:
    def __init__(self, dry, owner=None):
        self.dry = dry
        self.owner = owner
        self.ledger = LEDGER if owner is None else REPO / "symbols" / "renames" / f"{owner}.tsv"
        self.edits = {}      # path -> new text
        self.moves = []      # (src, dst)
        self.cache = {}

    def text(self, path):
        if path in self.edits:
            return self.edits[path]
        if path not in self.cache:
            self.cache[path] = (path.read_text(encoding="utf-8", errors="surrogateescape")
                                if path.exists() else "")
        return self.cache[path]

    def code(self, path):
        """The text without its comments (string literals kept), for collision checks."""
        return COMMENT.sub(lambda m: m[0] if m[0][0] == '"' else " ", self.text(path))

    def put(self, path, text):
        if text != self.text(path):
            self.edits[path] = text

    def apply(self):
        for path, text in self.edits.items():
            if not self.dry:
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(text, encoding="utf-8", errors="surrogateescape")
        for src, dst in self.moves:
            if not self.dry:
                dst.parent.mkdir(parents=True, exist_ok=True)
                subprocess.run(["git", "-C", str(REPO), "mv", str(src), str(dst)], check=True)
        return len(self.edits), len(self.moves)


def rtti_components(symbols):
    out = set()
    for _f, _i, name, _a in symbols:
        if name.startswith(("_ZTS", "_ZTI")):
            out.update(c[2] for c in components(name))
    return out


def check_new(new, symbols, plan, allow_word=False):
    if not IDENT.match(new):
        raise RenameError(f"{new!r} is not a C identifier")
    for _f, _i, name, _a in symbols:
        if name.split("$", 1)[0] == new or any(c[2] == new for c in components(name)):
            raise RenameError(f"{new!r} already names a symbol ({name})")
    if not allow_word:
        # In code, not in comments: the evidence comment next to a placeholder often
        # spells the very name it should get (`data_ov002_0211013c /* St_Walk */`).
        rx = word_re(new)
        for p in source_files():
            if rx.search(plan.text(p)) and rx.search(plan.code(p)):
                raise RenameError(f"{new!r} already appears in {p.relative_to(REPO)}")


def rewrite_sources(plan, old, new, files):
    rx = word_re(old)
    n = 0
    targets = files if files is not None else list(source_files())
    for p in targets:
        t = plan.text(p)
        t2, k = rx.subn(new, t)
        if k:
            plan.put(p, t2)
            n += k
    return n


def rewrite_config(plan, renames):
    """renames: {old_symbol: new_symbol}, exact tokens."""
    if not renames:
        return 0
    rx = re.compile(r"(?<![A-Za-z0-9_$/])(" + "|".join(re.escape(k) for k in sorted(renames, key=len, reverse=True))
                    + r")(?![A-Za-z0-9_]|\.(?:c|cpp|h|o)\b)")
    n = 0
    for p in config_files():
        t = plan.text(p)
        t2, k = rx.subn(lambda m: renames[m[1]], t)
        if k:
            plan.put(p, t2)
            n += k
    return n


def ledger(plan, row):
    text = plan.text(plan.ledger) or "module\taddr\told\tnew\tevidence\n"
    plan.put(plan.ledger, text + "\t".join(c.replace("\t", " ") for c in row) + "\n")


def check_owner(plan, what, owner):
    if plan.owner is not None and owner != plan.owner:
        raise RenameError(f"{what} belongs to {owner or 'nobody'}, not {plan.owner} "
                          f"(tools/readable/owners.py): leave it to its owner")


def resolve_files(files):
    if files is None:
        return None
    out = []
    for f in files:
        p = (REPO / f).resolve()
        if not p.is_file():
            raise RenameError(f"--files: no such file {f}")
        out.append(p)
    return out


def rename_symbol(plan, module, addr, new, old_name=None, files=None, why=""):
    mdir = module_dir(module)
    symbols = load_symbols(plan)
    here = [r for r in symbols if r[0] == mdir / "symbols.txt" and r[3] == addr]
    if old_name:
        here = [r for r in here if r[2] == old_name]
    if not here:
        raise RenameError(f"no symbol at {module}:0x{addr:08x}" + (f" named {old_name}" if old_name else ""))
    if len(here) > 1:
        raise RenameError(f"{len(here)} symbols at {module}:0x{addr:08x} "
                          f"({', '.join(r[2] for r in here)}): pass --old")
    sym_file, lineno, old_sym, _ = here[0]
    src = OWN.source_at(module.lower().replace("arm9", "main"), addr)
    cart = (REPO / "tools" / "cartridge_resources.py").read_text(encoding="utf-8")
    if re.search(r'\("' + re.escape(old_sym) + r'", 0x', cart):
        src = "src/data (tools/cartridge_resources.py)"
    if src and src.startswith("src/data"):
        raise RenameError(f"{old_sym} is a ROM-filled placeholder ({src}): not renamable")
    check_owner(plan, f"{module}:0x{addr:08x} ({src or 'gap'})",
                OWN.owner_of_symbol(module.lower().replace("arm9", "main"), addr))
    if old_sym.startswith(("_ZTV", "_ZTS", "_ZTI", "_ZThn", "_ZTv")):
        raise RenameError(f"{old_sym} is a vtable/RTTI record: rename its class (--ident)")
    old = leaf_identifier(old_sym)
    if old in rtti_components(symbols):
        raise RenameError(f"{old!r} is part of an RTTI name (stored in the ROM): not renamable")
    if old == new:
        raise RenameError("same name")
    users = [r for r in symbols if r[2] != old_sym and
             (r[2].split("$", 1)[0] == old or any(c[2] == old for c in components(r[2])))]
    unique = not users
    if not unique and files is None:
        raise RenameError(f"{old!r} is also used by {len(users)} other symbol(s) "
                          f"(e.g. {users[0][2]}): pass --files with the files to edit")
    check_new(new, symbols, plan, allow_word=False)
    new_sym = swap_component(old_sym, old, new)
    lines = plan.text(sym_file).splitlines(keepends=True)
    m = SYMLINE.match(lines[lineno].rstrip("\n"))
    lines[lineno] = new_sym + lines[lineno][len(m[1]):]
    plan.put(sym_file, "".join(lines))
    ncfg = rewrite_config(plan, {old_sym: new_sym} if old_sym != old else {old: new})
    nsrc = rewrite_sources(plan, old, new, None if unique else resolve_files(files))
    ledger(plan, [module, f"0x{addr:08x}", old_sym, new_sym, why])
    return f"{module}:0x{addr:08x} {old_sym} -> {new_sym}  (config {ncfg}, source {nsrc} uses)"


def rename_ident(plan, old, new, files=None, why=""):
    symbols = load_symbols(plan)
    if not IDENT.match(old):
        raise RenameError(f"{old!r} is not an identifier")
    if old in rtti_components(symbols):
        raise RenameError(f"{old!r} is part of an RTTI name (stored in the ROM): not renamable")
    check_new(new, symbols, plan, allow_word=False)
    rx = word_re(old)
    headers = [p for p in (REPO / "include").rglob("*") if p.is_file() and rx.search(plan.text(p))]
    if files is None and len(headers) > 1:
        raise RenameError(f"{old!r} is spelled in {len(headers)} headers "
                          f"({', '.join(p.name for p in headers[:5])}...): pass --files")
    if plan.owner is not None:
        defining = [p for p in headers if re.search(
            r"(?:class|struct|enum|union|typedef)\b[^;{]*\b" + re.escape(old) + r"\b", plan.text(p))]
        for p in defining or headers[:1]:
            check_owner(plan, p.relative_to(REPO).as_posix(),
                        OWN.owner_of_file(p.relative_to(REPO).as_posix()))
        for p in resolve_files(files) or []:
            pass  # users may live anywhere: the rename is mechanical there
    renames = {}
    by_file = {}
    for f, i, name, _a in symbols:
        new_name = swap_component(name, old, new) if name.startswith("_Z") else name
        if new_name != name:
            renames[name] = new_name
            by_file.setdefault(f, []).append((i, name, new_name))
    for f, rows in by_file.items():
        lines = plan.text(f).splitlines(keepends=True)
        for i, name, new_name in rows:
            lines[i] = new_name + lines[i][len(name):]
        plan.put(f, "".join(lines))
    ncfg = rewrite_config(plan, renames)
    nsrc = rewrite_sources(plan, old, new, resolve_files(files))
    ledger(plan, ["type", "-", old, new, why])
    return f"type {old} -> {new}  ({len(renames)} mangled symbol(s), config {ncfg}, source {nsrc} uses)"


def move_file(plan, src, dst):
    s, d = (REPO / src).resolve(), (REPO / dst).resolve()
    if not s.is_file():
        raise RenameError(f"no such file {src}")
    if d.exists():
        raise RenameError(f"{dst} exists")
    rs, rd = s.relative_to(REPO).as_posix(), d.relative_to(REPO).as_posix()
    check_owner(plan, rs, OWN.owner_of_file(rs))
    if not rs.startswith("include/"):
        try:
            dst_owner = OWN.owner_of_path(rd)
        except SystemExit:
            dst_owner = None
        if plan.owner is not None and dst_owner != plan.owner:
            raise RenameError(f"{rd} would belong to {dst_owner or 'no brief'} "
                              f"(tools/readable/owners.py rules): pick a folder you own, "
                              f"or add the rule there first")
    if s.suffix != d.suffix:
        raise RenameError("keep the extension (.c is C, .cpp is C++)")
    rx = re.compile(r"(?<![A-Za-z0-9_./])" + re.escape(rs) + r"(?![A-Za-z0-9_])")
    n = 0
    roots = [REPO / "config", REPO / "src", REPO / "include", REPO / "notes"]
    for root in roots:
        for p in root.rglob("*"):
            if p.is_file() and p.suffix in TEXT_SUFFIXES:
                t = plan.text(p)
                t2, k = rx.subn(rd, t)
                if k:
                    plan.put(p, t2)
                    n += k
    plan.moves.append((s, d))
    ledger(plan, ["move", "-", rs, rd, ""])
    return f"move {rs} -> {rd}  ({n} path reference(s))"


def replay(plan, ledger_path, files):
    """Re-apply a ledger's word renames to `files` (after taking the other side of a
    merge conflict). Symbol rows use the leaf identifiers; moves are not replayed."""
    if not files:
        raise RenameError("--replay needs --files")
    targets = resolve_files(files)
    config = [p for p in targets if REPO / "config" in p.parents]
    sources = [p for p in targets if p not in config]
    n = 0
    for line in pathlib.Path(ledger_path).read_text(encoding="utf-8").splitlines()[1:]:
        f = line.split("\t")
        if len(f) < 4 or f[0] == "move":
            continue
        if f[0] == "type":
            old, new = f[2], f[3]
            for p in config:   # every mangled name carrying the type, plus plain tokens
                t = plan.text(p)
                t2 = re.sub(r"(?<![A-Za-z0-9_$])_Z[A-Za-z0-9_]+",
                            lambda m: swap_component(m[0], old, new), t)
                t2, k = word_re(old).subn(new, t2)
                if t2 != t:
                    plan.put(p, t2)
                    n += k + 1
        else:
            old, new = leaf_identifier(f[2]), leaf_identifier(f[3])
            if config:         # the exact symbol, as rewrite_config spells it
                rx = re.compile(r"(?<![A-Za-z0-9_$/])" + re.escape(f[2])
                                + r"(?![A-Za-z0-9_]|\.(?:c|cpp|h|o)\b)")
                for p in config:
                    t2, k = rx.subn(f[3], plan.text(p))
                    if k:
                        plan.put(p, t2)
                        n += k
        if old != new:
            n += rewrite_sources(plan, old, new, sources)
    return f"replayed {ledger_path} on {len(targets)} file(s): {n} use(s)"


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("args", nargs="*")
    ap.add_argument("--old")
    ap.add_argument("--files", nargs="+")
    ap.add_argument("--why", default="")
    ap.add_argument("--ident", action="store_true")
    ap.add_argument("--move", action="store_true")
    ap.add_argument("--batch")
    ap.add_argument("--replay", metavar="LEDGER")
    ap.add_argument("--owner", default=os.environ.get("SM64DS_OWNER"),
                    choices=OWN.BRIEFS)
    ap.add_argument("--dry-run", action="store_true")
    a = ap.parse_args()
    plan = Plan(a.dry_run, a.owner)
    msgs = []
    try:
        if a.replay:
            msgs.append(replay(plan, a.replay, a.files))
        elif a.batch:
            for k, line in enumerate(pathlib.Path(a.batch).read_text(encoding="utf-8").splitlines(), 1):
                if not line.strip() or line.startswith("#"):
                    continue
                f = line.split("\t")
                try:
                    if f[0] == "ident":
                        msgs.append(rename_ident(plan, f[1], f[2], why=f[3] if len(f) > 3 else ""))
                    elif f[0] == "move":
                        msgs.append(move_file(plan, f[1], f[2]))
                    else:
                        msgs.append(rename_symbol(plan, f[0], int(f[1], 0), f[2],
                                                  why=f[3] if len(f) > 3 else ""))
                except RenameError as e:
                    raise RenameError(f"{a.batch}:{k}: {e}")
        elif a.move:
            msgs.append(move_file(plan, *a.args))
        elif a.ident:
            msgs.append(rename_ident(plan, a.args[0], a.args[1], a.files, a.why))
        else:
            if len(a.args) != 3:
                ap.error("MODULE ADDR NEW")
            msgs.append(rename_symbol(plan, a.args[0], int(a.args[1], 0), a.args[2],
                                      a.old, a.files, a.why))
    except RenameError as e:
        sys.exit(f"!! {e}" + ("" if not msgs else f"  (nothing written; {len(msgs)} earlier row(s) ok)"))
    for m in msgs:
        print(m)
    nf, nm = plan.apply()
    print(f"{'would edit' if a.dry_run else 'edited'} {nf} file(s), {nm} move(s)")


if __name__ == "__main__":
    main()
