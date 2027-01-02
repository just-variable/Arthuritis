# Cinematics

**Newer and easier to read:** [how cutscenes work](how-cutscenes-work.md) and [cameras](scene-cameras.md). Found there: the field `cbSekensIndex` of every step is a link to a dialogue for Arthur too, not an index.

**Confirmed**
- Scene layout: `CoreClasses/CKLogic.cpp:706-792`. Arthur adds a second u16 of flags (`arcsUnk1a`) and `arthurOnlyByte`.
- Block layouts: `CoreClasses/CKCinematicNode.cpp`. The dialogue block points to a dialogue object in Arthur, not an index (lines 181-187).
- The window can add scenes and blocks, connect them and edit fields (`EditorUI/IGCinematicEditor.cpp`).
- Several references stay unbound for Arthur and show as raw numbers. See [risk-unbound-references.md](risk-unbound-references.md).

**Inference:** if a level contains an unregistered cinematic block class, opening the window would stop on a failed cast. The code assumes every object in that category is a known block.

**Unknown:** the meaning of `arthurOnlyByte` and `arcsUnk1a`.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
