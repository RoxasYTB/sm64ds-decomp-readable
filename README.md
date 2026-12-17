# Super Mario 64 DS, readable decompilation

A readable fork of the Super Mario 64 DS decompilation: real names instead of
`func_0x0201xxxx`, typed structs instead of `unk_` offsets, addresses resolved
by the linker instead of written in the source.

Based on [tangosdev/sm64ds-decomp](https://github.com/tangosdev/sm64ds-decomp)
@ `d26f276` (MIT). See [NOTICE.md](NOTICE.md) and [CREDITS.md](CREDITS.md).

## Two targets, one source tree

| Target | What it is | Check |
|---|---|---|
| `matching` | the European ROM, byte for byte | SHA-1 of the built `.nds` = retail |
| `mod` | relocatable link, Thumb for cold code, link-time addresses | boots and plays (planned, see [PLAN.md](PLAN.md)) |

Every rename has to keep `matching` byte-identical.

## Build (matching)

You need, none of it in git:

- your own EU dump at the repo root, `Super Mario 64 DS (Europe) (En,Fr,De,Es,It).nds`
  (SHA-1 `1367529f2cb23e76ef295cb1727333ae8f0a6cd7`);
- the toolchain in `tools/mwccarm/` and `tools/bin/` (dsd 0.11.0), see [notes/setup-mwccarm.md](notes/setup-mwccarm.md);
- Wine (the compiler must run under Wine: wibo changes some `switch` codegen);
- your own ARM7 BIOS dump, for the cartridge's secure-area CRC.

```sh
python tools/unpack.py "Super Mario 64 DS (Europe) (En,Fr,De,Es,It).nds"
tools/bin/dsd.exe rom extract -r "Super Mario 64 DS (Europe) (En,Fr,De,Es,It).nds" -o extracted/dsd
cp local.env.example local.env      # Wine, Python, ARM7 BIOS paths (git-ignored)
./build.sh matching                 # full gate, ~20 min cold
# ... SHA-1 1367529f2cb23e76ef295cb1727333ae8f0a6cd7 PASS (retail EU)
./build.sh check                    # incremental, for renames and moves
```

## Renaming

`tools/readable/rename.py` renames a symbol by module and address everywhere it is
spelled (symbols, config, sources, C++ mangling), moves files, and keeps a ledger of
every rename with its evidence. `tools/readable/owners.py` splits the tree between the
naming briefs in [docs/briefs/](docs/briefs/). The plan is in [PLAN.md](PLAN.md).

No ROM and no Nintendo assets are in this repository.
