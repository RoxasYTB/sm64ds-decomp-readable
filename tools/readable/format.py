"""Format src/ and include/ with the repository's .clang-format.

    python3 tools/readable/format.py [--check] [PATH ...]

asm bodies are left exactly as written: only the lines outside them are passed
to clang-format (--lines). The formatter comes from tools/python-packages-style.txt;
CLANG_FORMAT overrides its path.
"""
import argparse
import os
import pathlib
import shutil
import subprocess
import sys

REPO = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO / "tools" / "readable"))
from convention import code_files, tokens  # noqa: E402


def asm_lines(text):
    lines, line = set(), 1
    for kind, tok, in_asm, _ in tokens(text):
        if in_asm:
            lines.add(line)
        line += tok.count("\n")
    return lines


def ranges(n, skip):
    out, start = [], None
    for i in range(1, n + 1):
        if i in skip:
            if start is not None:
                out.append((start, i - 1))
                start = None
        elif start is None:
            start = i
    if start is not None:
        out.append((start, n))
    return out


def formatted(exe, path):
    text = path.read_text(encoding="utf-8")
    skip = asm_lines(text)
    n = text.count("\n") + 1
    spans = ranges(n, skip | {min(skip) - 1} if skip else skip)
    if not spans:
        return text
    args = [exe, "--style=file", f"--assume-filename={path}"]
    if skip:
        args += [f"--lines={a}:{b}" for a, b in spans]
    return subprocess.run(args, input=text, capture_output=True, text=True, check=True, cwd=REPO).stdout


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true")
    ap.add_argument("paths", nargs="*")
    a = ap.parse_args()
    exe = os.environ.get("CLANG_FORMAT") or shutil.which("clang-format")
    if not exe:
        sys.exit("clang-format not found: pip install -r tools/python-packages-style.txt, or set CLANG_FORMAT")
    files = [REPO / p for p in a.paths] if a.paths else list(code_files())
    changed = 0
    for p in files:
        new = formatted(exe, p)
        if new != p.read_text(encoding="utf-8"):
            changed += 1
            if a.check:
                print(p.relative_to(REPO))
            else:
                p.write_text(new, encoding="utf-8")
    print(f"{changed} of {len(files)} files {'would change' if a.check else 'formatted'}")
    return 1 if a.check and changed else 0


if __name__ == "__main__":
    sys.exit(main())
