# Crash: the game stops while the whole program is closed

Found 2027-01-02 in the crash records of Windows. **Not repaired, the cause is not known.**

- Five times the same crash: 2027-01-01 at 19:22, 19:59, 20:55 and 21:55, 2027-01-02 at 14:35. None later that afternoon, although the game was used again.
- It is a different crash than the one [when a level is closed](crash-when-quitting-a-level.md) (0x47658B), which is not in the records any more.
- Place: 0x401345, in the memory manager of the game, while it gives memory back. Called from 0x50B185 (18 blocks in a row), 0x40881D and 0x4B816F, after the main loop at 0x4BC951 has ended. So the game is already shutting down and nothing that was played is lost.
- The list of free memory is broken by then. Something wrote over it earlier, and it only shows at the end. Not known: if the test level does that, or if the game also does it with the original levels.
- Next step: close the game with an original level a few times and compare.

Two more records from the same days are single cases: 2027-01-01 21:48 at 0x401444 (the same memory manager), and the editor on 2027-01-02 at 15:13 (not looked into).
