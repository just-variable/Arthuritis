# How fields are listed and serialized

**Confirmed**
- Most classes have one function, `reflectMembers2`, which names every field in file order.
- Listeners then read, write, show or clone those fields (`CKUtils.h:83-130, 330-346`). Reading and writing therefore match by design.
- Other classes have a hand-written `deserialize` and `serialize`. These match only if both were updated.
- `CKPartlyUnknown` reads the known fields, then keeps the rest as raw bytes in `unkPart` (`CKPartlyUnknown.h:7-20`).
- `CKUnknown` keeps the whole object as raw bytes (`KObject.cpp:34-62`). It is used for every class that is not registered (`KEnvironment.cpp:865-872`).
- The base `CKObject::serialize` writes the text "Unimplemented, please fix this! ;)" instead of data (`KObject.cpp:72-77`). A class without a writer therefore damages the file.
- Fields named `...Unk...` have a known type and position but an unknown meaning.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
