# Class (13,48): Hot spot: place in a menu where things are drawn

Status: decoded by Claude, 2026-12-27

**Confirmed**
- 1379 of 1379 objects pass, complete layout.
- Links to a menu part, (13,31) or (13,30), and to its menu file (13,27). At offset 0 a list of flat things, texts (13,23) or pictures (13,15), then a list of particle nodes (11,19) or scene nodes (11,3).
- Each entry has a link, two numbers (flat things) or three numbers (nodes) and four flag bytes.

**Inference**
- The small numbers move the thing away from the hot spot. The editor's name CFlashHotSpot fits.

**Unknown**
- The flag bytes.

Layout: `arthur-research/layouts/13_48.txt`
