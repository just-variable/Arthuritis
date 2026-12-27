# Class (2,51): Rescue zone for Mul-Muls

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 52 of 52 objects pass. COMPLETE LAYOUT.
- The files name it "Zone mulmul", with a number in brackets that looks like a count.
- Holds a position, three sizes, the group "Cage Mul-Mul" (4,10), a place record (12,114) (null in 5 of 52), a main path (12,23), a component (6,17), events, and a list of 1 to 5 paths (12,23), each with a number.
- **Hidden id:** right after the sizes there are 16 raw bytes. In 50 of 52 zones they are the UUID of an object of class (12,115) in GAME.KWN, for example "Zone mulmul L13_Entree_de_Necropolis (20)". They are not marked as a reference, so a search for references misses them.
- All 52 ids are different. The two zones without a match are "Zone MulMul non sauvegardée" (level 2) and "L03S08_Zone_MulMul" (level 3).
- The UUIDs also occur in the save-state objects (12,32) and in (12,114).

**Inference**
- The (12,115) object stores the saved progress of the zone. A copied zone would share that progress, so a new zone probably needs its own (12,115) object, or an id without a match, like the "not saved" zone.
- The three sizes are the size or half size of a box.

**Unknown**
- The number next to each path (0 to 397).
- Whether the bracket number is the number of Mul-Muls.

Layout: `arthur-research/layouts/2_51.txt`
