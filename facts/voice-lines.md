# Voice lines

Decoded and built 2026-12-31. Checked with all 13 levels that have voices. All English lines and a fifth of the lines in the other languages were decoded without an error.

## In the editor

Button **"Voice lines"** (speech bubble):
- Filters for character, level, sector and language, and a search in the text. "Hide repeats" shows a line only once if it is in several levels.
- **Play** next to each line.
- **Groups** (since 2027-01-01): the button **Group** next to Play puts a line into a group, such as "Angry". **+** in its list makes a new one. The column "Group" shows it, and the filter next to the character finds it: Selenia and Angry. A line is in one group at most. An empty group has an **x** in the list to remove it.
  - The same recording is often in several levels. All of them get the group. Same means: same character, text and length. 17 of 460 repeated texts also have recordings with other lengths, those stay separate.
  - Groups count for all languages: level, recording and part of all 4538 lines are the same in the five languages (checked).
  - Kept in `Documents/Arthuritis/voice-groups.tsv`, next to the own names. A new version of the editor does not touch it.
- **Select all**, **Export selected**, **Export all results**, as MP3 or WAV. The files are sorted into folders: `Level 03/Selenia/0025 I got it.mp3`.
- **Since 2027-01-01** every exported sound gets a text file with its words next to it: `0025 I got it.reference.txt`, one line, UTF-8. TTS Audio Suite reads it by itself for [cloning](voice-cloning-setup.md). Checked with 240 exported files, English and French, MP3 and WAV.
- **One file** (checkbox, since 2027-01-01): all exported lines are joined into one sound, in the order of the list, with 0.3 seconds between them, for example `Selenia 8 lines.wav`. Their words are joined in the same order in one `.reference.txt`. A line that cannot be read is left out of both. Up to 30 minutes. An older file is never replaced, the new one gets a number.
- Exported sounds are a little quieter than in the game, because of [this problem](voice-cloning-silent-recordings.md).
- Some texts contain `[button]`, where the game shows a picture of a button. Check what the voice really says before cloning with such a line.
- One row is one character speaking without a break. If several characters speak in one recording, it is cut where the speaker changes.
- The first time, reading all levels takes about 4 seconds.

## How the game stores them

| What | Where |
|---|---|
| Sound | `LVLnnn/SPEECH/{language}_WIN0.RWS`: one file for each level and language, cut into numbered recordings (segments). Mono, 44100 Hz, Xbox ADPCM, blocks of 36 bytes with 64 samples |
| Dialogue | CKSekens (12,61): a list of lines, each with a text number and a pause in seconds |
| First recording of a dialogue | language file of the level (LLOC), CKSrvSekensor (1,10): `arSekensIndex`. The dialogues are in the same order as in the service (1,10) of the level |
| Number of recordings of a dialogue | there too: `numVoiceLines`. More than one: the game has several variants |
| Which recording a line belongs to | there too: `someByte` of the line, 0 = first recording |
| Length of each line | there too: `duration` in seconds. Together with the pauses it is as long as the recording |
| Text | GLOC file of the language, standard strings |
| **Who speaks** | `GAME.KWN`, CLocManager (12,59): `lmArStdStrInfo`, **one number for each text** |

**Languages:** 0 French, 1 English, 2 German, 3 Spanish, 5 Italian. 4 Swedish and 6 Dutch only have texts and use the English voices.

## Who speaks

The names are in `arthuritis/data/voices.tsv` and can be changed there.

- **Sure:** 0 Arthur, 1 Betameche, 2 Selenia, 26 Darkos, 35 Grandmother.
- **From what they say:** 3 the king, 4 Minimoy guide ("Pinpin" in the files), 5, 6, 7, 15, 16 and 31 villagers, 11, 12, 13, 22 and 36 henchmen, 17 mul-mul helper, 18 palace guard, 21 station master, 27 Max, 33 caught Minimoys, 34 Minimoy at the catapult, 37 all three heroes, 40 policeman.
- **Unknown:** 10 (one line in level 7: "Hey! Wait for us!").
- Without a voice in these files: 8 mul-mul keeper, 29 grandfather, 38 narrator of the bonus cards.

## Sectors

- About 40% of the dialogues have it in their name ("S05 (step 110) ...").
- For the others: the sectors of the things that start them (triggers, cutscenes, objects), followed up to 4 steps. Some have several.
- "Whole level": nothing in a sector starts them. Mostly lines for fights and heroes.

## Good to know

- 3646 recordings for each language, 3617 with a voice. 28 are empty (0.01 s), and one in level 6 is 32 seconds of silence.
- Two recordings of level 5 have a text that does not belong to them ("Unknown" in the list).
- **The voices of the films are not in these files.** They are in the sound of the films (`MOVIE`).
- The test level 11 has the voices of level 3.
- The normal reader of these headers (`rwReadHeader`) remembers a version number that is used when a level is saved. The voices are read without it.
- MP3 files are made by Windows itself (Media Foundation), 128 kbit/s.

Code: `Voices.cpp`, `VoiceGroups.cpp` and `VoiceWindow.cpp` in `arthuritis/app`.
