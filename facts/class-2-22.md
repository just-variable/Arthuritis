# Class (2,22): Camera beacon

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 264 of 264 objects pass. COMPLETE LAYOUT.
- The files name it "Balise de caméra" and "BCam". The editor's name CKCameraBeacon fits.
- After the fields every hook has: two u8, a detection area (12,197), a position, a float from -1 to 1, a u8, a float, and two events. The size varies only because of the events.
- The fields start at odd offsets (the area at 0x1A, the position at 0x1E).
- The events together hold 78 links to (12,141). The editor must update these when objects are added or removed.
- The position is 0,0,0 in 88 objects.

**Inference**
- The float from -1 to 1 looks like the cosine of an angle: -1 (180 degrees, any direction) is by far the most common, and 0 and 0.2588 are 90 and 75 degrees.

**Unknown**
- Fields named `unk` in the layout.

Layout: `arthur-research/layouts/2_22.txt`
