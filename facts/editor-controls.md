# Controls of the 3D view

Changed 2026-12-27 at the user's request, to work like flying in Minecraft. The user calls these improvements cheap and temporary: a new editor is planned for later.

| Input | Camera mode | Cursor mode |
|---|---|---|
| Middle mouse button | to cursor mode | to camera mode |
| Mouse | turns the camera | moves the pointer |
| Left click | selects what is under the crosshair, or drags its arrows | the same with the pointer |
| Hold the white dot of the arrows | holds the object: it comes close and flies along, until the button is let go | drags it across the screen |
| Mouse wheel while holding | closer or further | nothing |
| Hold right mouse | nothing | looks around |
| W A S D or arrow keys | fly, always level | the same |
| Tap W twice and hold | almost 6 times as fast (120 instead of 21 per second), until W is released | the same |
| Space / Shift | up / down | the same |
| Space twice | [walk](walk-mode.md) or fly | the same |
| Escape | to cursor mode | nothing |

- The editor starts in cursor mode. Switching to another program also returns to it.
- E, R and T still choose move, rotate and scale. **Holding Shift no longer means scale**, because Shift flies down. Ctrl still rotates.
- "Cam speed" in the Main window sets the normal speed.
- W used to fly where the camera looks, and only level with Ctrl. Now it is always level.

**Holding objects (2026-12-28, at the user's request)**
- Before, the dot dragged the object across a flat, invisible screen. While flying or turning, the line of sight met that screen extremely far away, so the object went there.
- Now the object is attached to the camera. Its distance is 2.5 times its size plus 1, at least 4, and never more than where it was when it was grabbed.
- A click on the dot without moving changes nothing. The arrows still move an object along one direction, also from far away.
- Works for everything that has arrows, such as objects and detectors. Code: `startCarrying` and `carrySelection` in `EditorInterface.cpp`.
- Only the selected 3D object moves. The second leaf of a double door and the invisible ground of an object stay where they are.
- **Probably** (not tested in the game): the object still belongs to its old sector, so it may be missing when that sector is not loaded.
- Fixed on the way: objects that are part of a bigger one had their arrows in the wrong place when they were selected in the map or a list.

**Checked:** about 240 objects in 6 levels with simulated mouse and keys, and a moved door only changes its position in the saved file.

**Where:** `window.cpp` (`setMouseLook`), `EditorInterface.cpp` (`EditorInterface::iter`). In camera mode the center of the window is given to the arrows as the mouse position, and the ImGui windows get no mouse at all.

**Confirmed** with simulated keys and mouse in level 3: directions, speeds, looking, limits up and down, both modes, selecting and dragging with the crosshair. All 14 levels still draw. Not yet tried by hand.
