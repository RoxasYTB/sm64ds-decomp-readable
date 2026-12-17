# Naming briefs (phase 2)

Ten briefs, one agent each, all at the same time. Each file is self-contained: hand it
to an agent as is.

| brief | scope |
|---|---|
| [N1](N1.md) | ov007, the `dScDSMT_c` scene: `src/unnamed/ov007/` -> `src/game/dsmt/` |
| [N2](N2.md) | the player: `src/game/player/`, `daPly_c`, ov002 gap data |
| [N3](N3.md) | actors that are not `d_a_obj_*` |
| [N4](N4.md) | object actors `d_a_obj_*` |
| [N5](N5.md) | stages, scenes, file system: ov000, ov003, the stage overlays |
| [N6](N6.md) | UI: menus and HUD, ov001 |
| [N7](N7.md) | minigames, ov004-ov006 |
| [N8](N8.md) | game engine and actor runtime |
| [N9](N9.md) | NitroSDK and libraries, itcm/dtcm |
| [N10](N10.md) | main-module game code: `src/` root, `src/unnamed/arm9/` -> `src/system/`, main gap data |

Who owns what is computed, not written down: `tools/readable/owners.py` (rules by path,
symbols by the delinks range that holds their address, gap symbols by module, headers
by the file that defines their class's methods). `owners.py --check` prints the split.

## Integration (one person or agent, serially)

For each finished branch `names/Nk`, in any order:

```
git merge -S --no-ff names/Nk
# a conflict in file F: keep the side of F's owner (owners.py --which F; hand-written
# comments only exist there), then replay every ledger on F. Replaying is idempotent:
# a rename already applied finds no old name left.
git checkout --theirs F     # or --ours, whichever side is F's owner
for l in symbols/renames/*.tsv; do tools/readable/rename.py --replay "$l" --files F; done
git add F
cut -f4 symbols/renames/*.tsv | sort | uniq -d                     # two briefs, one name? must be empty
~/Projets/sm64ds-video-next/tools/slot.sh ./build.sh matching      # full gate, must PASS
git ls-files | grep -iE '\.nds|extracted|build/'                   # must print nothing
git push origin main                                               # private repo only
```

Then the other worktrees merge main back before their next batch
(`git merge main`, then `build.sh check`).

`docs/briefs/handoff/Nk.tsv` collects what a brief wanted renamed or moved outside its
share; the integrator applies those rows (without `--owner`) once the owner is done.
