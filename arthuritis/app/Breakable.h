#pragma once

namespace GameX2 { struct CKHkCrumblyZone; }

namespace arthuritis {
	// Things that break when they are hit. What the numbers mean was read from the game code, see facts/breakable-things.md
	void newBreakable(GameX2::CKHkCrumblyZone* breakable);	// all heroes can break it, with three hits
	// The settings in the Details window
	void breakableWindow(GameX2::CKHkCrumblyZone* breakable);
}
