"""Link the fitted objects and the gap objects into the modules.

    python3 tools/build/link.py

`dsd lcf` writes the command file and the object list; this adds what NitroSDK's
own template defines and dsd does not (the stack sizes the boot code loads as
constants, the arena symbols), then runs mwldarm.
"""
import os
import pathlib
import re
import subprocess
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "modbuild"))
import layout  # noqa: E402

REPO = layout.REPO
BUILD = REPO / "build"
DSD = REPO / "tools" / "bin" / "dsd.exe"
LINKER = REPO / "tools" / "mwccarm" / "1.2" / "sp2p3" / "mwldarm.exe"
LAUNCH = REPO / "tools" / "readable" / "wine-launch.sh"
CONFIG_YAML = BUILD / "dsd" / "config.yaml"
ENTRY = 0x02004800
SDK_CONSTANTS = (("SDK_SYS_STACKSIZE", 0x0), ("SDK_IRQ_STACKSIZE", 0x600))


def dsd(*args, quiet=()):
    r = subprocess.run([str(DSD), *args], capture_output=True, text=True, cwd=REPO)
    out = "\n".join(l for l in (r.stdout + r.stderr).splitlines()
                     if l.strip() and "[INFO" not in l and not any(q in l for q in quiet))
    if r.returncode:
        raise SystemExit(f"dsd {args[0]} failed:\n{out[-3000:]}")
    return out


def entry_name():
    for s in layout.symbols("main")[1].get(ENTRY, []):
        if s.kind == "function":
            return s.name
    raise SystemExit("no function at the ARM9 entry point")


def with_sdk_constants(text):
    head = "SECTIONS {\n"
    if head not in text:
        raise SystemExit("unexpected lcf: no SECTIONS block")
    rows = "".join(f"    {n} = 0x{v:08x};\n" for n, v in SDK_CONSTANTS if f"{n} =" not in text)
    return text.replace(head, head + rows, 1)


def prepare():
    import dsd_config
    dsd_config.write(CONFIG_YAML)
    dsd("delink", "-c", str(CONFIG_YAML), quiet=("No module for relocation",))
    dsd("lcf", "-c", str(CONFIG_YAML))
    import lcfsyms
    lcf = BUILD / "arm9.lcf"
    text = with_sdk_constants(lcf.read_text(encoding="utf-8"))
    lcf.write_text(lcfsyms.add(text), encoding="utf-8")


def link(lcf=None, objects=None, out=None):
    lcf = lcf or BUILD / "arm9.lcf"
    objects = objects or BUILD / "objects.txt"
    out = out or BUILD / "final_link.o"
    cmd = [str(LAUNCH), str(LINKER), "-proc", "arm946e", "-nostdlib", "-interworking",
           "-m", entry_name(), "-map", "closure,unused", "-msgstyle", "gcc", "-nodead",
           f"@{objects}", str(lcf), "-o", str(out)]
    env = dict(os.environ, LM_LICENSE_FILE=str(REPO / "tools" / "mwccarm" / "license.dat"))
    r = subprocess.run(cmd, capture_output=True, text=True, cwd=REPO, env=env)
    msgs = [l for l in (r.stdout + r.stderr).splitlines() if re.search(r"error|warning", l, re.I)
            and "MWCIncludes" not in l]
    if r.returncode or not pathlib.Path(out).is_file():
        raise SystemExit("mwldarm failed:\n" + "\n".join(msgs[:40]))
    return msgs


if __name__ == "__main__":
    prepare()
    for m in link()[:20]:
        print(m)
