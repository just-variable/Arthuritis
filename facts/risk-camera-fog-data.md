# Risk: camera fog data

**Confirmed.** `CKCameraFogDatas` (12, 233) is not registered for Arthur (`ClassRegister.cpp:1396`), but the camera code uses it.
- "New camera" creates an empty raw object in its place, which saves as zero bytes. If Arthur's class list is shorter than 234 entries, it reads past the end of the list (`CoreClasses/CKCamera.cpp:56-61`, `KEnvironment.cpp:865-882`).
- Opening "Fog data" treats the raw object as the wrong type (`EditorUI/IGCameraEditor.cpp:112-121`).

**Inference:** this can show garbage or corrupt memory.

**Confirmed in the files:** Arthur has 324 logic classes, so class (12,233) exists. It holds 2,237 objects of 20 bytes named "Datas de fog pour une caméra". A camera made in the editor would get an empty one instead of 20 bytes.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
