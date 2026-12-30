# Class (2,233): Moving platform, lift (Plateforme dynamique)

Status: read from the game code (handler 0x5A31C0) and compared with the files, 2026-12-30. Name in the code of the editor: `CKHkPlatform`.

**First number, flags (`x2UnkA`), usual value 0x80004**

| Bits | Meaning |
|---|---|
| 0x8 | snaps to grounds |
| 0x10 | turns with its movement |
| 0x20, 0x40 | tilts under weight |
| 0x100 | follows a path (`ckhpSpline`) |
| 10 to 12 | mode at the start: 0 waits, 1 goes to the end and stops, 2 back and forth |
| 14 to 16 | mode after the game puts it back |
| 22 to 24 | mode now |
| 25 | moving back |
| 13, 18 | blocks squares on the walking map |

**Numbers `ckhpUnk3`**

| Place | Meaning |
|---|---|
| 0, 15 | speed to the end, speed back |
| 1 | pause at both ends, seconds |
| 2, 14 | distance to get faster, to slow down |
| 3, 16 | where on the way it starts (0 to 1), and where after it is put back |
| 11 | length of the way |
| 17 | volume of the sound |

The others belong to tilting (**inference**).

**Places `ckhpUnk4`:** 0 to 2 are added to every place, 3 to 5 the start, 6 to 8 the way to the end. `ckhpUnk5` is the turn as a quaternion (x, y, z, w).

**Sounds `ckhpUnk6`:** start, moving, stop.

**Events:** `ckhpUnk7` arrives at the end, `ckhpUnk8` is back at the start.

**Commands:** 099A stop, 099C loop, 099D back and forth, 099E to the end, 099F back to the start.

How new ones are made: [adding-lifts-and-bridges.md](adding-lifts-and-bridges.md)
