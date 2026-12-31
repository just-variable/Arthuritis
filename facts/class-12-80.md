# Class (12,80): Projectile type, ballistic

Status: decoded by Claude, 2026-12-27

**Confirmed**
- 27 of 27 objects pass, complete layout.
- Names such as "Projectiles_Betameche" and "Fleche_Seide". A count, then as many nodes (11,12) as the count says.
- Links to a hit effect (11,19), a trail effect (11,19), a trail (11,27) and up to three explosion effects.
- The nodes are clones: their model is in the clone manager. More in [how-to-add-archers.md](how-to-add-archers.md).
- Four objects have a sound: a number and a sound dictionary (9,4).

**Inference**
- One node per projectile that can exist at the same time. The four bytes after the count are flags.

**Unknown**
- The nine floats.

Layout: `arthur-research/layouts/12_80.txt`
