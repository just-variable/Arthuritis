# Windows on another screen

Built 2026-12-28 for step 2.4. Every Arthuritis window can be dragged out of the program.

**How to use it**
- Drag a window by its title past the edge of the program. Drag it back in to put it back.
- "Reset windows" in the toolbar puts everything back to its first place.
- "Large" in the logic map fills the screen the map is on, when the map is outside.
- Outside windows stay in front of the program and are minimized together with it.
- Places are saved in `arthuritis-windows.ini` next to the program, also the place of the program itself. They are saved when it closes too.
- If a window would be on a screen that is missing, it comes back into the program.

**How it works**
- ImGui "viewports", with our own part for SDL2 and Direct3D 9 in `imguiimpl.cpp`, `window.cpp` and `renderer_d3d9.cpp`. Every outside window has its own swap chain.
- **ImGui positions stay relative to the program window,** (0, 0) is its top left corner. Normally viewports use screen positions, but then all older code with fixed positions would break. When the program moves, the outside windows are asked for their new relative place.
- Direct3D cannot reset while extra swap chains exist. They are released before and created again after.
- With more than one window open, SDL does not send its quit message when the program is closed. The close message of the main window is used instead.
- For the window under the mouse, Windows itself is asked. The guess of ImGui is wrong when an outside window lies over the program.

**Checked, with simulated mouse and one screen:** drag out and back, half outside, typing and clicking outside, large and small, moving, resizing, maximizing and minimizing the program, restart, a missing screen (faked in the file), reset, Alt+F4 on a window. All 14 levels open, and level 3 saves the same 10 files.

**Tried on a real second screen (2026-12-28):** windows pop out to it and work properly.

**Known problem, for later:** resizing sometimes gets stuck. The cause is not known yet. To find out: does it happen only on the second screen, which edge or corner is dragged, and do the two screens have different scaling?

**Not checked yet:** screens with different scaling.
