# Risk: new objects in classes that use UUIDs

- **Confirmed:** `createObject` gives a new object no UUID (`KEnvironment.cpp:874-882`). Saving looks one up for every level object of a class with `globByte` set (`KEnvironment.cpp:455-458`).
- **Inference:** the save would fail with an exception, after the LVL file is already opened and emptied.
- **Confirmed:** in Arthur these are (12,26), (12,32), (12,35) and (12,114). Do not add objects to them.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
