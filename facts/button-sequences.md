# The button sequence that beats a brute

Found and built 2026-12-31, after the user saw in the game that a brute from the editor could only be hit. **Confirmed in the game by the user the same day:** the brute works properly now.

## In the game (from the user)

1. Hit the brute until its eyes are yellow.
2. An icon of the special action button appears above its head. The hero jumps on it.
3. Press the shown buttons in the right moment: this takes out one arm. A second hero does the other arm.
4. The third sequence is different: punches in the face until it faints.
5. A round-bash finishes it.

## How it works (confirmed in the data and the code)

- All of this is in one object: the **sequence manager** (2,99). It holds the steps (29), hero animations, sounds, a moving camera ("MayaCamera"), the button icon ("InputIconNodeFx") and three effects.
- **A fight has two places for it** in the enemy group (4,94): `moreLinks[0]` for flying enemies, `moreLinks[1]` for brutes. In all 10 levels with fights, exactly the fights with that enemy have it.
- The game wakes it when the fight starts (4C1D30). The brute asks for it (4CDCC0, 4D3B96). **If the place is empty, the game skips it without a word.** That was the mistake in new fights.
- Every level with one also has a sleeping twin ("_000", "_001") that nothing links to. It is not needed for the copy.
- Two events are known: a new sequence has started, the sequence is over. Level 3 uses them for its lesson ("Neutralisation phase 03 OK").

## In the editor

- A fight with a brute gets a copy of the one of the level, with its own camera, icon, animations and sounds in the last sector. One for all new fights. It goes with the last brute.
- Class: `CKHkArSequenceMgr` in `GameClasses/CKGameOG.h`. Code: `sequenceForBrutes` in `arthuritis/app/AddThings.cpp`.
- Fights made before: button **"Repair this fight"** in Details. It replaces "Wake them up" and "Stop carrying" and does all of it.
- Checked: the copy equals the original part by part, in the test level. Also added in levels 6 and 9. Level 12 cannot get new fights at all, with or without a brute.

## Who brings the key

- Before, a fight with a locked gate always sent a small henchman with the key, even in a fight with only a brute.
- Now: if "At the same time" is 0, **the brute brings the key**, like in level 9 (wave with the pool of the brute). One brute comes for each padlock, none without a key: there is only one body, and the next key would have to wait for it. For this the seconds of the brute are 3600 (never).
- With small enemies in the fight, they still bring the keys.
- **Open question:** if a hero leaves the border of a fight with a gate and comes back, does somebody bring the key again?
