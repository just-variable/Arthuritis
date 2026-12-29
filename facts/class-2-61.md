# Class (2,61): Tracker manager

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 90 of 90 objects pass. COMPLETE LAYOUT.
- The files name it "s01_mec_Gestionnaire des Trackers", "s09_mec_GT_ronces_couloir central", "s02_mec_Gestionnaire des Trackers". Found in levels 2, 4, 5, 6, 7, 8, 9, 10, 12, 13.
- Always 3 states. Per state: some detectors for "in", some for "out", and 2 actions.
- Each action has a time, a list of markers with a number, and a list of extra items. One extra item points to an enemy.
- The marker list at the end holds exactly the markers used by the actions (checked in all 90).
- References in it: detectors (12,156), markers (12,214) in 86 of 90, enemy (2,25) in 1 of 90.

**Inference**
- It moves the marker that shows the player where to go next. If a marker is added to an action, it must be added to the last list too.

**Unknown**
- The numbers next to each marker.
- Fields named `unk` in the layout, or named only by number.

Layout: `arthur-research/layouts/2_61.txt`
