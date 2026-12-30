# Rule groups are on or off at the start of a level

Found 2026-12-29. Rule groups are (12,163), the folders of the triggers.

- **Inference, strong:** the lowest two bits of `flags` say if the group is on (3) or off (0) at the start. In all 2,135 groups both bits are the same.

| Commands the group gets from rules | Starts on | Starts off |
|---|---|---|
| none | 853 | 116 |
| only "switch off" | 480 | 12 |
| only "switch on" | 7 | 68 |
| both | 207 | 392 |

- The other bits look like leftovers from memory, such as `deadc0d3`.
- The group of a whole sector is off at the start and is switched on when the hero gets there. (Inference)
- Detectors (12,160) are similar: `dbFlags` 71 is the normal value. The 88 detectors with 41 or 441 probably start off: 60 of them get "switch on" from a rule, against 51 of the 1,222 others. (Inference)
- **Not tested in the game.**
- For new rules: put them into a group that is on, or switch the group on.
