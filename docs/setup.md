# Setup

Nothing below is in git: the ROM, the BIOS and the compilers are yours to bring.

| what | where | used for |
|---|---|---|
| the European ROM, SHA-1 `1367529f2cb23e76ef295cb1727333ae8f0a6cd7` | repo root, `Super Mario 64 DS (Europe) (En,Fr,De,Es,It).nds` | extraction, and the bytes `trim` checks every object against |
| `mwccarm.exe` 2.0 build 56 (CodeWarrior for NITRO, 2004) | `tools/mwccarm/2004/b56/` | every source file |
| `mwldarm.exe` from CodeWarrior 1.2 SP2 patch 3, with its DLLs | `tools/mwccarm/1.2/sp2p3/` | the link |
| dsd 0.11.0, Linux build, named `dsd.exe` | `tools/bin/` | delink, linker script, ROM extract and build |
| Wine | `SM64DS_WINE` in `local.env`, or on `PATH` | running the two CodeWarrior tools |
| your ARM7 BIOS dump | `SM64DS_ARM7_BIOS` in `local.env` | the secure-area CRC of the built cartridge |
| Python 3 with `tools/python-packages.txt` | | the build |
| `tools/python-packages-style.txt` (clang-format) | `CLANG_FORMAT`, or on `PATH` | `tools/readable/format.py` only |

The compiler has to be build 56 and has to run under Wine: other builds, and
other ways of running it, change the code of some functions. Build 56 is the
one that keeps the address of a member it reads, modifies and writes back in a
register of its own, which is what the game's code does.

```sh
tools/bin/dsd.exe rom extract -r "Super Mario 64 DS (Europe) (En,Fr,De,Es,It).nds" -o extracted/dsd
cp local.env.example local.env
./build.sh matching
```

The first build compiles all 1,142 units, about four minutes; after that only
what a change touches is compiled again (`build/cc-cache`).
