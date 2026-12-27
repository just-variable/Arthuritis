# What the trigger actions do in Arthur

**Confirmed 2026-12-27** (all 16,044 actions of all triggers, 351 kinds)
- An action sends an event number to a target. Event numbers mean different things per target class.
- The editor knew names for 1,045 of them (timers and counters). With the names below: 8,378.

**Inference** from the names of the triggers that use them. Not tested in the game, except the door. In the editor they are marked "(probably)", in `resources/Events_Arthur.json`.

| Target | Event | Probably | Clue |
|---|---|---|---|
| Trigger group (12,163) | 2200 / 2201 | switch on / off | 2201 goes to the trigger's own group in 904 of 1,564 cases, 2200 in 3 of 944: "off after use" |
| Detector (12,160) | 1100 / 1101 | switch on / off | names of 1100 say "activation" 55 times, "desactivation" once |
| Camera zone (12,8) | 0700 / 0701 | switch on / off | "activation" 252 to 10, "desactivation" 216 to 119 |
| Door (2,101) | 0996 / 0997 | open / close | 61% "ouverture", 89% "fermeture". **Confirmed in the game** on one gate: with 0996 instead of 0997 it no longer closes, see [the test](test-trigger-change-in-game.md) |
| Platform (2,233) | 099F / 099E | switch on / off | 54 to 12, 51 to 18 |
| Sector (12,4) | 1200 | load | 96% "chargement" |
| Heroes (4,5) | 0C07 / 0C08 | start / end of a cutscene | 0C08: 71% "fin" |
| Music (12,187) | 0100 / 0101 | play / stop | weaker |
| Path (12,2) | 0A00 / 0A01 | open / close | weaker |
| Cutscene (12,37) 0500, dialogue (12,61) 2701, camera (1,3) 0603 | | start, start, shake | weaker |

**Unknown, most used:** squad (4,24) 0D00 (874 times, with a number) and 0D02, module (12,26) 0200, character (2,208) 0496 to 0499, sector 1201, start point (12,35) 0202, explosion (12,106) 1B00, linked beacon (2,64) 099B and 099F.
