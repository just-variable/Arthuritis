# Class (13,53): Blend of two animation controllers

Status: reviewed 2026-12-27. First version by Qwen, corrected by Claude

**Confirmed**
- 1793 of 1793 objects pass. A number, the animated node (11,21) or (11,22), the next controller (13,53), a bone mask with first bone and bone count, **two inputs** (13,45) or (13,53), and a blend value from 0 to 1.
- The bone mask matches the first bone and count in every object, as in (13,45).
- Qwen's version had cut both inputs into single bytes, so two links per object were missing.

**Inference**
- 0 shows only the first input, 1 only the second.

**Unknown**
- The first number.

Layout: `arthur-research/layouts/13_53.txt`
