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
| Platform (2,233) | 099F / 099E | back to the start / to the end of its path | **Corrected 2026-12-29** from the game code, before: on / off |
| Sector (12,4) | 1200 / 1201 | load and remove the old one / wait until it is loaded | **Confirmed in the game code**, see [how-loading-works.md](how-loading-works.md) |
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
| Squad (4,24) | 0D02 | 164 | bring the missing enemies of kind number, at once | **Code and data:** the number is a kind of enemy of the fight zone in 164 of 164 cases. Not a list of respawn times, as was written here before. See [squad-commands.md](squad-commands.md) |
| Explosion effect (12,106) | 1B00 | 149 | play at an object | The value is always an object |
| Character (2,208) | 0497 | 144 | start moving | Names, and the order show, 0499, 0497 in 45 triggers |
| Particle sequencer (2,251) | 0900 | 142 | play sequence number | Weaker. Values are 1, 2 or 3 |
| Linked beacon (2,64) | 099F | 133 | call the companion to this beacon | **Corrected 2026-12-29** from the game code, before: switch on |
| Moustik (2,11) | 0928 | 124 | set speed to a number in a list | Names: a word for speed in 109 of 124 |

Also named, all from trigger names: character 0496 (on or off) and 0499 (back to the start), squad 0D07 (remove enemies), sector 1201 (safety step after loading, 117 of 118), enemy group 1305 (fight mode), sound 0100 (play), breakable object 0901 (destroy) and 099E (remove quietly), particles 1B01 (play at an object).

**Speeds of Moustik in level 6:** 0 normal, 1 slow, 2 fast, 3 very fast, 6 very slow. Level 3 uses its own list with numbers up to 23.

**From the program code:** 0202 to a start point really makes it the current one, and **0203 travels to it**, also to another level. See [levels-how-the-game-picks-one.md](levels-how-the-game-picks-one.md).

**Still unknown:** see [unknown-commands-effort.md](unknown-commands-effort.md).

**From the program:** the file has no names of actions, but its code shows what an action does. See [game-code-command-handlers.md](game-code-command-handlers.md).

## 79 more names, read from the game code (2026-12-29)

The 80 most used unknown commands were looked up in the code of the game and compared with the names of the rules. None of these was tried in the game, so all end with "(probably)" in the editor.

- **strong** (56): the code shows the effect, and it fits the names of the rules or a text of the game.
- **good** (22): the code shows what is changed, but part of the wording comes from the rules.
- **weak** (1): the code only shows that a switch is set.

| Target | Command | Uses | Name | Sure | Evidence |
|---|---|---|---|---|---|
| Camera on a track (7,10) | 0600 | 86 | Choose how fast the look point moves ahead (used by 0601) | good | Picks an entry of a list of speeds, used when 0601 follows |
| Camera on a track (7,10) | 0601 | 91 | Move the look point ahead (+) or back (-) | good | Distance along the view direction. Values 5 and -5 when a gate opens on one or the other side |
| Camera on a track (7,10) | 0603 | 74 | Set height of the look point | good | Added to the height of the point the camera looks at |
| Camera on a track (7,10) | 0604 | 17 | Choose how fast the camera height changes (used by 0605) | good | Same list of speeds as 0600, used by 0605 |
| Camera on a track (7,10) | 0605 | 92 | Set height of the camera | good | Added to a reference height, then limited. One pair of rules ("plonge", "contre-plonge") seems to say the opposite |
| Camera on a track (7,10) | 0607 | 80 | Move the camera along its track (+ or -) | good | Added to the position on the track. 3 and -3 look to one or the other side |
| Linked beacon (2,64) | 0997 | 16 | Stop this beacon | good | Ends the current use and lets the companion go |
| Linked beacon (2,64) | 099B | 107 | Switch off this beacon | strong | Clears the "allowed" switch and stops the companion if it is in use |
| Linked beacon (2,64) | 099C | 90 | Switch off this whole chain of beacons | strong | Same as 099B, for all beacons before and after it too |
| Linked beacon (2,64) | 099D | 49 | Switch on this beacon | strong | Sets the "allowed" switch |
| Linked beacon (2,64) | 099E | 30 | Switch on this whole chain of beacons | strong | Same as 099D, for all beacons before and after it too |
| Linked beacon (2,64) | 09A0 | 43 | Play step number | strong | Only accepts 1 up to the number of steps of the beacon. Rules "seq01" to "seq07" send 1 to 7 |
| Hero (2,10) | 0C3A | 17 | Send companion to a marker | strong | Not for the leader. Stores the place to walk to. The tracker manager sends it too |
| Hero (2,10) | 0C3B | 53 | Companion follows again | strong | Clears "wait" and other orders. Rules: "Tracker_suit_Leader" |
| Hero (2,10) | 0C3D | 26 | Move companion to a marker at once | strong | Teleports, not for the leader. Rules: "teleport du copain" |
| Hero (2,10) | 0C41 | 51 | Companion waits here | strong | Same as 0C3B, but sets the "wait" switch |
| Hero (2,10) | 0C44 | 18 | Bring companion to the leader at once | good | The game tries to place the companion near the leader until it works. Rules: safety step after loading |
| Hero (2,10) | 0C45 | 36 | Make this hero the leader | strong | Calls the switch of heroes with this hero. Rules: "switch_selenia" |
| Hero (2,10) | 0C47 | 22 | Special mode for the Moustik flight on | weak | Sets a switch that changes one hero move. All rules are starts of Moustik parts, 0C48 (clears it) comes at the end |
| Hero (2,10) | 0C4B | 18 | Pause the countdown of the hero | good | Holds a countdown that has a bar on the screen. 0C4C lets it run again. Probably the grip while climbing |
| Fight zone (4,95) | 0D01 | 76 | Send enemy wave number | strong | The value picks an entry in a list, enemies are added to a squad. Rules say start of fight, spawn, attack left or right |
| Fight zone (4,95) | 0D04 | 21 | Switch off fight zone | strong | Takes the zone out of the active groups. Rules: "Desactivation_FightZone" |
| Fight zone (4,95) | 0D06 | 27 | Move enemies to another squad, transfer number | strong | Lowers the count of one squad and raises the other. Rules: "Transfert", "Tracker -> Main" |
| Fight zone (4,95) | 0D09 | 17 | Lower the difficulty by | strong | Subtracts, not below 0. Rules: "Decrementation_Difficulte" |
| Fight zone (4,95) | 0D0B | 17 | Set the difficulty back to 0 | strong | Sets the same number as 0D09 to 0 |
| Moustik (2,11) | 092A | 34 | Camera in front of Moustik | strong | Leaves the circling view, angle 0. Rules: "frontal" |
| Moustik (2,11) | 092B | 24 | Camera behind Moustik | strong | Angle 180 degrees. Rules: "arriere" |
| Moustik (2,11) | 092C | 19 | Camera to the left of Moustik | strong | Angle -90 degrees. Rules: "gauche" (left) |
| Moustik (2,11) | 092D | 25 | Camera to the right of Moustik | strong | Angle 90 degrees. Rules: "droite" (right) |
| Moustik (2,11) | 0931 | 29 | Lock (1) or free (0) the controls of Moustik | strong | The game checks this switch before it takes the input. Rules: death scene 1, "Reactivation_Controles" 0 |
| Moustik (2,11) | 0933 | 23 | Failure mode on (1) or off (0) | good | Rules: "Mode echec ON" 1, "OFF" 0. With 1 the code starts an extra reaction of Moustik, which one was not read |
| Cage (2,28) | 0997 | 27 | Cage arrives (start of the fight) | strong | Changes to the state that shows the cage and plays its arrival. Rules: start of fight |
| Cage (2,28) | 0998 | 25 | Cage leaves (end of the fight) | good | Changes to another state. That the cage leaves comes from the rules: "Plus_d_ennemi", end of fight |
| Cage (2,28) | 099A | 25 | Show cage | good | Shows all its parts. 0999 hides them. Nearly always sent together with 0997 |
| Cage (2,28) | 099B | 26 | Pause cage timer | strong | While on, its time does not count. Sent at the start of cutscenes |
| Cage (2,28) | 099C | 30 | Continue cage timer | strong | Undoes 099B. Rules: "Relance_Timer_Cage" |
| Camera beacon (2,22) | 0700 | 55 | Switch on camera beacon | strong | Sets the on switch |
| Camera beacon (2,22) | 0701 | 72 | Switch off camera beacon | strong | Clears the on switch |
| Tracker manager (2,61) | 0996 | 43 | Switch on tracker manager | strong | Sets the on switch |
| Tracker manager (2,61) | 0997 | 63 | Switch off tracker manager | strong | Clears the on switch and lets all companions follow again (sends them 0C3B) |
| Particle sequencer (2,251) | 0901 | 58 | Move the particles to a marker | strong | Puts the running sequence at the place of the marker |
| Particle sequencer (2,251) | 0902 | 39 | Stop the particles | strong | Stops and hides all particles of the sequence. The value is not used |
| Mogoth (2,40) | 099F | 35 | Put Mogoth at a stop | strong | The value is looked up in its list of stops. Rules: "Restart_SP_mogoth" |
| Mogoth (2,40) | 09A2 | 30 | Obstacle camera on (0 or 1 = side) | strong | Uses a second set of camera settings, the value picks the side. Rules: "Activation camera obstacle" |
| Mogoth (2,40) | 09A3 | 26 | Obstacle camera off | strong | Clears the same switch |
| Breakable object (2,102) | 0900 | 27 | Make it whole again with effects | good | Same as 0902, but with its particles and animation |
| Breakable object (2,102) | 0902 | 58 | Make it whole again | strong | Restores the hits it can take, shows it and makes it solid. Rules: "Reinitialisation_Planches", "Apparition" |
| Particle settings (12,131) | 1B00 | 26 | Play these particles at a marker | strong | Copies position and direction of a marker once |
| Particle settings (12,131) | 1B02 | 48 | Stop these particles | strong | Ends the running effect. Rules: "Arret", "Fin" |
| Debris shower (2,73) | 0996 | 28 | Start debris shower | strong | Sets the on switch and picks the first pause |
| Debris shower (2,73) | 0997 | 38 | Stop debris shower | strong | Clears the on switch. Rules: "Stop_pluie_de_debris" |
| Blur effect (12,10) | 1B00 | 59 | Start blur | strong | Creates the effect of this class (blur). Rules: "Blur" |
| Cutscene step: pause (8,29) | 0500 | 54 | Start this cutscene step (pause) | good | Starts the step if its cutscene is running |
| Music area (12,189) | 1100 | 22 | Switch on music area | strong | Same code as detectors |
| Music area (12,189) | 1101 | 24 | Switch off music area | strong | Same code as detectors |
| Sentinel (2,26) | 0996 | 19 | Sentinel arrives along its path | good | Starts moving to the end of its path. Rules: "Insertion_sentinelle" |
| Sentinel (2,26) | 099A | 26 | Show sentinel | strong | Makes it visible and active. 099B hides it |
| Group of the heroes (4,5) | 0C06 | 45 | Forbid (1) or allow (0) switching heroes | strong | Sets a switch the game checks before a switch. Rules: "switch interdit" 1, "switch autorise" 0 |
| Cutscene step: walk a path (8,5) | 0500 | 23 | Start this cutscene step (walk a path) | good | Starts the step if its cutscene is running |
| Cutscene step: walk a path (8,5) | 0501 | 19 | Stop this cutscene step (walk a path) | good | Ends the step if it is running |
| Mul-Mul informer (2,37) | 0996 | 41 | Start the Mul-Mul informer | good | It becomes visible and starts its animation, if it is not already running |
| Moving platform (2,233) | 099A | 17 | Stop platform | strong | Ends the movement where it is. Rules: "Stop_PFM" |
| Moving platform (2,233) | 099D | 23 | Move back and forth without stopping | strong | At each end it turns around, after its pause |
| Screen flash settings (12,92) | 1B00 | 38 | Flash the screen | strong | Creates the effect of this class (flash) |
| Simple detector (12,156) | 1100 | 37 | Switch on detector | strong | Same code as the known detectors (12,160) |
| Dialogue (12,61) | 2702 | 35 | Stop dialogue | strong | Removes it from the dialogue player, also when it is waiting |
| Game manager (12,22) | 2671 | 16 | Show call for Arthur, seconds | strong | Shows it for that time, 0 ends it. Rules: "Appel Arthur". 2672 is Selenia, 2673 Betameche |
| Game manager (12,22) | 2690 | 17 | Show message number | strong | The value is the number of a text: 3047 is "Skill unlocked", 1294 is "Extra time!" |
| Cutscene step: lock or unlock (8,36) | 0500 | 31 | Start this cutscene step (lock or unlock) | good | Starts the step if its cutscene is running |
| Slow motion (12,153) | 1B00 | 30 | Start slow motion | strong | Creates the effect of this class (time scaling). Rules: "Bullet_Time" |
| Cutscene (12,37) | 0501 | 28 | Stop cutscene | strong | Ends the running cutscene and all its steps |
| Drawer bridge (2,45) | 0996 | 24 | Open drawer bridge | strong | Changes its state to opening. Rules: "Ouverture pont tiroir" |
| Main camera (1,3) | 0604 | 21 | Stop all camera shakes | good | Empties the list that 0603 fills |
| Rolling barrel (2,256) | 0997 | 21 | Switch off rolling barrels | strong | Clears the on switch that 0996 sets |
| Pool of crumbling platforms (4,20) | 0997 | 21 | Stop making crumbling platforms | strong | The group no longer creates new ones |
| Cutscene step: camera (8,23) | 0501 | 21 | Stop this cutscene step (camera) | good | Ends the step if it is running |
| Object moved by a cutscene (2,83) | 0996 | 19 | Start its movement | good | Shows it moving with its own animation. Rules: things that fall or collapse |
| Explosion effect settings (12,106) | 1B02 | 17 | Play this effect at an object or character | strong | Like 1B00, but takes the place from the model of the object. 1B00 takes it from a marker |
| Group of pressure stones (2,13) | 0996 | 16 | Release companions from the plates | strong | Sends 0C3B to every companion on a plate. Rules: "Relacher les trackers des dalles" |

**Left unknown:** sentinel (2,26) 099C, 18 uses. The code only sets a switch, and nothing that reads it was found. The rules are named both "Stop kill ON" and "Stop kill OFF", so they do not help.

## Earlier names that the code does not fully support

**Corrected in `Events_Arthur.json` on 2026-12-29**, after a second check. Rules with "Aller" (there) only send 099E (6 of 6), rules with "Retour" (back) only 099F (14 of 14). Not tried in the game.

| Target | Command | Name before | The code says |
|---|---|---|---|
| Platform (2,233) | 099E | Switch off platform | move to the end of its path and stop there |
| Platform (2,233) | 099F | Switch on platform | move back to the start of its path and stop there |
| Linked beacon (2,64) | 099F | Switch on this beacon | call the companion over from the beacon it is using now. It does nothing if this beacon is not allowed (099D) |

For the platform the rules agree with the code: "Aller_nenuphare" (there) sends 099E, "Retour_nenuphare" (back) sends 099F.

**Confirmed by the code** (the earlier name fits): trigger group 2200 and 2201, door 0996 and 0997, camera zone 0700 and 0701, path 0A00 and 0A01, dialogue 2701, squad 0D00, game step 0200, character 0497, 0498 and 0499.

**Also seen in the code, not in the 80:** platform 099C starts again from the beginning each time it reaches the end. Sentinel 099B hides it. Cage 0999 hides it. Hero 0C48 and 0C4C undo 0C47 and 0C4B. Hero 0C39 moves any hero to a marker at once, 0C3C only the leader. Game manager 2672 and 2673 show the call for Selenia and Betameche. Fight zone 0D05 switches it on, 0D08 raises the difficulty. These have no name in the editor yet.
