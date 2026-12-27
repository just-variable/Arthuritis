# Risk: references never bound for Arthur

**Confirmed.** These keep the original number on save, so they go stale when objects are renumbered:

| Reference | Source |
|---|---|
| Animation dictionary in cinematic scene data | `CoreClasses/CKLogic.cpp:688-696` |
| Sound dictionary of a cinematic scene | `CoreClasses/CKLogic.cpp:735-737` |
| Two references in the attach-objects block | `CoreClasses/CKCinematicNode.cpp:146-152` |
| One reference in the manage-camera block | `CoreClasses/CKCinematicNode.cpp:196-201` |
| Particle list in the particle block | `CoreClasses/CKCinematicNode.cpp:257-263` |
| Node of a light set | `CoreClasses/CKGraphical.cpp:493-498` |

**To solve:** find the right sector for each one, so it can be bound.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
