# Cameras: where they stand and who uses them

Found 2027-01-02: all 2237 cameras of the 13 levels, and the code of the camera step (0x493070 to 0x493380). Nothing was changed or tried in the game.

## Where the position is

Every camera is an object (category 7) with:
- **a position and a point it looks at**, both in normal level coordinates. Most often the point is less than 5 m away, it only gives the direction.
- field of view in degrees: 70 in 85% of them.
- how far one can see, the fog, and a link to another camera (**inference:** a list of all cameras, so a new one must be put into it).

The position can be shown in the 3D view, and the editor's view can be copied into a camera.

| Class | Count | Kind (from its name and use) |
|---|---|---|
| 7,1 | 1289 | stands still. Most shots of cutscenes: 801 of 1021 |
| 7,10 | 433 | moves along a track while it follows the hero. The normal one while playing |
| 7,6 | 272 | stands still and turns to watch someone |
| 7,4 | 100 | travels along a path |
| 7,12 | 91 | follows behind the hero |
| 7,7 | 39 | follows along a line |
| 7,11 / 7,5 / 7,2 | 13 | special: shooting, mosquito flight |

For 7,4 and 7,10 the track is a separate line object.

## Who uses them

1. **Camera areas (12,8), 1143 of them, while playing.** An area is a box: 6 numbers, the high corner and the low corner. It has 0 to 4 cameras, mostly one. In the box, its camera is used. 0700 and 0701 switch an area on and off.
2. **The camera step (8,23) of a cutscene, 1021.**
3. Single objects, such as the hero cage.

## The camera step

| In the code | Meaning | Basis |
|---|---|---|
| `ckmccbUnk0` | which camera | code |
| `camTransitionDuration` | seconds to glide there, 0 = cut. About half are cuts | code |
| `ckmccbUnk2` | kind of gliding, 0 to 3. Mostly 0 and 1 | inference |
| `ckmccbUnk3` | whom to watch. An actor in the step goes first | code |
| `totalDuration` | how long the shot lasts. Only counts with switch 80 | code |
| step switch 80 | ends after its seconds | code |
| step switch 100 | ends when the camera says it is ready, such as at the end of its path | code |
| dialogue and line of the step | ends after this line, see [how-cutscenes-work.md](how-cutscenes-work.md) | code |

With none of these, the shot stays until another camera step or the end.

## Not known yet

- Areas: what decides if two boxes overlap, and the number that is 1, 999 or 0 (gliding time?).
- A new camera needs its own fog object: [risk-camera-fog-data.md](risk-camera-fog-data.md). Changing an existing one does not.
