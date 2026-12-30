# Class (12,35): Start point in a level ("Spwn")

Status: decoded by Claude, 2026-12-27

**Confirmed**
- 12 of 12 objects pass, complete layout.
- Named like "N06_S08_Spwn_Phase_Moustik". Holds the sector number, a link to the level structure (12,29), an HDR effect (12,60) and an event.
- **Four links to beacons are stored as numbers, not as ids**: beacon sector, kluster, handler and position in the list. All 46 used links point to an existing beacon: the first one always to a "Simple" beacon, the other three always to "Marker" beacons.

**Inference**
- The three markers are the positions of the three heroes. The event runs when the game starts here.

**The short list near the end** says which hero leads: see [start-points-and-heroes.md](start-points-and-heroes.md).

**Risk:** if beacons or klusters are added, deleted or renumbered, these numbers can point to the wrong beacon. The editor does not update them.

Layout: `arthur-research/layouts/12_35.txt`
