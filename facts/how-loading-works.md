# How sectors are loaded: the airlocks between them

Asked by the user on 2026-12-30. From all triggers of the 13 levels and the game code (commands 40FB90, loading service 40ED40 to 40EFE4). Not tried in the game.

## In short

- **Only one sector is loaded at a time**, plus sector 0, the common part, which is always there. Sector 0 has the airlocks: their floor, gates, zones and triggers.
- The game calls an airlock "sas", for example `S00_sas07-08 (U)`: between sectors 7 and 8.
- **Loading is always started by a trigger**, as the user guessed. The engine also has automatic loading boxes (CKSas, 12,17), but no level of Arthur has one.

## The two commands of a sector (12,4)

| Command | What the code does | Used |
|---|---|---|
| 1200 | **Removes the current sector at once** and starts to load this one in the background. Does nothing if it is already loaded or loading | 117 times |
| 1201 | Waits until this sector is loaded. Starts it first if nobody did. The safety net if the player is too fast | 117 times |

Because the old sector is gone at once, the heroes must stand on a floor of sector 0 by then, and must not be able to see the old sector. That is why there are airlocks.

State 0/5 "loaded" tells if a sector is ready. A sector also reports when loading starts and ends.

## The kinds of airlocks

**U tunnel, `(U)`, the simplest:** four zones, two for each way, all boxes in sector 0. Example for 7 to 8:
1. Zone in the bend, "chargement secteur08": sector 8 gets 1200, and its start point becomes the current one (0202).
2. Zone at the exit, "sécurité fin chargement secteur08": sector 8 gets 1201.
3. The same two for the way back to 7. So walking back and forth works too.

**Locked room, `(pousser)`:** two gates and an obstacle to push.
1. The obstacle leaves its end position: both gates close (0997). Fight mode and music go off.
2. The obstacle is past the middle, and the old sector is still loaded: 1200 for the other one, new start point, safety timer starts.
3. The obstacle is at the end **and** the new sector is loaded: that gate opens (0996).
4. The timer runs out before it is loaded: 1201.

**Others work like the locked room**, with something else to keep the heroes busy: `(bouton)` buttons, `(ascenseur)` a lift, `(basculer)` tipping something over, `(PF3)`, `(varappe)` climbing, and `(Moustik)`, a mosquito ride that loads while flying (level 3, 8 to 9).

## What a new airlock in the editor needs

**Update 2026-12-31:** the editor can add a U tunnel with a new sector now, see [how](how-to-add-a-sector-with-tunnel.md). The list below is from before.

- Zones, gates and triggers can be added already, but **only in the last sector**. An airlock has to be in sector 0, or it disappears together with its sector.
- So the next steps are: things and zones in sector 0, and a floor there (terrain).
- The U tunnel is the best first one: two zones and two triggers for each way, no gates.
- Our test sector 10 is reached by a start point, not by an airlock.
