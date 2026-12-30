# Adding push blocks and swing bars

Made 2026-12-29 for step 4.7. Code: `arthuritis/app/AddThings.cpp`, types in `GameClasses/CKGameOG.h`.

**State, 2026-12-30:** tried in the game by the user.
- **Bars work**, also with a rule that opens a gate. The orange bar goes back up, the blue one stays down, as in the original levels.
- **Blocks** fell to the floor and could be jumped on, but not pushed. Cause: the new floor had no walking map, see [walking-maps.md](walking-maps.md). A block that was added but never carried also stood outside the middle of a square. Both are fixed, and blocks can be pushed in the game now.

## Push block (2,12)

Confirmed in the files (32 blocks, levels 1 to 5):
- About one metre high and wide. Every one stands exactly on the floor or on another block, in the middle of a square of one metre (x and z end in .5), and faces one of four sides. The editor does the same with new blocks.
- It stores its start place, a second place and its direction. **Inference:** the second place is where the puzzle wants it. New blocks use their start place for both. Some blocks of the game do that too.
- Each block has its own three particle effects, shadow (6,18), dialogue list (6,53) and place for the hero (12,173).
- Each sector with blocks has one group (4,9) with the animations of the heroes, two effects, an arrow and the sounds (empty in level 3). Its second number is the sector number.
- For a sector without one, the editor makes a group called `new_SNN_Pousser-Empiler`, with a bundle (12,3) right behind the old one. It goes away with the last block.
- **To watch in the game:** the new group shares the three invisible helper models (11,22) and their 15 hero places with the group it was copied from. In the original levels each group has its own three.
- Two blocks of level 2 have other blocks standing on them as parts. These cannot be copied.

## Swing bar (2,29)

Confirmed in the files (33 bars):
- Three separate models: base, rope and grip. Rope and grip are not parts of the base, so they have to be moved along. A click on them selects the whole bar.
- The weight (11,21) is moved by an animation, through an animation controller (13,45).
- Three fixed grounds, four places for the heroes, three dialogue lists and four lists of animations.
- A sphere (11,14) notices the heroes. The collision service has six entries for each bar: two for each hero.
- About two thirds have a camera of their own. New bars get none, because it would look at the old place. The other bars of the game have none either.
- Two bars of level 6 have extra effects and cannot be copied.

## Animations belong to a sector

Animation lists (9,1) point into the pack (13,55) of one sector. A copy in another sector needs the animations in that sector's pack too. The editor copies each animation once. They stay when the thing is removed, like textures and recordings.

## Events, for rules

Confirmed: the names come from the game's own conditions, the same in all levels.

| Block | Bar |
|---|---|
| 1 starts to be pushed | 1 pulled down (activated) |
| 2 no longer pushed | 2 goes back up (deactivated) |
| 3 falls out of the level | 3 a hero grabs it |
| 4 cannot be stacked 2 m high, a helper is missing | 4 a hero lets go |
| 6 stacked 1 m high | 5 repaired |
| 8 help needed for stacking | |
| 9 falls | |

Block events 5 and 7 are never used.

## Checks

- With the new types, unchanged levels are saved the same as before.
- All kinds added in the 13 playable levels: every link, chain and list checked by a separate script, no errors.
- Everything added and removed again, 480 steps: no part left over.
