# Risk: level-specific data of global objects

**Confirmed.** A known class without its own level-specific writer falls back to placeholder text (`KObject.h:32-33`, `KObject.cpp:72-77`). Its original data is skipped on load. Unregistered classes are safe, because `CKUnknown` keeps the bytes.

This matters only if an Arthur level lists such a global object. **Unknown:** whether any does. A no-edit round trip would show it, and so would the text "Unimplemented, please fix this! ;)" in a saved file.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
