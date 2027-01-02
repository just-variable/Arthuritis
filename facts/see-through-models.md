# How the game knows that a model is see-through

Found 2027-01-02, because painted hills had soft borders in the editor, but hard ones in the game.

**The alpha of the corners alone does nothing.** The model (0,10) must also say it in its `flags`. About 700 see-through models in 13 levels were compared: all of them have 1000, floors as well as separate things.

| Bits of `flags` | Meaning | Basis |
|---|---|---|
| 1000 | see-through: uses the alpha of the corners | all see-through models of the game have it |
| 1F (lowest five bits) | the list in which it is drawn. 5: solid, 8: see-through without writing depth, C: see-through | code and data |
| 2000 | sorted by a fixed number, not by distance | code |
| E00000 | this number, 0 to 7. The highest is drawn first. The game uses 4, 2 and 1 | code |

Typical values:

| Value | Used for |
|---|---|
| 00100005 | solid floors and walls |
| **00903108** | the normal layer on a floor: moss, earth, paths. Mostly 0 to 3 cm above the ground |
| 00503108, 00303108 | more layers above that one |
| 0010110C | other see-through things, such as shadows. Sorted by distance |

- Inside a list, models with the same number stay in the order in which they came.
- Code in the game: 436C60 makes the number for sorting, 422C32 sorts it into the list, 436C13 chooses the list.

**In the editor:** `markLayers` in `Terrain.cpp`. Up to three layers get 4, 2 and 1, more get 7, 6, 5 and so on. Hills that were saved without this are repaired when the level is opened. Confirmed in the game with a hill of 8 layers.
