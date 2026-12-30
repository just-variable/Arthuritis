# Lines in the level: what belongs together

Built 2026-12-29 (step 2.11 of the roadmap).

**What you see**
- Select something, and lines go from it to everything it is connected to. The arrow points at what is changed. The text says what happens, such as "close door, open door".
- A line has the color that its end has in the logic map: objects blue, detectors red.
- Rules, cutscenes and timers have no place in the level, so the line skips them: it goes from the plate straight to the door. If a rule itself is selected, lines go from what starts it to what it changes.
- Pointing at a box in the logic map puts a ring around the thing in the level. For a rule, around everything it connects. If the thing is outside of the picture, behind you or behind a window, an arrow says where it is.
- The button "Lines in the level" in the toolbar switches the lines off. The rings stay. After a restart the lines are on again.

**Limits, on purpose**
- Nothing in the view moves or changes by itself. Things in hidden sectors get no line, only a count below the selected name ("3 in hidden sectors").
- At most 16 lines, the shortest chains first. The rest is counted ("5 more connections").
- Chains have at most 4 steps, and do not go through things with more than 30 links.
- No lines to the heroes: they move, and half of the level is connected to them.
- Sounds, music and dialogues have no place, so they only show in the logic map.

**Code:** `arthuritis/app/LevelLines.cpp`.

**Checked:** all 16,412 things of the 13 levels with rules, from random places: no errors, at most 0.7 ms per picture. The gate of level 3 with a simulated mouse and pictures. Selecting, searching and pinning still work, and level 3 saves the same 10 files.
