# Dialogue (sekens)

**Confirmed**
- A "sekens" is a sequence of dialogue lines. Layout: `CoreClasses/CKLogic.cpp:1558-1592`.
- Arthur adds two bytes per line, plus several unnamed fields and an event at the end.
- The window shows the lines and can edit text ids and durations.
- **Voices of Arthur were decoded later:** [voice-lines.md](voice-lines.md). What starts them, and what the fields mean: [how-dialogues-start.md](how-dialogues-start.md).
- Adding a sekens, adding or removing lines, the skippable option and voice file export stop at XXL2 (`EditorUI/IGSekensEditor.cpp:169, 194, 201, 210`).

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
