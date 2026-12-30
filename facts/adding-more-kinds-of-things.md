# Adding more kinds of things: how much work

Looked up 2026-12-29, for the user's question. Nothing here was tried in the game.

- **Confirmed (12 original levels counted):** 69 kinds of things (category 2), 4,318 in total. For 63 kinds there is a layout in `arthur-research/layouts`, tested on the files. Plates and gates are among the few the editor already knew itself.
- So not every kind has to be studied first. But copying does not work without any preparation: each kind has links that must point to the copy, a group it belongs to, and sometimes entries in other lists.
- The Add window copies only plates and gates today, and only from the same level.

**Update, same day:** ledges, brambles, eggs and snails [can be added now](adding-ledges-and-markers.md). Brambles are the "crumbling platforms (2,85)" below. They and the snails are placed by markers, not copied.

**Inference, by what they are connected to**

| Effort | Kinds |
|---|---|
| Smaller | bonuses (2,114), swing bars (2,29), tongues (2,69), trapeze vines (2,38), crumbling platforms and ledges (2,85), (2,86), obstacles and push blocks (2,33), (2,12) |
| Medium | light rays, mirrors and receptacles (2,3), (2,4), (2,5), (2,8), block lifts (2,15), (2,16), drawer bridges (2,45) |
| Large | enemies (2,25) with their squads and fight zones |
| Risky | save points (2,24), Mul-Muls (2,46), letters (2,55): tied to `GAME.KWN` or saved games |

**Terrain:** floors, walls and a visible floor were already made by script, see [adding a sector](adding-a-sector.md). Missing is the editing with the mouse. Still open: what the flags of the grounds mean (sound of steps, slippery, deadly), and the light of new models.
