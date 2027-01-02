# Cameras

**Newer:** [where they stand and who uses them](scene-cameras.md).

**Confirmed**
- Arthur uses the XXL2 camera layout, plus a fog data reference and four unnamed fields (`CoreClasses/CKCamera.cpp:27-51`).
- The Cameras window lists cameras, edits them, and can view from or set them to the current view (`EditorUI/IGCameraEditor.cpp`).
- **Avoid "New camera" and "Fog data" for Arthur.** See [risk-camera-fog-data.md](risk-camera-fog-data.md).
- A camera service field is marked "TEMP fix for Arthur LVL 14 (sector node reference)" (`CoreClasses/CKService.h:132`).

**Inference:** that comment means the author opened at least some Arthur levels.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
