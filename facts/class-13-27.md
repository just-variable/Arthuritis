# Class (13,27): Menu file (Flash)

Status: decoded by Claude, 2026-12-27

**Confirmed**
- 199 of 199 objects pass, partial layout (see below).
- Starts with lists of all its parts: animated parts (13,30), texts (13,31), messages to the game (13,33), messages from the game (13,34), objects that use it, a sound dictionary (9,4), and hot spots (13,48). Then 22 numbers.
- The rest is RenderWare drawing data (chunk 0x1b1, "Maestro"), up to 552 KB.
- **The last 4 bytes are a link to the sector (12,4)**, in all 199 objects. The sector fits the start of the menu name in all of them: "S00" is "Secteur Commun", "S06" is "Secteur 06".
- No marked UUIDs in the drawing data. The same menu differs between levels only in few places, and the ones looked at are leftover memory.

**Inference**
- The drawing data holds no object ids. A few chance matches were found, as expected in this much data.

**Unknown**
- The 22 numbers. The structure of the drawing data.

**Partial layout, on purpose:** the drawing data is kept as `rest`. The layout format cannot describe a field after `rest`, so the last link is only noted in a comment. An editor must update these last 4 bytes too.

Layout: `arthur-research/layouts/13_27.txt`
