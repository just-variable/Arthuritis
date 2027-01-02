# Decorations and plank paths: how they work, and how to add them

Found and built 2027-01-02, asked for by the user. Example: level 1, sector 2, the posts and the planks on them. Checked in levels 1 to 10, 12 and 13. Level 14 (the race) was left out.

**In short: everything you see is only a model. What the heroes stand on is always a separate, invisible floor.**

**The plank path of level 1**
- The planks are not objects. They are part of one big model, `S02_Zone_02_l01_...` (11,34, CZoneNode), together with houses, mushrooms, pots and stones of that part of the sector. In this model there are 88 loose pieces with the wood texture `bois_planchesfibres`. They form four platforms.
- So a single plank in there cannot be selected or moved.
- The posts are objects: small scenery (11,35), `kit_poto_h01`, `kit_poto_x01` and `kit_poto_xseul01`. They carry nothing, they are just put below the planks.
- The heroes walk on `Ground statique_015`, an invisible floor (12,18) as high as the top of the planks.

**CZoneNode (11,34)**
- A sector has a few of them, each with a big model of one area. The small scenery of that area hangs below it in the tree. **Inference:** the game uses them to hide areas that are not in view.

**Ready-made planks.** Levels 2, 3, 5 and 9 also build paths from single pieces (`kit_ponton_droit01` more than 1,000 times in level 3). Their floors:
- One smooth floor over many pieces, mostly 0.1 m above the middle of the model. Gaps between planks do not matter.
- Stairs (`kit_escalier_bois01`) have a smooth ramp: 0.38, 0.89 and 1.38 m at the front, in the middle and at the back.
- Often there is a second floor about 0.5 m below, with the second flag 9 instead of 1. **Unknown** what it is for.
- At the edges: partly walls that go up, so that nobody falls down, partly nothing.

**What is solid in the game?** Nothing by itself. Large things (houses, spikes, wells) mostly have invisible walls around them, made by the level designers. Small plants and moss have none of their own.

**In the editor** (Add window)
- 118 new kinds in 10 groups: planks and stairs, posts, village things, lamps and lights, totems and stones, flowers and plants, grass, mushrooms and moss, roots and vines, metal and small finds. With the [fences](fences-and-barriers.md) 125.
- **Planks, stairs and metal plates** get their own invisible floor, which moves and turns with them. Heroes can also walk below. "Go on with the same" in the Details window adds the next piece exactly at the end, with stairs going up.
- **Everything else** is only a model. "Nobody can walk through it" in the Details window gives it an invisible wall like a fence. Houses, wells, heaps of stones, spike fields, pumpkins and walnuts have it from the start.
- Planks stick to the floor only from close by (0.6 m), so that they can stay up in the air.
- Edges of planks have no walls: heroes can fall down.
- Textures that the sector does not have are brought along.

**Good to know**
- The posts (H) are 5.5 m high: planks at that height fit on them. Posts can also be pushed into the floor (hold Alt).
- The game takes the [first floor that fits](which-ground-the-game-picks.md), so saving puts the floors of planks before the lower ones. In sectors of the game all other floors keep their order.
- Some grass of level 8 has small particles and waves that are joined with that level. The particles are left out, and the blade of grass (`kit_brin_herbe01`) cannot be added.
- Left out: simple models for far away, moving climbing platforms, parts of the loading tunnels and the race.

**How it is stored:** node (11,3) `new_planks_01` with the floor `new_planks_01_floor`, or `new_scenery_01`, if solid with `new_scenery_01_wall`.

**Checked on copies:** all 125 kinds added, turned, saved, loaded and removed without leftovers, all textures there. With the rule of the game, a hero walks up three stairs and over the planks without a gap. 13 levels stay the same when nothing is changed.

**Not tested yet:** everything in the game. If friends and enemies follow onto planks: they use the [walking maps](walking-maps.md), and planks in the air are not on them. Adding planks while two people edit together was not tried on its own.

**Code:** `arthuritis/app/Fences.cpp` (the list, floors, walls), `copyScenery` in `AddThings.cpp`, `orderGrounds` in `Terrain.cpp`.
