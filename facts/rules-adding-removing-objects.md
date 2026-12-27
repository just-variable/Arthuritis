# Rules for adding and removing objects

The one place for every rule the editor must follow when objects are added, copied or removed. Phase 3 of the [roadmap](../ROADMAP.md) is built on it. Collected 2026-12-27 and checked on all 14 levels of the disc version, except where a rule says otherwise. **None of it was tried in the game yet.**

## In plain words

1. Every object has a number. Adding or removing one shifts the numbers of others, so **every link must be updated**.
2. Every object is listed somewhere. A new one must be **added to those lists**, a removed one taken out.
3. Beacons are found by an **address**, not by a number. Those addresses must be updated too.
4. A few things are tied to saved games in `GAME.KWN`. Those **cannot simply be copied**.

## 1. Numbers and links

- Id = category + class + position in the list. Level objects come first, then the sectors in order.
- **34 types start counting again in every sector.** The same id can mean a different object there, so the sector must be known: (9,2), (10,1-3), (11,2) (11,3) (11,4) (11,8) (11,9) (11,11) (11,19) (11,21) (11,26) (11,27) (11,32) (11,33) (11,34) (11,35), (12,18) (12,66) (12,73) (12,175), (13,13) (13,14) (13,15) (13,19) (13,20) (13,23) (13,45) (13,49) (13,51) (13,53) (13,56) (13,109). For all other types the id alone is enough.
- An id that exists in the level file always means that object, whatever the sector.
- At most 32,768 objects per type (15 bits).

### Which sector a link belongs to

| Link | Sector | Checked |
|---|---|---|
| Hook | `x2Sector - 1` | editor source |
| Trigger action | `activeSector - 1` of its domain | editor source |
| Detected movable | `dtmovSectorIndex - 1` | editor source |
| Animation sector list, enemy group branches | position in the list - 1 | editor source |
| Enemy look (6,14) to model (11,21) | position in the enemy's look list - 1 | 561 of 561 |
| Push stack group (4,9) | number in its name - 1 | 19 of 19 |
| Light set (13,37) to node | its own `ogSector - 1` | 12 of 12 |
| Animation list of cutscene data (12,42) | none needed, ids are unique | 591 of 591 |
| Sound list of a cutscene (12,37) | none needed, ids are unique | 403 of 403 |
| Cutscene blocks: camera (8,23), attach (8,9) three links, particles (8,12) | sector of the trigger domain that starts the scene. Otherwise the sector file its animation list is in. Otherwise the number in the scene's name - 1 | 100 links need a sector. Trigger: fits 98, no trigger for 2. One of these 2 has an animation list, the other needs the name |

- -1 is the level file.
- For the cutscene links "fits" means that the object exists in that sector. In 19 cases only one sector is possible at all. The rule never pointed to a missing object.
- Six scenes are started from more than one sector. None of the 100 links failed because of that.
- **The editor does not update the last four rows yet**, see [risk-unbound-references.md](risk-unbound-references.md).

### Links the editor cannot see yet

- 202 types are not, or not fully, known to the editor. It keeps them as raw bytes and does not update links in them. **170 of them contain links (42,976 objects).** All have a layout in `arthur-research/layouts`, so the links can be found.
- The level data of the 8 types from `GAME.KWN` also contains links, see section 4.
- (13,27) Flash menus are the only type not fully decoded. Its last 4 bytes are a link to the sector.

## 2. Lists an object must be in

"Always" means every object of that type in all levels.

| Object | Must be in |
|---|---|
| Hook (all of category 2) | **exactly one chain**: the group points to its first hook, each hook to the next. 4,475 of 4,475. A chain can contain different types |
| Group (category 4) | exactly one bundle (12,3) and one place in the group tree (first child or next group). 435 of 435. Only the root group (4,1), one per level, is in neither |
| Trigger (12,142) | always one trigger domain (12,163) |
| Compared data (12,141) | always one comparison (12,140). Never share it between two |
| Detector event (12,160), music detector (12,189) | always one sector detector (12,157) |
| Dialogue (12,61) | always the dialogue service (1,10) |
| Counter, timer (12,136) (12,135) | always the counter service (1,17) |
| Music list (12,187) | always the music service (1,20) |
| Detected movable (12,161) | always the detect service (1,19) |
| Cutscene (12,37) | always the cinematic service (1,4) |
| Pathfinding node (12,16) | always the pathfinding service (1,6) |
| Projectile types (12,77) (12,80) (12,117) (12,164) | always the projectile service (1,13) |
| Effect nodes, such as (12,105) (12,145) (12,127) | always the effect service (1,14) |
| Sound (12,171) | always one sound list (9,4) |
| Grounds (12,18) (12,19) | always a mesh kluster (12,66) |
| Collision shapes | the collision service (1,2), for the types that collide. Always for (11,6) (11,15) (11,17), nearly always (11,18) (11,24), partly (11,14) |
| Spawn pool (13,47) | always the spawn manager (13,46) |
| Light set (13,37) | always the light manager (13,36) |
| Choreography (12,27), its keys (12,15) | always one squad (4,24), one choreography |
| Pools for beacon objects (4,15) to (4,20) | always the beacon service (1,11) |

- **Collision by hook type:** these hooks are always in the collision service: (2,4) (2,5) (2,8) (2,10) (2,15) (2,16) (2,25) (2,26) (2,28) (2,29) (2,32) (2,33) (2,38) (2,40) (2,53) (2,67) (2,70) (2,74) (2,75) (2,79) (2,85) (2,88) (2,91) (2,92) (2,102) (2,213).
- Apart from materials, mesh klusters, sector-level beacon klusters and objects tied to `GAME.KWN`, almost nothing is unlisted. For removing: an object can go only when nothing links to it any more, and that includes the raw types.
- For a type not in this table, run `python arthur-research/tools/rule_required_lists.py OUTPUT_FILE`.

## 3. Beacons

- **Address = four u16: sector, kluster, slot, position.** Sector 0 is the level file here. Unused is ff ff in all four.
- Kluster = position in the sector's kluster list. The slot says the kind of beacon.
- **Where addresses are stored.** All used ones point to an existing beacon of the right kind:

| Stored in | Points to | Used |
|---|---|---|
| Start point (12,35), first address | Simple (5) | 189 |
| Start point (12,35), three heroes | Marker (39) | 564 |
| Egg bag (12,272) | Eggbag (61) | 35 |
| Mul-mul zone (12,115), a list | type 44 | 405 |
| Start point (12,35) inside a level | Simple and Marker | 46 |

- No other type stores them. A search through the other non-graphic types found only chance hits.
- Adding a kluster at the **end** of a sector changes no address. Removing one, or a beacon in the middle of a slot, does.
- **The beacon service (1,11) counts along, per sector** (110 of 110 sectors): used slots, all slots, beacons x 8 (bytes), and saved bits = beacons x bits of that kind. The bit positions of the slots follow each other without gaps.

## 4. Objects tied to GAME.KWN

Each level stores its own data for these objects. The objects themselves are in `GAME.KWN`. All are fully decoded, layouts in `arthur-research/layouts/level-data`, test with `layout.py FILE --kind global`:

| Type | Level data | Passed |
|---|---|---|
| (12,26) Game step | list of objects it switches: link, kind, two values | 4,368 |
| (12,29) Game stage | links to game steps and start points, first cutscene (12,37) | 196 |
| (12,35) Start point | beacon address, HDR effect (12,60), event, three beacon addresses, short list | 2,688 |
| (12,114) Mul-mul place | three events, group (4,10) | 182 |
| (12,115) Mul-mul zone | list of beacon addresses | 700 |
| (12,118) Minimoy letter | the letter hook (2,55) | 392 |
| (12,272) Egg bag | beacon address | 490 |
| (12,321) Step | dialogue (12,61) | 2,016 |

- **Do not copy or add yet:** save point (2,24), Minimoy letter (2,55), egg bag, rescue zone (2,51), video, and anything in a game step. Each needs its own object in `GAME.KWN`, and [saving that file is not safe yet](risk-saving-game-kwn.md).
- A rescue zone holds the id of its (12,115) as 16 raw bytes without the usual mark. A copy would share the saved progress of the original.
- **New objects of (12,26) (12,32) (12,35) (12,114) get no UUID**, and saving would fail. See [risk-new-objects-in-uuid-classes.md](risk-new-objects-in-uuid-classes.md).
- Removing an object that a game step switches: also remove it from the step's list. Doors, breakable objects and many mechanisms are in such lists: 91 of 108 doors, 159 of 211 breakable objects.

## 5. Special rules per type

- **Door (2,101):** move its barrier (`ckhdGround`) together with the model. Tested: moving only the model leaves the barrier behind. See [test-move-and-number-in-game.md](test-move-and-number-in-game.md).
- **Linked beacon (2,64):** link both ways. The next one must link back.
- **Tracker manager (2,61):** a marker used in an action must also be in the list at the end.
- **Pool groups (4,10) (4,16) (4,17) (4,18) (4,20):** the first item is stored twice, once before the list.
- **Pressure stone (2,21):** at most one stone group (2,13).
- **Chains, such as (12,107) and (12,151):** each item points to the next, so repair the chain when one is removed.
- **Trigger:** ends with a byte that must be 1.

## What this means for "a new pressure plate opens a new door"

1. Copy the hook and put it into the chain of the same group.
2. Copy its own parts: model node, ground or barrier, sounds, event links. Shared parts, such as sound lists, stay shared.
3. Register the grounds in the mesh kluster and the shapes in the collision service, if the original is there.
4. Add a trigger with its own comparison and compared data to a domain.
5. Do not add the copy to a game step. **Inference:** the game then forgets its state after loading a saved game, but nothing breaks.
6. Update all links, including those in raw types.

## Unknown

- Whether the game has fixed limits on the number of objects.
- What the values in the lists of game steps mean.
- Whether saved games from before a change still work. The saved bits of beacons shift when beacons are added.

---
Basis: game files read with `arthur-research/tools/rule_*.py` (run from the project folder), editor source at commit `d606cfc`. Lists come from a search for ids, so a link found "always" is reliable, but the kind of list was not checked field by field.
