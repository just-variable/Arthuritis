# Class (2,64): Linked beacon that a companion walks to

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 253 of 253 objects pass. COMPLETE LAYOUT.
- The files name it "s03_mec_BCha_Sele", "s03_mec_BCha_Beta", "s03_mec_BCha_Arth". Found in levels 1, 2, 4, 5, 6, 7, 8, 9, 10, 13.
- Position, a direction, and links to the next and previous beacon. In all 253 beacons the next beacon links back.
- Five events, a list of (12,296) objects, and up to 5 detectors with some numbers.
- The block with one (12,296), a byte and a number only exists if bit 0x10 of the very first number is set (missing in 2 of 253).
- References in it: (12,296), linked beacons (2,64) in 161 of 253, detectors (12,156) in 109 of 253, event links (12,141) in 89 of 253.

**Inference**
- These beacons guide Betameche, Selenia or Arthur when the computer controls them. The (12,296) objects are probably what the character does or says there.
- A new beacon must be linked in both directions.

**Unknown**
- The meaning of the numbers next to each detector, and the second position.
- Fields named `unk` in the layout, or named only by number.

Layout: `arthur-research/layouts/2_64.txt`
