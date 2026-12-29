# Class (13,24): Movement of a decoration object

Status: decoded by Claude, 2026-12-27

**Confirmed**
- 26 of 26 objects pass, complete layout.
- Names such as "statique" and "anim grass". A list of 0 to 2 movements, each with a curve of (time, value), a kind and an axis.
- The time always goes from 0 to 1. No references.

**Inference**
- Kind 0 or 3 selects moving or turning along the axis. The last float is the length in seconds. The value before it is leftover memory.

**Unknown**
- Nothing important is left open.

Layout: `arthur-research/layouts/13_24.txt`
