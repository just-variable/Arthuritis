# Surprise snails: put off for later

**Tried in the game 2026-12-29:** a snail added with the Add window (marker kind 46) did not work as expected. The user decided to leave the snails for later.

**How they work in the original game, told by the user**
- The snail is hidden in the ground, usually under **orange moss**.
- The hero does a round-bash on the spot: double jump, then the action button. Smoke comes out.
- After a few round-bashes the snail comes out of the ground.

**Ideas to check later (inference, nothing of this is checked)**
- The orange moss may be needed, or only show the place. Small decoration such as moss belongs to the types [(13,46)](class-13-46.md) and [(13,47)](class-13-47.md). Compare the places of the original markers with the moss around them.
- The start state of the marker has 2 bits, and most snails start with 2. It may count something such as the bashes, or say if the snail is out.
- The upper half of the marker number is 0 to 6 and probably chooses one of seven settings (6,21) of the [snail group](class-4-16.md). New snails get the most common one of the level.
- The ground may have to be of a certain kind, or the sector may need something the test sector does not have.

**Good first test:** copy the number and height of one original snail exactly, and find out what is around it.

**Not known:** what exactly happened with the added snail: nothing at all, or smoke without a snail.

See also [adding ledges and markers](adding-ledges-and-markers.md).
