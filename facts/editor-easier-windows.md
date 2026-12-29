# Easier Hooks and Triggers windows

Added 2026-12-27 on branch `arthur-hooks-window` (not committed). Only for Arthur, only for display: names in the game files are not changed.
- Search box in both windows. All words must match, in French, English, type or class name. English words also find the French word from the glossary ("door" finds "porte").
- English name and plain type for every hook and group, for example `Pressure Slab [Pressure plate] s02_mec_Dalle pression`.
- Triggers: a section "In plain words" with WHEN and DO.
- Code: `EditorUI/EnglishNames.cpp`. Data: `resources/Names_Arthur.tsv` (written by `translate_names.py export`), `Types_Arthur.tsv`, `Words_Arthur.tsv`, `Events_Arthur.json`. A build puts them into the program.
- Tested by drawing every trigger, hook and group of all 14 levels.
