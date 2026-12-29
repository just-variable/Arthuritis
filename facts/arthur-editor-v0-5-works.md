# What editor v0.5 already does with Arthur PC

**From the user, 2026-12-26**
- All Arthur levels open, and the environments are visible.
- Changing things such as beacons and saving works, and the game shows the changes.

**Confirmed**
- The program is version 0.5.0.0, 32-bit, built 2026-02-05, about an hour after commit `d606cfc`. **Inference:** it matches the source these facts are based on.
- Its safety checks are active: the program contains the text of the checks. See [engine-asserts-in-release-builds.md](engine-asserts-in-release-builds.md).

**Inference: what a successful load proves**
Any failed check stops the program. All 14 levels opening means that, for every object:
- the level headers are readable, so they are not hidden as in XXL1 and XXL2
- every stored offset was correct
- every registered class with a full layout used exactly its stored size
- the trigger byte, group reference, ground size, mesh kluster and animation set checks all held

**What it does not prove**
- What any field means, or that equal-sized fields are in the right order
- Anything about raw tails or unregistered classes, which always fit
- That a save is complete. One working beacon edit does not test the risks in the `risk-*` files
