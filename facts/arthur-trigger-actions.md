# What the trigger actions do in Arthur

**Confirmed 2026-12-27** (all 16,044 actions of all triggers, 351 kinds)
- An action sends an event number to a target. Event numbers mean different things per target class.
- The editor knew names for 1,045 of them (timers and counters). With the names below: 11,168 (70%).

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
| Dialogue (12,61) | 2701 | start | Fits the [voice line test](test-condition-change-in-game.md): the trigger does nothing else, and the line stopped when it no longer fired |
| Cutscene (12,37) 0500, camera (1,3) 0603 | | start, shake | weaker |

## The ten most used actions that had no name (step 1.7 of the roadmap)

None of these was tried in the game yet. "Data" means that a number or name in the files supports the meaning.

| Target | Event | Uses | Meaning | Evidence |
|---|---|---|---|---|
| Squad (4,24) | 0D00 | 874 | switch to state number | **Data, strong:** the number is a valid index in the squad's state list (`phases`) in 874 of 874 cases, and in no other list. Conditions of squads are named "... est l'etat courant" (is the current state) |
| Module (12,26) | 0200 | 488 | mark game step as finished (1) or not (0) | Data: the only property of modules in conditions is "Est fini" (is finished) |
| Character (2,208) | 0498 | 487 | show (1), hide (0) | Names: "start" words 155 of 247 for 1, "end" words 175 of 240 for 0. There is a property "Personnage Anime visible" |
| Start point (12,35) | 0202 | 239 | make it the current start point | Data: its property in conditions is "Point de spawn courant" (current start point) |
| Squad (4,24) | 0D02 | 164 | use list of respawn times number | **Data, strong** for "number in a list": valid in 164 of 164 cases, for lists of only 1 to 6 entries (`ogThings`). **Inference** for "respawn times": the entries look like seconds, for example 3600 60 40 25 15 |
| Explosion effect (12,106) | 1B00 | 149 | play at an object | The value is always an object |
| Character (2,208) | 0497 | 144 | start moving | Names, and the order show, 0499, 0497 in 45 triggers |
| Particle sequencer (2,251) | 0900 | 142 | play sequence number | Weaker. Values are 1, 2 or 3 |
| Linked beacon (2,64) | 099F | 133 | switch on | Weaker. "Start" and "activation" 57 times, words for "off" 26 times |
| Moustik (2,11) | 0928 | 124 | set speed to a number in a list | Names: a word for speed in 109 of 124 |

Also named, all from trigger names: character 0496 (on or off) and 0499 (back to the start), squad 0D07 (remove enemies), sector 1201 (safety step after loading, 117 of 118), enemy group 1305 (fight mode), sound 0100 (play), breakable object 0901 (destroy) and 099E (remove quietly), particles 1B01 (play at an object).

**Speeds of Moustik in level 6:** 0 normal, 1 slow, 2 fast, 3 very fast, 6 very slow. Level 3 uses its own list with numbers up to 23.

**From the program code:** 0202 to a start point really makes it the current one, and **0203 travels to it**, also to another level. See [levels-how-the-game-picks-one.md](levels-how-the-game-picks-one.md).

**Still unknown, most used:** linked beacon 099B (107) and 099C (90), camera settings of the airlocks (7,10) 0600 to 0607, fight zone 0D01 (76), breakable object 0902 (58), tracker manager (2,61) 0996 and 0997.

**No help from the program:** `GameModule.elb` contains class names, but no names of actions.
