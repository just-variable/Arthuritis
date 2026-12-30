# Class (2,86): Crumbling ledge

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 51 of 51 objects pass. COMPLETE LAYOUT.
- The files name it "Corniche friable", and in a few cases "Pontoon" or "PF_Friable". The editor's name CKHkLedge fits.
- Eight floats, then a node (11,3), a moving ground (12,19), sounds (9,4), two (12,131), three (12,120) and a vibration (12,51).
- The float at 0x34 is always minus the float at 0x2C. The floats at 0x28 and 0x30 are always 0.

**Inference**
- The floats at 0x28 to 0x34 may be two points or directions that mirror each other.

**Known since 2026-12-29:** the node (11,9) has exactly one child, the model. See [adding ledges](adding-ledges-and-markers.md).

**Unknown**
- The first four floats. There are only 10 different sets of values in 51 objects.

Layout: `arthur-research/layouts/2_86.txt`
