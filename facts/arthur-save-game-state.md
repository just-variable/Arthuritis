# Arthur's save-state object

**Confirmed.** `CKArGameState` (`CoreClasses/CKLogic.cpp:2831-2881`) exists only for Arthur. After the common state fields it stores:

1. videos
2. dialogue
3. standard text (u32)
4. bird zones
5. runes
6. egg bags
7. a u32 named "remainder global"

Level-specific data follows, ending with a second "remainder" u32.

**Unknown:** the meaning of both remainder values.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
