# Particle geometry

**Confirmed.** For Arthur and later, `CKParticleGeometry` reads the common geometry fields, then keeps the rest as raw bytes (`CoreClasses/CKGeometry.cpp:213-217`). It writes them back unchanged (lines 253-255).

**Unknown:** the layout of those bytes, and whether they hold object ids.

---
Basis: reading the source at commit `d606cfc`. Not tested on Arthur game files. Labels are explained in [README.md](README.md).
