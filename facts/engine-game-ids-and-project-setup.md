# Game ids and project setup

**Confirmed**
- The editor never detects the game from its files. Game id, platform and remaster flag come from the project JSON (`HomeInterface.cpp:539-582`) or `xec-settings.ini` (`main.cpp:140-147`).
- Game ids (`KEnvironment.h:60-69`): 1 XXL1, 2 XXL2, **3 Arthur**, 4 Olympic Games, 5 Spyro, 6 Alice, 7 HTTYD.
- Platform ids (`KEnvironment.h:50-59`): 1 PC, 2 PS2, 3 GameCube, 4 PSP, 5 Wii, 6 Xbox 360, 7 PS3. The PC file extension is `KWN`.
- Startup only checks that `GAME.<ext>` exists (`main.cpp:226-232`).
- XXL1 and XXL2 on PC have header strings that the loader checks. Arthur has no such check.
- The copy-and-patch wizard covers only XXL1 and XXL2 (`HomeInterface.cpp:383-385`). For Arthur, use "Create mod project from existing files".
- If the output path is empty, it becomes the input path (`HomeInterface.cpp:559-562`). **Saving then overwrites the original files.**
- `ClassRegister.cpp:1590-1592` picks the Arthur class list from the id.

**Example project values for Arthur PC:** game id 3, platform `KWN`, remaster false, and an output path that differs from the input path.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
