# GAME.KWN layout as the editor reads it

**Confirmed**, for XXL2 and later including Arthur. Reader `KEnvironment.cpp:45-104`, writer `KEnvironment.cpp:107-178`.

1. u32 number of global objects
2. 16 bytes game manager UUID
3. u32 game manager id. It is read and discarded. The writer always writes **167**.
4. Class groups until all objects are counted: u32 class id, u32 count, u8 has-UUID flag, then a 16-byte UUID per object if the flag is set
5. Per object: u32 offset of the next object, then data read with `deserializeGlobal`
6. u32 number of names, then per name: reference, name (u16 length), u32 other id, user reference, four zero u32, second user reference, u32 `0xFFFFFFFF`

- A normal level save does not write this file. The only caller is the "Save GAME file" button in the Misc window (`EditorUI/IGMisc.cpp:440-441`).
- The writer sorts objects by class, so the order can change from the original.

**Confirmed:** 167 is wrong for Arthur. Its manager id is 22. See [risk-saving-game-kwn.md](risk-saving-game-kwn.md).

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
