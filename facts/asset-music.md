# Music

**Confirmed**
- Arthur files are named `MUSIC/{folder:02}/WIN_{index:03}.RWS` (`EditorUI/IGMusicEditor.cpp:146-150`).
- The folder is the file index divided by 10 (`EditorUI/IGMusicEditor.cpp:417-423`).
- Play, import, export and changing the file index have Arthur code.
- Import writes the stream file straight to the output folder, without a level save.
- `CKSoundManager` stores a duration and the two path values for each track (`CoreClasses/CKManager.cpp:77-95`).
- `CKMusicPlayList` uses the XXL2 layout.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
