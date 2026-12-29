# Controls of the 3D view

Changed 2026-12-27 at the user's request, to work like flying in Minecraft. The user calls these improvements cheap and temporary: a new editor is planned for later.

| Input | Camera mode | Cursor mode |
|---|---|---|
| Middle mouse button | to cursor mode | to camera mode |
| Mouse | turns the camera | moves the pointer |
| Left click | selects what is under the crosshair, or drags its arrows | the same with the pointer |
| Hold right mouse | nothing | looks around |
| W A S D or arrow keys | fly, always level | the same |
| Tap W twice and hold | 4 times as fast, until W is released | the same |
| Space / Shift | up / down | the same |
| Escape | to cursor mode | nothing |

- The editor starts in cursor mode. Switching to another program also returns to it.
- E, R and T still choose move, rotate and scale. **Holding Shift no longer means scale**, because Shift flies down. Ctrl still rotates.
- "Cam speed" in the Main window sets the normal speed.
- W used to fly where the camera looks, and only level with Ctrl. Now it is always level.

**Where:** `window.cpp` (`setMouseLook`), `EditorInterface.cpp` (`EditorInterface::iter`). In camera mode the center of the window is given to the arrows as the mouse position, and the ImGui windows get no mouse at all.

**Confirmed** with simulated keys and mouse in level 3: directions, speeds, looking, limits up and down, both modes, selecting and dragging with the crosshair. All 14 levels still draw. Not yet tried by hand.
