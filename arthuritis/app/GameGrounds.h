#pragma once

struct KEnvironment;

namespace arthuritis {
	// What only the game needs. The editor does it before saving and takes it back afterwards, so here the floors stay whole.
	// See facts/terrain.md

	// A hero who cannot step up to a hill gets the next ground below it. So there must be none: every floor with a hill on it is switched off,
	// and a copy of it has holes where the hills are. Returns the number of floors
	int cutFloors(KEnvironment& kenv);
	// Takes the copies away again, also those of a loaded level
	int restoreFloors(KEnvironment& kenv);
}
