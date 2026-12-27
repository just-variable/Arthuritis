# Class (4,6): Mechanisms (CKGrpMeca)

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 13 of 13 objects pass. COMPLETE LAYOUT.
- The files name it "Mécanismes". There is one per level.
- After the group fields: a u16 count and that many components (category 6). This is the first half of `CKGrpMeca` in `GameClasses/CKGameX2.cpp:1592`. The second list there does not exist in Arthur.
- It holds the settings shared by a level: (6,3), (6,12) save points, (6,20) combat doors, (6,30) ball spawners, (6,31) hero blend controllers, (6,23) debris rain, (6,54) and (6,7) light mechanisms. No type occurs twice in one level.

**Inference**
- A mechanism that needs such a component can only be used in a level where this list has it. This matters when copying objects between levels.

**Unknown**
- Whether the order of the components matters. It differs between levels.

Layout: `arthur-research/layouts/4_6.txt`
