# Sounds

**Confirmed**
- For Arthur, each entry in `CKSoundDictionary` stores only a reference to a wave object. XXL2 stores a sample rate there instead (`CoreClasses/CKDictionary.cpp:239-247, 275-283`).
- The RenderWare sound data follows the entries.
- The Sounds window can play, import and export only when the first sound is PCM (`EditorUI/IGSoundEditor.cpp:46`).
- Import updates the sound data and a sample-rate field that Arthur's dictionary does not save.
- `CKSound` also points to a wave object in Arthur (`CoreClasses/CKLogic.cpp:2604-2642`).
- The registered class `CKStreamWave` holds a path and a duration (`CoreClasses/CKLogic.h:1268-1274`).

**Unknown:** which class Arthur's dictionary wave objects are, and whether they need updating after an import.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
