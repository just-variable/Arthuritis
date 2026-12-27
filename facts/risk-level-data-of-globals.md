# Risk: level-specific data of global objects

**Confirmed.** A known class without its own level-specific writer falls back to placeholder text (`KObject.h:32-33`, `KObject.cpp:72-77`). Its original data is skipped on load. Unregistered classes are safe, because `CKUnknown` keeps the bytes.

This matters only if an Arthur level lists such a global object. **Confirmed, 2026-12-27:** Arthur levels do list such objects. The 8 types without a reader in the editor are unregistered, so their bytes are kept. They contain links, see [rules-adding-removing-objects.md](rules-adding-removing-objects.md).

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
