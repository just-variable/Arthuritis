# Breakable things (2,102)

Read from the game code (hits 5C0B60, 5C25E0, 5C2680, commands 5BF0C0, loading 5BF770) and all 211 things in the 12 levels that have them, 2026-12-30.

## How they work

- Each one has **strength points**. A hit takes some away. At 0 it breaks.
- **Which heroes can hit it** is one mask for normal hits and one for strong hits: 1, 2 and 4 are the three heroes, 7 is all of them, 0 is nobody.
- 120 of the 211 have 0 in both: heroes cannot break those, only triggers can. The secret passages are like that.
- Example: the two dummies of level 1 have strength 6, all heroes, normal hits only, 1 point each hit.
- When it breaks, the whole model goes, the broken model comes (19 have one), and its ground switches off.
- It has a box in which hits count. The game puts it at the place of the model, moved by an offset.
- State 0/78 is "not broken", 0/79 "broken", 0/80 the points that are left.

## Fields (names in the editor's code)

| Field | Meaning | Basis |
|---|---|---|
| `ckhczUnk0` | sounds | confirmed |
| `ckhczUnk1`, `ckhczGroundList1` | ground while it is whole | confirmed |
| `ckhczUnk20`, `ckhczGroundList2` | ground when it is broken | confirmed |
| `ckhczUnk2`, `ckhczUnk3` | whole model, broken model | confirmed |
| `ckhczUnk4` | the box for hits (11,18) | confirmed |
| `ogProjectileAcc` | flying pieces (12,120) | confirmed |
| `ckhczUnk9`, `ckhczUnk10` | half size of the box, offset of the box | confirmed |
| `ckhczUnk11` | number of a map for finding ways, 65535 is none. The game updates that map when it breaks | probable |
| `ckhczUnk12` | event: it breaks | confirmed |
| `ckhczUnk13` | event: it shakes. The game calls them "Zone Friable Cassé" and "Zone Friable Tremble" | confirmed |
| `ckhczUnk17` | flags. Bits 1, 2 and 80000, 100000 allow hits from things that are not heroes | partly |
| `ogMidUnk1` | flags. Bits 800 and 1000: it answers that it can be attacked | probable |
| `ckhczUnk18` | heroes who can break it with strong hits | probable (which hit is the strong one) |
| `ckhczUnk19` | heroes who can hit it with normal hits | probable |
| `ogUnk01` | strength points | confirmed |
| `ogUnk02` | points a normal hit takes, 1 in all | confirmed |
| `ogUnk03` | points a strong hit takes | confirmed |

It also has 14 to 36 collision pairs: with the heroes, and in some levels with enemies there. Shots of Betameche need a target list too: [projectile-targets.md](projectile-targets.md). All of them are in the group "Mécanismes", and every level has the shared part (6,3).

## In the editor

183 of 211 can be added. Not: 7 invisible ones, 2 with special effects, 15 with special models, 4 with a special place for the hero. In Details: can heroes break it, and after how many hits. Not tried in the game yet.
