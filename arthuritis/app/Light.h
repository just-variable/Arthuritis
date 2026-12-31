#pragma once

#include "vecmat.h"

#include <vector>

struct CKHook;
struct CKObject;
struct KEnvironment;

namespace arthuritis {
	// Rays, receptacles and mirrors that were added. What the numbers mean was read from the game code, see facts/light-puzzles-how.md
	bool isLight(CKHook* hook);
	// The settings in the Details window
	void lightWindow(KEnvironment& kenv, CKHook* hook);

	// The way of the light, by the rules of the game: from every added ray over mirrors to a receptacle or a wall.
	// Rays of the game only while something of their light puzzle is selected
	struct LightLine { Vector3 from, to; int sector; CKHook* hits; CKHook* gate; CKHook* ray; CKHook* leaves; };	// gate: it ends at this gate. ray: where all of this light comes from
	std::vector<LightLine> lightLines(KEnvironment& kenv, CKObject* selected);
}
