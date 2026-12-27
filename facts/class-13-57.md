# Class (13,57): Fade distances

Status: decoded by Claude, 2026-12-27

**Confirmed**
- 141 of 141 objects pass. Two floats: near and far distance, **both squared**. "BHD_25-2" holds 23 x 23 and 25 x 25: the first number in the name is the far distance, the second the length of the fade. This fits 135 of 137 objects with such a name. The two others hold 980 and 1000 but are called "BHD_200-20".
- Used by (13,47) and (13,46).

**Inference**
- Objects fade out between the two distances. An editor should show the square root.

**Unknown**
- Nothing.

Layout: `arthur-research/layouts/13_57.txt`
