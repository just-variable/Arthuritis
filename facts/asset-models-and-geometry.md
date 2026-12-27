# Models and geometry

**Confirmed**
- Reader and writer: `CoreClasses/CKGeometry.cpp:54-91, 133-172`.
- For Arthur, a geometry holds: next geometry, material, an extra object reference (`ogUnkObj`), colour, the model or a link to a duplicate geometry, then one last byte (`ogLastByte`).
- Flag `0x4000` means no model follows. XXL2 uses `0x2000`. The author marked the Arthur value "check arthur" (lines 67, 149).
- DFF import creates a new geometry and a new material named "XE Material" (`GeoUtils::ChangeNodeGeometry`). Arthur's extra fields are left at defaults.

**Inference:** imported models have not been validated for Arthur.

**Unknown:** the meaning of `ogUnkObj` and `ogLastByte`.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
