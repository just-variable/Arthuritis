# Spawn places: where enemies come from

Read from the game code and the levels on 2026-12-31. **Works in the game** (confirmed by the user the same day). The user had seen that new enemies stood on the sword, and that the game has red spheres where enemies come from.

## The red spheres

- They are beacons of the kind "Enemy" (38, group "Ennemis"). 180 of the 182 in the game lie exactly on a spawn place or a wave place of a fight. The other two are in level 8.
- **The game does not read the beacons for this.** It reads the list of places in the fight zone (`spawnPoints`: place, direction, one byte). A few places in levels 8, 10, 12 and 13 have no beacon.
- The editor draws its own red spheres for new fights and adds no beacons.

## How the game chooses a place (4C6860, 4C6C70)

1. It makes a list of the places that are open now, depending on the byte (see below).
2. Places that the squad may use come first. **Every squad has a list with one yes or no for each place** (`ogBytes`). The number is the same as the number of places in all original squads checked.
3. From those it takes the one that was not used for the longest time. A used place gets 3 more seconds.
4. The enemy appears there, moved by a small random distance, and walks to its place in the formation.
5. **If no list has been made yet, the enemy appears in the formation**, so at the sword.

## The byte of a place

| Part | Value | Meaning |
|---|---|---|
| lowest 3 bits | 0 | always open |
| | 1 | only when the camera does not see it |
| | 2 | only when it is far enough away and its direction fits |
| | 3 | 1 or 2 |
| | 4 | only when the camera sees it (key carriers) |
| the rest (divided by 8) | 0 | the enemy is simply there |
| | 1 | comes up out of the ground (no original place uses it) |
| | 2 | drops down from above. The place is up in the air |
| | 3 | walks in its direction until it is on a walking map |

So 16 = drops from above, 17 = the same, but only when not seen. If no place is open, the game takes any.

## Why they stood on the sword

- Our start trigger sent 0D02 (bring all at once). At that moment no list of open places exists, so they appeared in the formation. That squads are updated before the zone is a conclusion from what the user saw, not read in the code.
- Without 0D02, the normal way brings them: one after the other, 1 second apart, at the spawn places. New fights do that now.
- Second mistake: the yes or no list of the squad was not made longer when a fight got more places.
- **Still so:** when the leading hero leaves the border and comes back, the game puts the enemies into the formation at once (4BF2E0). They stand around the sword then.

## In the editor

- New fights get 4 places, up to 10 m from the sword, only where enemies can walk. None behind a locked gate.
- Click a red sphere to choose it, then move it like everything else. It sticks to the floor when carried, Alt places it freely. Delete removes it, Alt+C copies it. The last one cannot be removed.
- Details of the fight: list of places, "From above" (the sphere goes up 8 m), "Add a spawn place", "Only where the player does not look".
- Moving the sword moves its places along. Up to 12 places.
- Key carriers come at the first place on the floor.
- Older fights: "Repair this fight" gives them the 4 places and takes 0D02 out of "Fight starts".
- Only for new fights. The places of original fights cannot be moved yet.
- Code: `spreadPlaces`, `placesChanged` in `arthuritis/app/AddThings.cpp`, `placesList` in `Fight.cpp`, `spots` in `ArthuritisShell.cpp`, `SpotSelection` in `EditorInterface.cpp`.
