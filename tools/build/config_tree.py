"""A copy of config/arm9 and a dsd project file whose build paths point somewhere
else (the mod build packages its own modules from build/mod/ without touching build/)."""
import pathlib
import shutil

import layout


def copy_for(out_root, build_root):
    out_root, build_root = pathlib.Path(out_root), pathlib.Path(build_root).resolve()
    dst = out_root / "arm9"
    if out_root.exists():
        shutil.rmtree(out_root)
    shutil.copytree(layout.CONFIG, dst)
    import dsd_config
    return dsd_config.write(out_root / "config.yaml", dst, build_root)
