# Class (6,34): Two curves for a camera shake

Status: decoded by Claude, 2026-12-27

**Confirmed**
- RESULT: 307 of 307 objects pass. COMPLETE LAYOUT.
- It has no name in the files. Found in levels 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 12, 13, 14.
- All objects hold the number 1 before each curve. Every curve is a list of (x, y) points that starts at x = 0 and ends at x = 1.
- Used by the camera shake data (12,217).
- It holds no references to other objects.

**Inference**
- The curves say how strong the shake is over time. The first three numbers are likely duration and strength.

**Unknown**
- The number after the first three that is 1 or -1.
- Fields named `unk` in the layout, or named only by number.

Layout: `arthur-research/layouts/6_34.txt`
