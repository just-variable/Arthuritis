# What the game files can tell us

Every open point that Arthur's PC files can help settle. "Expected" is what the source assumes, not a known fact.

**How each is answered**
- **F:** from the files alone, with a script
- **R:** needs the editor to load and save a level
- **P:** files narrow it down, but proof needs the running game

**Status:** open, passed (or answered), failed or partly. "Passed" marked with * is an inference: all levels open in editor v0.5, which stops on any failed check. See [arthur-editor-v0-5-works.md](arthur-editor-v0-5-works.md).

## A. Can we read the files at all?

| Id | Question | Expected by the source | How | Status |
|---|---|---|---|---|
| A1 | Which files exist, by level and sector? | `GAME.KWN`, `LVLnnn/LVLnn.KWN`, `STRnn_nn.KWN`, language files | F | passed |
| A2 | Is each LVL class table readable, or protected as in XXL1 and XXL2? | Readable | F | passed |
| A3 | Do all stored offsets in GAME, LVL and STR lead exactly to the next item? | Yes | F | passed |
| A4 | Does the header size field match the real end of the class table? | Yes | F | passed |
| A5 | Are the 8 bytes after the class table always zero? | Unknown. The editor writes zero | F | passed |
| A6 | Is the game UUID in each LVL the same as in GAME? | Yes | F | passed |
| A7 | Is `lvlUnk2` equal to the total number of classes? | Yes. The editor writes that | F | passed |
| A8 | Is the game manager id 167? | The editor writes 167 | F | failed |
| A9 | Does each start id match the number of earlier objects? | Yes | F | passed |
| A10 | Do name tables have the four zeros and the final `0xFFFFFFFF`? | Yes | F | passed |

## B. What is in the files?

| Id | Question | Expected by the source | How | Status |
|---|---|---|---|---|
| B1 | Which classes have objects, in which levels, and how many? | Unknown | F | passed |
| B2 | Which of those are not registered for Arthur? | Unknown | F | passed |
| B3 | Which registered classes keep a raw tail, and how large is it? | Many Olympic Games hooks and group (4, 94) | F | passed |
| B4 | Which registered classes never appear? They can be ignored | Unknown | F | passed |
| B5 | Which globals are in GAME, and do any of the six unsafe classes appear? | Unknown | F | passed |
| B6 | Which globals have level-specific data, and how long is it? | Unknown | F | passed |
| B7 | Which level classes use UUIDs (`globByte`)? | Unknown | F | passed |
| B8 | What is each class's instantiation type? | Unknown | F | passed |
| B9 | How many logic classes are there? Fewer than 234 makes "New camera" unsafe | Unknown | F | passed |
| B10 | What object names exist, by class? They may reveal the purpose of unknown classes | Unknown | F | passed |
| B11 | Are `CKCameraFogDatas`, `CKCameraQuakeDatas`, effect data or other commented-out classes present? | Unknown | F | passed |
| B12 | Are there unregistered cinematic blocks? They would break the Cinematics window | None | F | passed |

## C. Are the layouts right?

Main test: read an object with the source layout. It must use **exactly** the stored number of bytes, for every object of that class. A match supports a layout but does not prove what fields mean.

| Id | Question | Expected by the source | How | Status |
|---|---|---|---|---|
| C1 | For each registered class with a full layout, do all objects use exactly their stored size? | Yes | F | passed* |
| C2 | Fog box node: are the fields marked "TODO: arthur?" right? (`CoreClasses/CKNode.cpp:474, 506, 517`) | Present, except the coordinate list at 474 | F | open |
| C3 | Geometry: does flag `0x4000` mean "no model follows"? (`CoreClasses/CKGeometry.cpp:67`) | Yes | F | open |
| C4 | Trigger: is the last byte always 1? | Yes | F | passed* |
| C5 | Group: is `x2ref` always null? (`CoreClasses/CKGroup.cpp:25-27`) | Yes | F | passed* |
| C6 | Mesh kluster: is `unk2` always 0? (`CoreClasses/CKLogic.cpp:158-159`) | Yes | F | passed* |
| C7 | Ground: does the stored size match the calculated size? | Yes | F | passed* |
| C8 | Animation dictionary: is the index count equal to animations times sets? | Yes | F | passed* |
| C9 | Zone node: do counts A and B split into two kinds of shape? | Two counts | F | open |
| C10 | Sound manager fields marked "??" (`CoreClasses/CKManager.cpp:81-94`): do the values look sensible? | Unsure | F | open |
| C11 | Fight zone: are its three event fields valid event lists? (`GameClasses/CKGameX2.cpp:1757-1760`) | Likely | F | open |
| C12 | Classes with no Arthur case in the source, such as effect data: do their sizes match the older layout? | Unsure | F | passed |
| C13 | Material: do all extension types belong to the known set? | Yes | F | passed* |
| C14 | Bonus pool: are `unk3` and `unk4` always null, and is the float -1? (`CoreClasses/CKGroup.h:215-217`) | Yes | F | open |

## D. Do references point to the right things?

| Id | Question | Expected by the source | How | Status |
|---|---|---|---|---|
| D1 | Does every known reference lead to an object that exists, of the expected class? | Yes | F | open |
| D2 | Which u32 values in raw bytes look like valid object ids? | Unknown | F | passed |
| D3 | For each unbound reference in [risk-unbound-references.md](risk-unbound-references.md), which sector makes it valid? | Unknown | F | passed |
| D4 | Is a hook's sector always `x2Sector - 1`? | Yes | F | passed |
| D5 | Is a trigger's sector always `activeSector - 1`? | Yes | F | open |
| D6 | Which group has no parent and holds the hook groups? | Unknown class | F | passed |
| D7 | Do enemy group `branches` match one entry per sector plus the common level? | Yes | F | open |
| D8 | Do any grounds belong to several sectors? This decides whether the `CDynamicGround` bug matters | Unknown | F | open |

## E. What do unknown values mean?

| Id | Question | How | Status |
|---|---|---|---|
| E1 | What structure does the raw tail of group (4, 94) have? | F | passed |
| E2 | What structure do raw hook tails have, starting with the most common hook? | F | passed |
| E3 | How do the quadtree references and integers relate to node bounds? | F | open |
| E4 | Which pathfinding cell values occur, and where? | P | open |
| E5 | What are the two extra integers per animation? Compare with length and key count | P | open |
| E6 | What class are dictionary wave objects, and do they hold a rate or duration? | F | open |
| E7 | What are the squad fields `ogThings`, `ogBytes` and `ogVeryUnk`? Compare with phase and pool counts | P | partly |
| E8 | What are the pairs in `CKFlaggedPath`? Compare with point count | P | open |
| E9 | What do `arcsUnk1a`, `arthurOnlyByte`, `ogUnkObj` and `ogLastByte` hold? List all values and counts | P | open |
| E10 | What is in the end of particle geometry? Compare with XXL2's layout | F | open |
| E11 | Which event ids are used, on which target classes? | P | partly |
| E12 | Which beacon handler ids exist, and which are not named yet? | F | passed |
| E13 | What are the "remainder" values in `CKArGameState`? | P | open |

## F. Other files

| Id | Question | How | Status |
|---|---|---|---|
| F1 | Do language files match the Arthur layout, including the extra index and the zero u16? | F | open |
| F2 | Do the music values lead to files that exist, and is folder always index / 10? | F | partly |
| F3 | Do sound entries use PCM? Import and export work only then | F | open |
| F4 | Are textures and models in the RenderWare version the editor expects? | F | open |

## G. Does the editor itself work?

| Id | Question | How | Status |
|---|---|---|---|
| G1 | Does each level open without stopping? | R | passed* |
| G2 | After a save with no edits, which bytes differ in LVL and STR, and in which objects? | R | passed |
| G3 | After adding one object, do any raw or unbound ids go stale? | R | open |
| G4 | Which windows open, show correct data and keep an edit after reload? | R | open |
| G5 | Does the game run a level saved with no edits? | P | passed |
| G6 | Do the Test button addresses match the disc version? | P | passed |

Updated 2026-12-27: C12, D2, E1 and E2 by the complete layouts, D3 in [rules-adding-removing-objects.md](rules-adding-removing-objects.md), E7 and E11 in [arthur-trigger-actions.md](arthur-trigger-actions.md), E12 in [world-beacons.md](world-beacons.md), G6 in [levels-how-the-game-picks-one.md](levels-how-the-game-picks-one.md). G5: levels with edits run in the game.

Answers: [test-save-without-edits.md](test-save-without-edits.md), [arthur-class-inventory.md](arthur-class-inventory.md), [arthur-game-kwn-contents.md](arthur-game-kwn-contents.md).

**Expected harmless differences for G2:** `lvlUnk2`, the 8 bytes after the class table, trigger totals, and the last pathfinding byte of odd-sized grids. The real differences are in [test-save-without-edits.md](test-save-without-edits.md).

---
Basis: source at commit `d606cfc` and checks of this PC. Labels are explained in [README.md](README.md).
