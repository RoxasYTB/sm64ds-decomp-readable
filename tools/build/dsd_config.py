"""The project file dsd reads, written from config/arm9/modules.txt.

dsd wants one YAML file naming every module with its binary, its hash and its
three tables. The tables sit at fixed places under config/arm9 and the binaries
under the build directory, so the only facts of their own are the module names
and the hashes; modules.txt holds those, and this writes the YAML into the build.
"""
import pathlib

import layout


def modules(config_dir):
    for line in (pathlib.Path(config_dir) / "modules.txt").read_text(encoding="utf-8").splitlines():
        if line.strip() and not line.startswith("#"):
            name, digest = line.split()
            yield name, digest


def entry(config_dir, build_root, name, digest, indent):
    if name == "main":
        tables, binary = pathlib.Path(config_dir), "arm9"
    elif name in ("itcm", "dtcm"):
        tables, binary = pathlib.Path(config_dir) / name, name
    else:
        tables, binary = pathlib.Path(config_dir) / "overlays" / name, f"arm9_{name}"
    pad = " " * indent
    return (f"{pad}name: {name}\n"
            f"{pad}object: {build_root / 'build' / binary}.bin\n"
            f"{pad}hash: {digest}\n"
            f"{pad}delinks: {tables / 'delinks.txt'}\n"
            f"{pad}symbols: {tables / 'symbols.txt'}\n"
            f"{pad}relocations: {tables / 'relocs.txt'}\n")


def write(out, config_dir=layout.CONFIG, build_root=layout.REPO / "build"):
    config_dir, build_root = pathlib.Path(config_dir).resolve(), pathlib.Path(build_root).resolve()
    rows = list(modules(config_dir))
    text = [f"rom_config: {layout.REPO / 'extracted' / 'dsd' / 'config.yaml'}\n",
            f"build_path: {build_root}\n",
            f"delinks_path: {build_root / 'delinks'}\n",
            "main_module:\n"]
    text += [entry(config_dir, build_root, n, d, 2) for n, d in rows if n == "main"]
    text.append("autoloads:\n")
    for kind in ("itcm", "dtcm"):
        for n, d in rows:
            if n == kind:
                text.append(f"  - kind: {kind.capitalize()}\n" + entry(config_dir, build_root, n, d, 4))
    text.append("overlays:\n")
    for n, d in rows:
        if n.startswith("ov"):
            text.append(f"  - id: {int(n[2:])}\n" + entry(config_dir, build_root, n, d, 4))
    out = pathlib.Path(out)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text("".join(text), encoding="utf-8")
    return out
