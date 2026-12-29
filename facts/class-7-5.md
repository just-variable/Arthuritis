# Class (7,5): FFV camera

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 2 of 2 objects pass. COMPLETE LAYOUT.
- The files name it "Caméra FFV". Two objects, in levels 3 and 6.
- It starts with the fields the editor already knows for every camera (`CoreClasses/CKCamera.cpp:27-43`): far distance 400, field of view 60, position, look-at point, next camera and fog data (12,233).
- Then nine floats (0, 1, 1, 1, 20, 2, 5, 15, 5), the same in both.

**Inference**
- It is the camera of the mosquito flight, because the flying eggs (2,81) are in the same two levels.

**Unknown**
- The nine floats. The editor does not know this camera type.

Layout: `arthur-research/layouts/7_5.txt`
