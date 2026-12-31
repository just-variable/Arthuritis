# How to add a fight: what it is made of

Read on 2026-12-30 from all 27 fight zones and 109 squads of the game. New complete layouts: `arthur-research/layouts/4_95.txt` (27 of 27 pass) and `4_24.txt` (109 of 109). The course of a fight is in [how-fights-work.md](how-fights-work.md).

**The best pattern is in level 3 itself:** "S09_ZC_Devant_le_palais", one zone, one squad, one brute, no gate. So the first fight in the test level needs nothing from another level.

## The parts of the brute fight

| Part | What is in it |
|---|---|
| Fight zone (4,95) | inner and outer box (center, size), number of the sector, its squads, enemy pools (65535 = no limit), places where enemies appear, places for waves with their squad, anchors (places that triggers measure distances to), 3 events |
| Squad (4,24) | child of the zone. States, each with a place, a behaviour, where to look, and a choreography (12,27) with a key (12,15). Lists of respawn times. Events: started, enemy dead, squad dead |
| Enemy group (4,94) | one entry for each fight: zone, cage, locked gate, cameras, times. **Cage and gate can be empty**: three of the four fights of level 3 have none |
| Bundles (12,3) | one for the zone and one for the squad |
| Zone group (4,100) | one per sector, "Zone(s) secteur 09". The parent of the zone |
| Look of the enemy (6,14) | one per enemy and sector. The brute only has one for sector 9 |

The look has three animated models, an animation controller and a background node **in the file of the sector**. They are under the node "Branch Root Enemy secteur NN" (11,9). Its animation lists (9,1) and sound list (9,4) are in the file of the sector too, so they must be copied.

States of the brute squad: 0 = waiting, 1 = fights, 2 = goes back, 3 = for the cutscene.

## Triggers of a small fight

1. **Start:** enemies 1305 on, squad 0D00 state 1.
2. **Out of reach:** distance between an anchor of the zone and the leader more than 25: squad 0D00 state 2. Back inside: state 1.
3. **End:** the squad reports "a squad enemy is dead".

## Which enemy needs what (all 24 fights with enemies compared)

| Enemy | Cage | Sequence manager (2,99) | Gate |
|---|---|---|---|
| Small seide "gringalet" | can be empty: level 2, "S03_ZC_pont_tiroir" and "S05_ZC_archer" | not needed | can be empty |
| Flying seide "volant" | always there | always the first one | can be empty |
| Brute "brutasse" | always there | always the second one | can be empty |

**So the best first fight is one squad of small seides like "S03_ZC_pont_tiroir" of level 2, not the brute.** A brute without a cage never happens in the game. The game code checks for it, see [how-to-add-a-brute.md](how-to-add-a-brute.md).

## What a small seide consists of (level 2)

- **The enemy (2,25)**, in the level file, with: 9 hit shapes (11,14), (11,15), (11,24), 14 effects (11,19), a trail (11,27), a shadow (6,18), a life gauge (11,3), and one look for each sector.
- **The look (6,14)**: a cloned model (11,22) in the level file, two animated models (11,21) and four nodes (11,3) in the file of the sector, a controller (13,53), animation lists (9,1), of which three are for grabbing the three heroes, a sound list (9,4), and about 30 named places (12,173) such as HOT_HEAD.
- **The pool (4,44)** with its settings (6,36), one for each difficulty or fight. A zone says which one it uses.
- **The clone manager (13,3)**: each enemy is a clone, one entry with the number of the shared model. In level 2 it is model 6: 1389 points, texture `enm_seide_basic`.

## What the editor can do now (2026-12-30)

- It reads the look, the list of looks of enemies and riders, and the whole enemy group as real classes. Before, their links were raw bytes that could break when objects are added. All 13 levels save unchanged, and receiving every object again changes nothing.
- The whole enemy (2,25) and its settings (6,36) are classes too: `CKHkArSoldier`, `CKArEnemyCpnt`, `CKGrpArEnemy`.
- Each small seide has **its own** clone (11,22) and entry in the clone manager (53 to 64 in level 2), and uses it in all sectors. All entries use the same model, number 6. The look is another object for each enemy and sector.
- **Careful when testing:** a test must delete its old output first. The first check of these classes compared old files and looked fine although the program had crashed.
- The named places of a look (12,173) point to the cloned model. The editor links them after loading now.
- Still raw bytes, all of them settings of an enemy kind: (12,123), (12,120), (12,106), (12,274), (12,281), (6,26), (6,42). Everything else that a small seide needs is a class.

## Adding a fight in the editor (built 2026-12-30, works in the game)

Add window, "Fights", "Fight with two small seides". Code: `addFight` in `arthuritis/app/AddThings.cpp`, settings in `Fight.cpp`.

- The pattern is "S03_ZC_pont_tiroir" of level 2: one squad, no cage, no gate. That one has **archers**. The new fight uses setting 0 of the pool instead: enemies with swords. Settings 5 and 6 are the archers (range 45 instead of 5, and an arrow (12,80)).
- Two enemies are made once and used by all added fights. They go with the last fight. Only their 18 recordings, animations and textures stay in the level.
- All enemies of a level use the same 14 effects, so new ones use those of an enemy that is already there. That is why the level needs one.
- The sounds of explosions come from the settings of the enemy that is already there.
- Each enemy has 41 collisions with the heroes. They are copied.
- The fight stands on the floor, and gets a walking map if there is none.
- **To start it:** a zone reports "somebody enters", do 1305 "fight mode" on for "Ennemis". **This is not enough**, the squad has to be woken too: [how-enemies-appear.md](how-enemies-appear.md).
- **When it is won:** the fight reports "all enemies are beaten" (third event of the zone, in the game "La zone s'auto désactive, elle est vide", used 14 times).
- Other events: second one of the zone = an enemy of the zone is dead. First one of the squad = an enemy of the squad is dead, third one = the choreography is finished.

## Choosing and moving a fight (fixed 2026-12-30, after the first try by the user)

- **The sword is the handle.** A click on it, or on the white boxes around it, chooses the fight. Before, that counted as a click on nothing, so Details was empty.
- Moving the sword moves everything: both borders, the places where enemies appear, all states of the squad and the zone that starts it. A locked gate stays where it is. Before, only one state of the squad moved.
- The white boxes are the places of single enemies. They can only be changed one by one while the old window "Enemy squads" (Advanced) is open.
- The "Details" button in the Main window opens our Details window now, not the old Squads window.
- A new fight gets a zone in the middle and the trigger "Fight starts". Older ones have the button "Start it when a hero comes" in Details.
- Fights of the game can be chosen too, but moving their sword still moves only that state of the squad.

**Guesses, to be tried in the game:** the sizes of the two boxes, and that a squad made for archers also works with swords.

**New fights come with a [cage](hero-cage.md) since 2026-12-31. A fight without a cage is safe**, and locked gates with keys can be added since then: [how-to-add-a-locked-gate.md](how-to-add-a-locked-gate.md).

**Archers** can be added since then too: [how-to-add-archers.md](how-to-add-archers.md).

**Flying seides** too: [how-to-add-flying-seides.md](how-to-add-flying-seides.md).

**Not possible yet:** fights in level 2 itself or in levels without an enemy soldier.

New enemies shifted raw links of save points and cages, see [raw-links-into-sectors.md](raw-links-into-sectors.md).
