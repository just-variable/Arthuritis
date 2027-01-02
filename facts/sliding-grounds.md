# Grounds where heroes slide down

Found 2027-01-01 in the code of the game (`GameModule.elb`, disc version) and in the original levels.

- A ground (12,18) has two numbers with flags. **Flag 2 of the first number (`param1`)** makes heroes slide. The angle does not matter for it.
- Read in the code (0x4EFC04): the flag is copied to the hero as long as he stands on the ground, and starts the same state as a side that is too steep.
- There is also a way by angle: a switch and a largest angle in the settings of the hero (fields 0x16D and 0x2CB, and 0x16E allows the flag). Their values are not read yet. Heroes climbed 55 degrees in the game, so the angle does not seem to stop them.
- In levels 2, 5 and 8, grounds with flag 2 are nearly all between 30 and 60 degrees. Level 10 also has large flat ones (500 m2), maybe ice. **Guess.**

**In the editor:** Terrain window, **Slide** paints, **Walk** paints back. Painted parts get a ground of their own with flag 2. On the ramp and on flat grounds a whole side is painted at once.
- The paint is kept in the model: the color of a painted corner is a tiny bit less solid (255 becomes 253), which one cannot see.

**Works in the game** (tested 2027-01-02): heroes slide on painted sides. Friends and enemies do not know about it: for them painted parts are still free on the walking map.

Other flags seen in the code of the hero: first number 1, 4, 8, and second number 64. Their meaning is open.
