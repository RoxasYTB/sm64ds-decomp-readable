# Notice

This repository is based on **tangosdev/sm64ds-decomp** at commit
`d26f276caeaccad3985a2b30b7bfa8ca252616db` (short `d26f276`),
https://github.com/tangosdev/sm64ds-decomp, released under the MIT License
(see [LICENSE](LICENSE), copyright (c) 2026 Tango). The people who did that work
are listed in [CREDITS.md](CREDITS.md), kept unchanged.

What this fork adds: readability work (names, types, structs, enums, comments,
link-time addresses instead of raw RAM addresses) and a second build target for
modders. Changes are made on top of the upstream files; the upstream README,
AGENTS.md, MERGE.md and GitHub workflows are kept for reference under
[notes/upstream/](notes/upstream/). They describe the upstream project's own
process and do not apply here.

No ROM and no Nintendo assets are in this repository. The game is read from a
cartridge dump you supply, which stays on your machine and is git-ignored.
This project is not affiliated with or endorsed by Nintendo.
