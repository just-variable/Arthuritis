# How many textures a model can have

Measured 2027-01-02 in levels 2, 3, 5, 8 and 10 (disc version).

- **Every model has exactly one texture:** 1,493 models, none with more.
- **A thing with several textures is made of several models,** one behind the other (`nextGeo`), up to 7. 365 things are built that way, in all five levels.
- Textures are in lists: one for the whole level (171 to 204 textures) and one for each sector (mostly 12 to 46). Some sectors have none.

- Floors and walls of the game (levels 2 and 5) only use textures without see-through parts, with material settings 0. Level 2 has 64 different ones on them. Most things with see-through textures have other settings, so the editor leaves those textures out.

## Texture brush (built 2027-01-02)
- **In the Terrain window:** Texture, then choose a picture. On hills it paints what is in the circle. On a flat ground one click changes a whole side. "Same as the floor" paints back.
- On a hill with vertical sides, pointing at a side paints only sides, and pointing at the top only the top. A vertical side is painted from top to bottom.
- **Texture size:** metres until it repeats, 1 to 20.
- The list shows textures of the open level, first only those on floors and walls. A texture of another sector is copied into the texture list of the sector of the hill. It stays there when it is not used any more.
- It stays when a ground is resized, when it becomes a hill, and when hills join. Where Smooth lets a side grow, the new part has the texture of the floor: paint after smoothing.
- **Borders blend** over about 2 m, also at the foot of the hill, where it goes over into the floor. Flat grounds are painted side by side, without blending. Hills painted with the first version of the brush are changed when the level is opened.
- **Limits:** the floor itself and things of the game cannot be painted.

**How it is stored**
- One model (0,10) with its own material (12,175) for each texture and size, behind each other (`nextGeo`), all named like the hill.
- The size is kept in a field of the material inside the model that RenderWare does not use (`unused`): 0x5458 in the upper half, centimetres in the lower half. So no extra file is needed.
- **Blending, done like in the original levels:** every square keeps its own texture in a solid model. The texture of its neighbours comes again as a thin layer 1 cm above, in a model of its own, that fades out. How strong it is at a corner is stored in the alpha of the corner color. These layers have 0x5459 (or 0x545A for the floor) in the field above.
- In levels 2, 3, 5 and 8 such layers are mostly 1 to 2 cm above the ground below. They are about as often before as after it in the chain, so the order in the chain does not matter.
- The model must also be **marked** as see-through, or the game draws the layer solid: [see-through models](see-through-models.md).
- Code: `blend`, `blendOldPiles`, `split`, `setParts`, `partsOfTerrain`, `paintSide`, `bringTexture` in `Terrain.cpp`; `readLooks`, `paintLook`, `pictureWindow` in `Matter.cpp`.

**Checked on copies:** hills, towers, grounds, resizing, smoothing, joining, turning, undo, saving and opening again, 1,200 random steps with 117 times painting, and two people editing together. **Painted hills with soft borders work in the game** (confirmed 2027-01-02).
