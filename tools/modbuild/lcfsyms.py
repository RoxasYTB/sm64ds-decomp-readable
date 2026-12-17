"""The link symbols the boot code reads the static layout through (PLAN.md phase 4).

NitroSDK's own lcf template defines these; `dsd lcf` does not, so the build adds them
to build/arm9.lcf right before the link, in both targets:

  SDK_MAIN_ARENA_LO             where the main arena starts: past main and past every
                                overlay (OS_GetInitArenaLo, FS_LoadOverlay's ceiling).
                                An empty output section in a region placed AFTER()
                                main and all overlays, as in NitroSDK's ARENA_MAIN.
  SDK_SECTION_ARENA_ITCM_START  the end of the ITCM autoload (OS_GetInitArenaLo)
  SDK_SECTION_ARENA_DTCM_START  the end of the DTCM autoload (OS_GetInitArena*,
                                OS_InitThread)

In `matching` they come out at their retail values (0x0214eaa0, 0x01ffdf40,
0x023c0020), so no byte changes; in `mod` they follow the layout.
"""
import re

ARENA_REGION = "ARENA_MAIN"


def add(text):
    if "SDK_MAIN_ARENA_LO" in text:
        return text
    regions = re.findall(r"^    (OV\d{3}) : ORIGIN = ", text, re.M)
    last = re.findall(r"^    OV\d{3} : ORIGIN = .*\n", text, re.M)[-1]
    region = f"    {ARENA_REGION} : ORIGIN = AFTER(ARM9, {', '.join(regions)}) > build/arena_main.bin\n"
    text = text.replace(last, last + region, 1)

    def after(marker, line):
        nonlocal text
        pat = f"        {marker} = .;\n"
        if text.count(pat) != 1:
            raise ValueError(f"lcfsyms: {marker} found {text.count(pat)} time(s)")
        text = text.replace(pat, pat + f"        {line}\n", 1)
    after("ITCM_BSS_END", "SDK_SECTION_ARENA_ITCM_START = .;")
    after("DTCM_BSS_END", "SDK_SECTION_ARENA_DTCM_START = .;")
    i = text.rindex("\n}")
    text = (text[:i] + f"\n    .arena.MAIN : {{\n        . = ALIGN(32);\n        SDK_MAIN_ARENA_LO = .;\n"
            f"    }} > {ARENA_REGION}\n" + text[i:])
    return text


def apply(path):
    import pathlib
    p = pathlib.Path(path)
    p.write_text(add(p.read_text(encoding="utf-8")), encoding="utf-8")
