"""Build the ROM from source: compile, fit, link, package.

    python3 tools/build/make.py [--link-only] [--mod-opt] [-j N]

  build/obj/       raw mwccarm objects (cached in build/cc-cache)
  build/src/...    the same objects fitted to their units (trim.py)
  build/delinks/   the ROM bytes no unit owns (dsd delink)
  build/arm9.lcf, build/objects.txt, build/final_link.o
  build/build/     the linked modules; build/sm64ds.nds

Every unit of config/arm9/**/delinks.txt must have its source and must fit: a
missing file or a range the compiled code does not fill stops the build.
"""
import argparse
import hashlib
import os
import pathlib
import subprocess
import sys
import time

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / "readable"))
import cc  # noqa: E402
import layout  # noqa: E402
import link  # noqa: E402
import trim  # noqa: E402

REPO = layout.REPO
BUILD = REPO / "build"


def step(name, t0):
    print(f"      {name} ({time.monotonic() - t0:.1f} s)")


def bound_by_address():
    p = layout.CONFIG / "bound-by-address.txt"
    return {l.strip() for l in p.read_text().splitlines() if l.strip() and not l.startswith("#")}


def fit_all(obj_root, mod_opt):
    errors, published = [], 0
    for u in layout.units():
        raw = (obj_root / u.path).with_suffix(".o").read_bytes()
        try:
            out, _fit, pub = trim.fit_object(raw, u, relaxed=mod_opt and trim.differs_from_stock(u, raw))
        except trim.FitError as e:
            errors.append(f"{u.path}: {e}")
            continue
        unknown = _fit.unknown_names - bound_by_address()
        if unknown:
            errors.append(f"{u.path}: refers to names no ROM symbol has: {', '.join(sorted(unknown)[:6])}")
        published += pub
        dst = (BUILD / u.path).with_suffix(".o")
        dst.parent.mkdir(parents=True, exist_ok=True)
        dst.write_bytes(out)
    return errors, published


def package(rom_out, config_yaml=None, build_dir=BUILD / "build"):
    import dsd_config
    import romfix
    config_yaml = config_yaml or dsd_config.write(BUILD / "dsd" / "config.yaml")
    link.dsd("rom", "config", "--elf", str(pathlib.Path(build_dir).parent / "final_link.o"),
             "--config", str(config_yaml))
    romfix.restore_overlay_signing(build_dir)
    link.dsd("rom", "build", "--config", str(build_dir / "rom_config.yaml"), "--rom", str(rom_out),
             *romfix.bios_args(), quiet=("Compressing",))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("-j", type=int, default=int(os.environ.get("JOBS", os.cpu_count() or 4)))
    ap.add_argument("--link-only", action="store_true", help="stop after the link (mod and shift)")
    ap.add_argument("--mod-opt", action="store_true", help="compile with -DSM64DS_MOD_OPT")
    ap.add_argument("--rom-out", default=str(BUILD / "sm64ds.nds"))
    a = ap.parse_args()
    t0 = time.monotonic()
    missing = [u.path for u in layout.units() if not (REPO / u.path).is_file()]
    if missing:
        sys.exit("!! units without a source: " + ", ".join(missing[:10]))
    obj_root = BUILD / ("obj-opt" if a.mod_opt else "obj")
    print(f"[1/4] mwccarm, {len(cc.sources())} sources")
    counts, errors = cc.build(cc.sources(), obj_root, a.j, BUILD / "cc-cache", a.mod_opt)
    for rel, err in errors[:10]:
        print(f"!! {rel}\n{err}")
    if errors:
        sys.exit(1)
    step(", ".join(f"{v} {k}" for k, v in sorted(counts.items())), t0)
    print("[2/4] fit")
    errors, published = fit_all(obj_root, a.mod_opt)
    for e in errors[:20]:
        print("!!", e)
    if errors:
        sys.exit(f"!! {len(errors)} unit(s) do not fit their ROM ranges")
    step(f"{len(layout.units())} units fitted, {published} ROM symbols published", t0)
    print("[3/4] dsd delink + lcf, mwldarm")
    link.prepare()
    for m in link.link()[:20]:
        print("     ", m)
    step("linked", t0)
    if a.link_only:
        return 0
    print("[4/4] dsd rom")
    package(a.rom_out)
    sha = hashlib.sha1(pathlib.Path(a.rom_out).read_bytes()).hexdigest()
    step(f"{a.rom_out}: {sha}", t0)
    return 0


if __name__ == "__main__":
    sys.exit(main())
