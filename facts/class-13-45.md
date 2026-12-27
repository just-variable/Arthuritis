# Class (13,45)
Status: reviewed 2026-12-27

**Review (where it differs from the text below, this is right)**
- Key frame animation controller (named so in the files). Offsets 12 to 27 are 128 on/off switches, probably one per bone, not separate numbers. The last two bytes are the first switched-on position and how many follow. This matches in all 3,539 objects. unk0 and "keyframes" are not confirmed.

**Confirmed**
- Result: "CLASS (13,45) kind=object RESULT: 3539 of 3539 objects pass. COMPLETE LAYOUT."
- Size: 30 bytes for all 3539 objects
- Refs point to (11,21) CAnimatedNode x2559, (11,22) CAnimatedClone x980, and (13,53) x2682

**Inference**
- unk0: Small int (32-118) likely represents a frame count or keyframe count based on the small range
- node: Reference to animated node (CAnimatedNode or CAnimatedClone) that this controller manages
- keyframes: Reference to (13,53) keyframe data for the animation, or null
- unk12/unk14: Two u16 fields with values that often appear as 65535 (possibly flags or unused)
- unk16: i32 with values -1 to 255, mostly 0, may represent animation state or flags
- unk20/unk24: Always 0, likely padding or unused
- unk28: u16 with varied values (256-16384), possibly animation timing or progress

**Unknown**
- Meaning of unk0 values (32-118 range)
- Semantic meaning of unk12 and unk14 fields
- Purpose of unk16 field (values -1 to 255)
- Meaning of unk28 values

Layout: `arthur-research/layouts/13_45.txt`
