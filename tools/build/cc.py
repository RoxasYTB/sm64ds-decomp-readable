"""Compile the sources the module map names, with mwccarm under Wine.

    python3 tools/build/cc.py [-j N] [--out build/obj] [--mod-opt] [PATH ...]

Each object is cached by the bytes of its source and of every header the
compiler reported reading (-MD), plus the compiler and its flags. A changed
header recompiles exactly the files that included it.
"""
import argparse
import concurrent.futures
import hashlib
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import layout  # noqa: E402

REPO = layout.REPO
MW = REPO / "tools" / "mwccarm"
COMPILER = MW / "2004" / "b56" / "mwccarm.exe"
LAUNCH = REPO / "tools" / "readable" / "wine-launch.sh"
FLAGS = ["-O4,p", "-enum", "int", "-char", "signed", "-interworking", "-proc", "arm946e",
         "-gccext,on", "-msgstyle", "gcc", "-Cpp_exceptions", "off"]
CACHE_FORMAT = b"cc-1"


def language(path):
    if path.suffix == ".cpp":
        return "c++"
    with open(path, "rb") as f:
        return "c++" if f.read(5) == b"//cpp" else "c99"


def flags_for(path, mod_opt=False):
    out = FLAGS + ["-lang", language(path)]
    if mod_opt:
        out.append("-DSM64DS_MOD_OPT")
    return out


def digest(*parts):
    h = hashlib.sha256(CACHE_FORMAT)
    for p in parts:
        h.update(len(p).to_bytes(4, "little"))
        h.update(p)
    return h.hexdigest()


def winpath_to_unix(p):
    p = p.strip().rstrip("\\").strip()
    if re.match(r"^[A-Za-z]:\\", p):
        p = p[2:].replace("\\", "/")
    return p


def read_deps(dfile, src):
    text = dfile.read_text(encoding="utf-8", errors="replace")
    _, _, rest = text.partition(": ")
    out = [str(src)]
    for item in rest.split("\\\n"):
        item = winpath_to_unix(item)
        if item:
            p = (dfile.parent / item.replace("\\", "/")).resolve()
            if p.is_file() and str(p) not in out:
                out.append(str(p))
    return out


class Cache:
    def __init__(self, root):
        self.root = pathlib.Path(root)
        (self.root / "deps").mkdir(parents=True, exist_ok=True)
        (self.root / "obj").mkdir(parents=True, exist_ok=True)

    def source_key(self, rel, flags):
        return digest(rel.encode(), " ".join(flags).encode(), COMPILER.read_bytes()[:4096])

    def object_key(self, skey):
        f = self.root / "deps" / skey
        if not f.is_file():
            return None
        parts = [skey.encode()]
        for dep in f.read_text().splitlines():
            try:
                parts.append(pathlib.Path(dep).read_bytes())
            except OSError:
                return None
        return digest(*parts)

    def get(self, skey, out):
        okey = self.object_key(skey)
        if okey and (self.root / "obj" / okey).is_file():
            shutil.copyfile(self.root / "obj" / okey, out)
            return True
        return False

    def put(self, skey, deps, obj):
        (self.root / "deps" / skey).write_text("\n".join(deps) + "\n")
        okey = self.object_key(skey)
        if okey:
            tmp = self.root / "obj" / f".{okey}.{os.getpid()}"
            shutil.copyfile(obj, tmp)
            os.replace(tmp, self.root / "obj" / okey)


def compile_one(rel, out_root, cache_root, mod_opt):
    src = REPO / rel
    out = pathlib.Path(out_root) / pathlib.Path(rel).with_suffix(".o")
    out.parent.mkdir(parents=True, exist_ok=True)
    flags = flags_for(src, mod_opt)
    cache = Cache(cache_root) if cache_root else None
    skey = cache.source_key(rel, flags) if cache else None
    if cache and cache.get(skey, out):
        return rel, "hit", None
    scratch = tempfile.mkdtemp(prefix="cc-", dir=str(pathlib.Path(out_root)))
    try:
        cmd = [str(LAUNCH), str(COMPILER), *flags, "-MD", "-i", str(REPO / "include"),
               "-c", str(src), "-o", str(out)]
        env = dict(os.environ, LM_LICENSE_FILE=str(MW / "license.dat"))
        r = subprocess.run(cmd, capture_output=True, text=True, cwd=scratch, env=env)
        if r.returncode or not out.is_file():
            msg = "\n".join(l for l in (r.stdout + r.stderr).splitlines()
                            if "error" in l.lower() or rel.split("/")[-1] in l)
            return rel, "error", msg[:1500]
        dfiles = list(pathlib.Path(scratch).glob("*.d"))
        if cache and dfiles:
            cache.put(skey, read_deps(dfiles[0], src), out)
        return rel, "compiled", None
    finally:
        shutil.rmtree(scratch, ignore_errors=True)


def sources():
    seen, out = set(), []
    for u in layout.units():
        if u.path not in seen and (REPO / u.path).is_file():
            seen.add(u.path)
            out.append(u.path)
    return out


def build(paths, out_root, jobs, cache_root, mod_opt=False):
    counts, errors = {}, []
    with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as ex:
        for rel, what, err in ex.map(lambda p: compile_one(p, out_root, cache_root, mod_opt), paths):
            counts[what] = counts.get(what, 0) + 1
            if err is not None:
                errors.append((rel, err))
    return counts, errors


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("paths", nargs="*")
    ap.add_argument("-j", type=int, default=int(os.environ.get("JOBS", os.cpu_count() or 4)))
    ap.add_argument("--out", default=str(REPO / "build" / "obj"))
    ap.add_argument("--cache", default=str(REPO / "build" / "cc-cache"))
    ap.add_argument("--no-cache", action="store_true")
    ap.add_argument("--mod-opt", action="store_true")
    a = ap.parse_args()
    paths = a.paths or sources()
    counts, errors = build(paths, a.out, a.j, None if a.no_cache else a.cache, a.mod_opt)
    print("cc:", ", ".join(f"{v} {k}" for k, v in sorted(counts.items())))
    for rel, err in errors[:20]:
        print(f"!! {rel}\n{err}")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
