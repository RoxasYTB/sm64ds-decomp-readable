#!/usr/bin/env python3
"""sound_names.py: include/sound_data.h, the sound names of sound_data.sdat.

    python3 tools/readable/sound_names.py [--sdat extracted/dsd/files/data/sound_data.sdat]

The game's sound archive keeps its SYMB block: the name NitroComposer gave every
sequence, sequence archive, sound effect, bank, wave archive, player and group.
This writes them as the #defines NitroComposer's generated header would hold, so
the code can say NCS_SE_SYS_CURSOR where it passed 0 to sound_play_bank2_2_d.

Only names are written, never sound data. Entries without a name (a null symbol
offset) are left out. A sound effect's value is its index in its sequence
archive; the archive is the NCS_SEQARC_* number the play functions take (or the
one their name says: play_bank0 is the player archive, Bank1 the voices, Bank2
the system sounds, Bank3 the scene sounds).
"""
import argparse
import pathlib
import struct

REPO = pathlib.Path(__file__).resolve().parents[2]
DEFAULT_SDAT = REPO / "extracted" / "dsd" / "files" / "data" / "sound_data.sdat"
OUT = REPO / "include" / "audio" / "sound_ids.h"
KINDS = ("SEQ", "SEQARC", "BANK", "WAVEARC", "PLAYER", "GROUP", "PLAYER2", "STRM")


def read_symbols(sdat):
    data = sdat.read_bytes()
    if data[:4] != b"SDAT":
        raise SystemExit(f"{sdat}: not an SDAT")
    off, size = struct.unpack_from("<II", data, 0x10)
    symb = data[off:off + size]
    if symb[:4] != b"SYMB":
        raise SystemExit(f"{sdat}: no SYMB block")

    def name(p):
        return symb[p:symb.index(b"\0", p)].decode("ascii") if p else None

    tables = dict(zip(KINDS, struct.unpack_from("<8I", symb, 8)))
    out = {}
    for kind, base in tables.items():
        count = struct.unpack_from("<I", symb, base)[0]
        rows = []
        for i in range(count):
            if kind == "SEQARC":
                p, sub = struct.unpack_from("<II", symb, base + 4 + 8 * i)
                n = struct.unpack_from("<I", symb, sub)[0] if sub else 0
                ses = [(j, name(struct.unpack_from("<I", symb, sub + 4 + 4 * j)[0])) for j in range(n)]
                rows.append((i, name(p), ses))
            else:
                rows.append((i, name(struct.unpack_from("<I", symb, base + 4 + 4 * i)[0])))
        out[kind] = rows
    return out


def render(sym):
    lines = [
        "#ifndef SOUND_DATA_H",
        "#define SOUND_DATA_H",
        "",
        "/* The names in sound_data.sdat's symbol block, as NitroComposer's generated",
        " * header defines them. Written by tools/readable/sound_names.py from your own",
        " * ROM: do not edit by hand. A sound effect is an index in its sequence archive",
        " * (NCS_SEQARC_*); a sequence id is what the music functions take. */",
        "",
    ]

    def block(title, rows):
        rows = [(i, n) for i, n in rows if n]
        if not rows:
            return
        lines.append(f"/* {title} */")
        width = max(len(n) for _, n in rows) + 1
        for i, n in rows:
            lines.append(f"#define {n.ljust(width)}{i}")
        lines.append("")

    block("Sequences (music and jingles)", sym["SEQ"])
    block("Sequence archives", [(i, n) for i, n, _ in sym["SEQARC"]])
    for i, n, ses in sym["SEQARC"]:
        block(f"{n or f'archive {i}'}: its sound effects", ses)
    block("Banks", sym["BANK"])
    block("Wave archives", sym["WAVEARC"])
    block("Players", sym["PLAYER"])
    block("Groups", sym["GROUP"])
    block("Stream players", sym["PLAYER2"])
    block("Streams", sym["STRM"])
    lines.append("#endif /* SOUND_DATA_H */")
    return "\n".join(lines) + "\n"


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--sdat", type=pathlib.Path, default=DEFAULT_SDAT)
    ap.add_argument("--out", type=pathlib.Path, default=OUT)
    a = ap.parse_args()
    a.out.write_text(render(read_symbols(a.sdat)), encoding="utf-8", newline="\n")
    print(f"wrote {a.out}")


if __name__ == "__main__":
    main()
