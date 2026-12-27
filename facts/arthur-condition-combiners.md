# How trigger conditions are combined (12,139)

**Confirmed from all 2,922 objects in Arthur, 2026-12-27.** The first number matches the object names without exception:

| Value | Name in the game files | Meaning | Objects |
|---|---|---|---|
| 0, 1 | Tous (and) | All conditions must be true | 1,929 |
| 4, 5 | Au moins un (ior) | At least one | 988 |
| 8 | Un seul (xor) | Only one | 5 |

The editor uses the same list (value divided by 2): and, nand, ori, nori, xor. nand and nori are never used in Arthur's levels.

**Unknown:** what the lowest bit means (values 1 and 5, 50 objects).

Layout: see [class-12-139.md](class-12-139.md), found by Qwen in trial 2 and checked against the editor source.
