# How dialogues (voice lines) are started

Found 2027-01-02, by counting in the 13 levels (without the test level) and by reading the game's code. Nothing was changed or tried in the game for this.

How the sounds and texts are stored: [voice-lines.md](voice-lines.md).

## Who starts them

A dialogue (12,61) never starts by itself. Of the 2696 dialogues, 867 are for menus (videos, alphabet, bonus). Most of the other 1829:

| Started by | About | How |
|---|---|---|
| A list of dialogues (6,53) | 800 | The object talks by itself: characters (2,208), chain items (12,296), bars, heroes, blocks, cages... |
| A rule | 670 | Command **2701** on the dialogue. **2702** stops it |
| A cutscene | 125 | The step "dialogue" (8,20) |
| Nothing found | 222 | Not used, or started by the code |

- The rule way is the easiest to copy: "WHEN plate pressed, DO start dialogue". It was [confirmed in the game](test-condition-change-in-game.md) that 2701 starts a line.
- A dialogue has an event of its own, used in 93 of them. **Inference:** it fires when the dialogue ends.

## Only one at a time (read in the code, 0x49B7D0)

- The player has one place for the dialogue that is heard and one for the next. A new one **waits** until the other is over.
- If a dialogue "may be interrupted" and the line that is heard allows it too, the new one cuts it off.
- If one is waiting already: one that may be interrupted is replaced. Otherwise a new one that may be interrupted is dropped, and any other takes its place.
- A third place is for dialogues with the "extra" switch. They do not wait for the others.
- Starting the dialogue that is heard already does nothing.
- "Only once": it does not play a second time.

## The settings of a dialogue

| In the code | Meaning | Basis |
|---|---|---|
| `mUnk0` of a line | text number, -1 = no text | confirmed |
| `mUnk1` of a line | pause in seconds | confirmed |
| `mArByte1` of a line | this line may be cut off | code. 75 lines have it |
| `mArByte2` of a line | a version starts here. A dialogue can have several versions of what is said | code. 2524 lines |
| `ogUnk2` | the dialogue may be interrupted | code. about half |
| `ogUnk3` | only once | code. 144 |
| `ogUnk4` | the extra place, does not wait | code. 11 |
| `ogUnk5` | probably seconds until it may play again. 0 in all | inference |
| `ogUnk9` | how the version is chosen: 0 one after the other, 1 by chance, 2 by chance without repeating | code. 0 in 2025, 2 in 669 |

## What this means for new ones

- **A line that the level already has:** only a rule is needed. No new sound, no new text.
- **Inference:** a new dialogue could use recordings that are already in the level: the language files only say at which recording a dialogue starts (`arSekensIndex`).
- **Own voices** need more: the recording in the speech file, its length in the language file, the text in the language file of the game and the speaker in `GAME.KWN`, for each language.
