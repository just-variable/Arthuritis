# Moving objects (2,231): windmills, signs, hoists

Read from the game code (loading 54B710, every frame 54B9E0) and all 72 objects in the levels, 2026-12-30.

- They move for ever, without triggers: no commands and no events.
- **Turning:** `ckhdoUnk1` is the axis, `dov2` a curve of seconds and degrees, `ckhdoUnk7` how long one round takes. In all 68 with a curve that is the time of its last point. Without a curve, `dov2` is one fixed number (the turning disc of level 9: -5).
- **Sliding:** the same with `dov1`, in metres along the axis. Only the egg bags of level 1 do it.
- `ckhdoMatrix` is the **home place**, the same as the model at the start. The game puts the model there every frame, so it has to follow when the thing is moved. The editor does that.
- `ckhdoUnk8` and `ckhdoUnk9` are for circling around a point (flag 10). No level uses it.
- `arUnkRef` is a ground that turns along. The hoists of level 3 and the disc of level 9 have one, so heroes can probably stand on those.
- Flags: 100, 200 and 400 say that a value is a curve.

## In the editor

71 of 72 can be added, in 13 looks (one is invisible). Checked: added from levels 1, 3 and 9 and removed with nothing left. Not tried in the game yet.
