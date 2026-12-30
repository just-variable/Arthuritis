# Commands with a name that were shown as unknown

**Found and fixed 2026-12-29**
- Five commands had a name in `resources/Events_Arthur.json`, but the editor showed "Unknown action": game module 0200, start point 0202 and 0203, explosion effect 1B00, particles 1B01.
- **Cause:** the editor cannot read the contents of some types. For those, `CKUnknown::getClassHierarchy` in `KObject.cpp` did not even say which type it is, so the name was never looked up.
- **Fix:** it now returns its own type. New names for such types work too.
- **Checked** in the 13 levels with rules: 12,143 of 16,044 uses have a name, before 11,168. No other name changed. Level 3 still saves the same 10 files.
