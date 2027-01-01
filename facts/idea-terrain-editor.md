# Idea: a terrain editor with balls of matter

Wish of the user, 2027-01-01. The first three steps of the order below are built, and smoothing, see [terrain](terrain.md). The rest is an estimate.

**The wish:** a Ball tool drops balls of matter that fall, pile up and join into one object, and can also erase. A Ground tool makes flat square grounds, also high up. Textures and types come later, more tools as we go.

**Opinion: feasible.** The editor can already add a floor with a picture, solid ground, walls and a walking map ([adding a sector](adding-a-sector.md), [walking maps](walking-maps.md)).

**How it could work**
- **Built in another way:** one height for every point instead of a 3D grid, and no extra file. That is simpler and behaves like sand. Caves would need the 3D grid.
- The matter is a 3D grid of "how full is this spot". A ball adds to it, the eraser takes away. The smooth skin is computed from the grid (marching cubes or surface nets). Caves and overhangs are possible.
- Falling needs no physics engine: the ball drops straight down until it touches something.
- The game only gets the finished result: a visible model, a ground (12,18) and a walking map.
- The grid does not fit in the game files. It needs its own file next to the level, or the hill cannot be reshaped later.
- Small libraries could help: FastNoiseLite (rough surfaces), meshoptimizer (fewer triangles). Check their licences before use.

**Limits and risks**
- A ground counts its triangles and corners with 16 bits, so at most 65,535 each ([grounds](world-grounds-and-walls.md)). Big terrain must be split into pieces.
- All ground triangles in level 3 face up. Steep sides probably need invisible walls, made by the editor.
- Slopes and walking maps were measured, see [terrain](terrain.md).
- **Unknown:** how steep a slope heroes can walk, how walking maps deal with several floors, what the ground flags mean (sound of steps, slippery, deadly), the light of new models, soft changes from one texture to another, how many triangles the game can take.

**Suggested order:** 1. Ground tool. 2. A test hill made by script, tried in the game. 3. Ball tool and eraser. 4. Textures, smoothing, ground types. 5. Caves and overhangs.
