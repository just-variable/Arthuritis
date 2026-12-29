# Class (6,18)

Status: reviewed 2026-12-27. The two large numbers were split into single bytes, the rest is by Qwen

**Review notes**
- Offset 24 is a colour in four bytes, not one number. The most common value is `00 00 00 b4`: black with about 70% opacity. The editor reads it as a float (`ckscUnk6`), which has the right size but the wrong type.
- Offset 36 holds four small values, as in the editor source.
- The meanings under Inference below are guesses without evidence.

**Confirmed**
- RESULT line from layout.py: "RESULT: 1203 of 1203 objects pass. COMPLETE LAYOUT."
- All 1203 objects are 40 bytes
- Fields +0x1C (float = 1.0) and +0x20 (float = 3.0) are constants across all objects
- The class is named GameX2::CKShadowCpnt (shadow component)
- Refs to this class appear in (2,208) GameX2::CKHkMovableCharacter and several other hook classes

**Inference**
- unk0, unk4: Shadow radius or distance parameters (range 0.2-20)
- unk8: Shadow height or duration (range 5-15, mostly 10)
- unk12: Shadow opacity or fade factor (range 0.1-1, mostly 0.1)
- unk16: Shadow width or spread (range 50-150, mostly 50)
- unk20: Shadow offset or angle (range 20-40, mostly 40)
- unk24: Unknown u32, likely flags or bitmask (17 different values)
- unk36: Unknown u32, likely additional flags or padding (9 different values)

**Unknown**
- Meaning of unk24 and unk36 (u32 fields with varied values)
- Purpose of the two constant floats (unk28 = 1.0, unk32 = 3.0)

Layout: `arthur-research/layouts/6_18.txt`
