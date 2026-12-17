"""The two ROM-container facts `dsd rom config` / `dsd rom build` drop, restored so the
built .nds is byte-identical to the retail EU cartridge (not only its modules).

1. Overlay "signed" flags. `dsd rom config` writes `signed: false` for every overlay;
   the retail overlay table has bit 1 of each entry's flag byte set (the SDK's
   overlay-digest flag, checked against SDK_OVERLAY_DIGEST). The extraction records
   the real value (extracted/dsd/arm9_overlays/overlays.yaml): copied back per id.
2. The secure-area CRC (header 0x6c) is a CRC of the *encrypted* secure area, so dsd
   needs the ARM7 BIOS to compute it. Point SM64DS_ARM7_BIOS at your own dump
   (biosnds7.rom / bios7.bin, 16 KiB); without it header 0x6c (and the header CRC
   at 0x15e) stay 0 and the SHA-1 cannot match.

Neither writes ROM bytes into the build: both are packaging settings the build
already knows (the extraction) or a user-supplied key file.
"""
import os
import pathlib
import re

REPO = pathlib.Path(__file__).resolve().parents[2]
EXTRACTED_OVERLAYS = REPO / "extracted" / "dsd" / "arm9_overlays" / "overlays.yaml"


def _signed_by_id(text):
    out, cur = {}, None
    for line in text.splitlines():
        m = re.match(r"^\s*-\s*id:\s*(\d+)\s*$", line)
        if m:
            cur = int(m[1])
            continue
        m = re.match(r"^\s*signed:\s*(true|false)\s*$", line)
        if m and cur is not None:
            out[cur] = m[1]
    return out


def restore_overlay_signing(build_dir):
    """Patch <build_dir>/arm9_overlays.yaml in place. Returns how many flags changed."""
    target = pathlib.Path(build_dir) / "arm9_overlays.yaml"
    if not target.is_file() or not EXTRACTED_OVERLAYS.is_file():
        return 0
    want = _signed_by_id(EXTRACTED_OVERLAYS.read_text(encoding="utf-8"))
    lines = target.read_text(encoding="utf-8").splitlines(keepends=True)
    cur, changed = None, 0
    for i, line in enumerate(lines):
        m = re.match(r"^\s*-\s*id:\s*(\d+)\s*$", line)
        if m:
            cur = int(m[1])
            continue
        m = re.match(r"^(\s*signed:\s*)(true|false)(\s*)$", line)
        if m and cur in want and m[2] != want[cur]:
            lines[i] = f"{m[1]}{want[cur]}{m[3]}"
            changed += 1
    if changed:
        target.write_text("".join(lines), encoding="utf-8")
    return changed


def bios_args():
    """['--arm7-bios', path] when SM64DS_ARM7_BIOS names a file, else []."""
    p = os.environ.get("SM64DS_ARM7_BIOS", "")
    return ["--arm7-bios", p] if p and pathlib.Path(p).is_file() else []
