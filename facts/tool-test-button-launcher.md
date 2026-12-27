# The Test button

**Confirmed** (`GameLauncher.cpp:60-98`)
- It starts the game program and writes the level number into its memory.
- Arthur PC values: base pointer `0x72D944`, game manager offset `0x88`, level offset `0x158`.
- It is shown for non-remaster PC games up to Olympic Games (`EditorInterface.cpp:1874-1882`).

**Inference:** the addresses fit only one build of the program.

**From the user:** they have the **disc version** of Arthur for PC.

**Unknown:** whether these addresses match the disc version.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
