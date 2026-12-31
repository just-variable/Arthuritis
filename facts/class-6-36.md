# Class (6,36): Settings of an enemy kind

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 48 of 48 objects pass. COMPLETE LAYOUT.
- It has no name in the files. Found in levels 2, 3, 5, 6, 7, 8, 9, 10, 12, 13.
- Used by the enemy pools (4,44). Holds only settings, no position.
- Two sfx texts, a list of attack effects with colours and steps, five (6,26) sets and three camera shakes.
- References in it: sets of three numbers (6,26), camera shake (6,42), (12,51), (12,106), projectile or effect types (12,120), (12,123), (12,274), (12,281).

**Inference**
- Speed, health and attack values of one enemy kind in one level. The best place to change enemy strength. The editor name "A3 enemy component" fits.

**Unknown**
- Most numbers. Life points, eye colour and attack pauses are known: [enemy-strength.md](enemy-strength.md).
- Fields named `unk` in the layout, or named only by number.

Layout: `arthur-research/layouts/6_36.txt`
