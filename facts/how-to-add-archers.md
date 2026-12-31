# Archers

Read from the original levels and added to the editor on 2026-12-31. **Works in the game** (confirmed by the user the same day).

## Using it

- Details of a new fight, "Archers": 0 to 3 at the same time. 0 removes them.
- "Archers in total": when one is beaten, the next one comes after 4 seconds.
- "Shoot often": every 4 seconds instead of every 8.5.
- **They have a sword of their own.** Move it to put them somewhere else, for example on a ledge. They drop in right above it. Moving the main sword takes them along.
- They start and stop with the fight, and the fight is only over when they are beaten too. They do not carry heroes or keys.

## How the game does it

- An archer is a **small seide with other settings**. Same body, same pool. Bit 0x40 of the abilities says "archer". 10 life points, yellow eyes only.
- Settings with archers: level 2 (numbers 5 and 6), level 6 (2), level 9 (4), level 10 (3).
- Archers mostly have **a squad of their own**, with 1 to 3 places. Seen in levels 2, 6 and 10. Formation up to 4 m wide.
- Their spawn places have the byte 16 (drop from above). The yes or no list of each squad gives those places only to the archers: see [spawn-places.md](spawn-places.md).
- Respawn in the originals: 1 to 4 seconds in small fights, 5 to 60 in large ones, by difficulty.

## The arrow

- The settings link to (12,120), and that links to the arrow (12,80), "Fleche_Seide". It is also in the list of the projectile service (1,13).
- **Its three nodes are clones** (11,12): three arrows can fly at the same time. Their model is in the clone manager (13,3), like the bodies of the enemies. Without an entry there, the arrow has no model.
- It also has a trail (11,27), a dust effect (11,19) and a list of three sounds (9,4).
- Both classes are real classes in the editor now (`CKArProjectile`, `CKArProjectileLink`). Before, their links were raw bytes.

## In the editor

- The pools of a new fight, in this order: small ones, the brute if there is one, the archers if there are any. When a brute comes or goes, the number of the archers changes everywhere.
- The place where they drop in is always the last spawn place. It has no red sphere, because it follows their sword.
- One arrow for all new archers. It goes with the last ones.
- Settings are taken from level 2, but use the damage and explosion parts of the small enemies that are already there.
- Triggers: whatever starts or stops the main squad gets the same commands for the archers. Whatever asks "nobody left" also asks about them.
- Code: `setArchers`, `moveArchers`, `triggersForArchers` in `arthuritis/app/AddThings.cpp`, `archersWindow` in `Fight.cpp`.

**Unknown:** if archers on a ledge without a walking map behave well. In the originals they often stand high up.
