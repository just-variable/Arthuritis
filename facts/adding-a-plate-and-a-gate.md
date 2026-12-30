# Adding a plate, a gate and two rules

Done 2026-12-29 in the test level with `arthur-research/tools/add_test_objects.py`: copies of `s01_mec_Dalle_pression_Grille` and `s01_mec_Porte` from level 3. **Confirmed in the game by the user the same day:** the new plate works the new gate.

This is the recipe for the later "Add" button. It builds on the [rules for adding objects](rules-adding-removing-objects.md).

## What belongs to each

| Part | Plate (2,21) | Gate (2,101) |
|---|---|---|
| Nodes (11,3) | ring, with the stone as its child | right leaf, with the left leaf as its child |
| Models (10,2) with materials (12,175) | 3 | 3 |
| Collision | moving ground (12,19) for the stone, ground (12,18) for the ring | ground (12,18), the barrier |
| Sounds | list (9,4), 1 sound (12,171), 1 recording (12,323) | list, 2 sounds, 2 recordings |
| Shared, not copied | | particles (12,131) |

- If the target sector is another one, it also needs copies of the **textures** (9,2) and the **recordings** (9,3).

## Where they must be entered

- **Hook:** two chains of its group. All hooks: group offset 32, then hook offset 12. Hooks that are on: bundle (12,3) offset 12, then hook offset 8. The bundle also has a chain for hooks that are off, at offset 16. New ones go to the start of both. The sector is at hook offset 4.
- **Nodes:** as children of the sector's root node.
- **Grounds:** in the mesh kluster (12,66) of the sector.
- **Rule:** in a rule group (12,163), and the event value in the event list of the plate.
- **Trigger service (1,18):** counts all actions and all event values of the level.

## Moving a copy

- **Node:** its position. The child moves with it.
- **Fixed ground:** all points and the box. They are not relative to the node.
- **Moving ground:** the box, and the matrix at the end, which is the opposite of the node's position. Its points are relative to the node.

## The plate needs a hole in the floor

The stone sinks 0.15 when pressed, below the floor around it. The ring ground is 2 x 2 and fills a hole of that size. So the floor got a hole there, without walls. The visible hole is smaller (1.3 x 1.3) and hidden under the ring. Otherwise the hero would stand on the floor and no longer on the stone (inference).
**For the "Add" button:** on existing floors this is difficult. Raising the plate a little is easier, and the [Add window](adding-things-in-the-editor.md) does that.

## The rules

- `Test plate opens gate`: pressed, then 0996 to the gate.
- `Test plate closes gate`: released, then 0997 to the gate.
- They are in a new rule group for sector 10. It is off at the start like those of all nine sectors. No rule switches them on, so the game must do it itself when the hero gets there. (Inference)
- The copies are not in a game step (12,26), so the game should not remember their state in saved games. (Inference)

**Checked:** the editor shows both, "What if" explains the rules, and saving gives the same files except the usual 239 leftover bytes.
