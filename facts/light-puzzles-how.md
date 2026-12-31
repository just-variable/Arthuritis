# Light puzzles: how they work, and adding them

Read from the game code, 2026-12-30. In which levels they are: [light-puzzles-where.md](light-puzzles-where.md).

**Status:** ray, receptacle and fixed mirror can be added and removed in the editor. All file tests pass. **A new ray, fixed mirror and receptacle work in the game** (confirmed by the user, 2026-12-30). The mirror that heroes can turn is there too and also works in the game: [turning-mirror.md](turning-mirror.md).

## How the game does it (confirmed in the code)

- A ray shines along the "up" direction of its model.
- It does not follow links. Each frame it looks at all receptacles and mirrors of the level and takes the nearest one that it passes **closer than its radius** (1 m, in the treasure room 2 m). Walls, grounds and other things in between stop it. The longest way is 150 m.
- A receptacle or mirror switches on after the ray stayed on it for some seconds (`lightDelay`: 0.5 to 5).
- **Fixed mirror:** the ray has to come from the front, within an angle (45 or 90 degrees). If the mirror has a target (`mirrorAim`), it sends the light there. Without one it reflects like a real mirror. All 9 fixed mirrors of the game have a target, so the real reflection is only known from the code.
- A fixed mirror has two rays of its own, so two rays can come in.
- **Receptacle:** flag 0x20 means that it stays on for good (level 5, "usage unique"). Without it, it goes off when the ray is gone (level 8, "usage multiple").
- Commands: ray 0998 on, 0999 off. Receptacle 0999 off and take no more light, 0998 take light again.
- Events of all three: the first one is "gets light" (or "goes on"), the second one "loses it". The names of the game's own triggers say the same.
- A ray shines from the beginning if `rayStart` is not 0 (bits 0 and 1).

## What stops the light

- Solid grounds, and the **invisible walls** of grounds.
- **A closed gate stops it**, also where no gate can be seen: its invisible wall is higher than the model (9.5 m for a gate of 8.5 m).
- **Trap, seen in the game:** a gate stood between the mirror and the receptacle that opens it. The receptacle never got light, so the gate never opened. After moving the gate it worked.
- From the game code: a wall stops light from one side only (462150, 466280). Gates have walls that face both ways. A ground that is switched off (second flag word, bit 1) does not count.
- Idea for puzzles: a gate that blocks a ray until it is opened in another way.

## The shared part (6,7)

- One for each level with light things. It draws the rays, with ten fog effects and one glow: at most **ten rays** can be seen at once.
- It is in the list of the group of all mechanisms (4,6).
- Its effects must be in the **common part** of the level, not in a sector. Numbers of 3D nodes are the same in every sector, and this part cannot say which sector it means.

## Adding them

- Where to look: Add window, "Light puzzles". Code: `AddThings.cpp`, `Light.cpp`.
- The first light thing brings the shared part along, the last one takes it away again.
- New effects in the common part change the numbers of fogs, glows, particle models and materials in all sectors. The editor corrects its links, but not those in types that are still raw bytes. Checked in 12 levels: no raw bytes link to these four types.
- Heroes and the camera notice a receptacle or mirror through collision pairs. They are copied too, with the heroes of the open level.
- Light leaves and arrives 1 m above the floor, so things on the same floor fit together.
- The editor draws the way of the light as a yellow line, by the same rules. It is a calculation: moving things can stop the ray later in the game.
- The line stops at invisible walls and counts every gate as closed. Details names the gate that is in the way.
- Checked with the rays of levels 5, 8 and 13. One ray in level 13 now ends at a movable ground, 4 m before its receptacle. Probably that thing is moved away in the game first (**not checked**).
- From a mirror that heroes can turn, the line goes straight to the front, as at the start of the level.
- The three receptacles of the treasure room (level 13) are not offered: they are parts of that room, almost without a model.

## Glow in the 3D view

- A model with both flags 0x208 is a light effect (checked by the names of about 630 models in four levels). The editor now draws these see-through. Before, they were black shapes.
