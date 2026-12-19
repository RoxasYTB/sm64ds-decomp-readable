"""A copy of config/arm9 whose build paths point somewhere else (the mod build
packages its own modules from build/mod/ without touching build/)."""
import pathlib
import re
import shutil

import layout


def copy_for(out_root, build_root):
    out_root, build_root = pathlib.Path(out_root), pathlib.Path(build_root).resolve()
    dst = out_root / "arm9"
    if out_root.exists():
        shutil.rmtree(out_root)
    shutil.copytree(layout.CONFIG, dst)
    yaml = dst / "config.yaml"
    src_dir = layout.CONFIG
    repo_build = (layout.REPO / "build").resolve()

    def repath(m):
        target = (src_dir / m.group(2)).resolve()
        if target == repo_build or repo_build in target.parents:
            target = build_root / target.relative_to(repo_build)
        return f"{m.group(1)}{target}"

    text = re.sub(r"(?m)^(\s*(?:rom_config|build_path|delinks_path|object):\s*)(\S+)$",
                  repath, yaml.read_text(encoding="utf-8"))
    yaml.write_text(text, encoding="utf-8")
    return yaml
