#pragma once

#include <string>

namespace EditorUI { struct EditorInterface; }

namespace arthuritis {
	// A new sector with a flat floor behind the floor of the last sector, and a tunnel of the game between them.
	// The tunnel is in the common part of the level. In it, one sector goes and the other one comes. See facts/how-to-add-a-sector-with-tunnel.md
	std::string whyNoNewSector(EditorUI::EditorInterface& ui);	// empty if one can be added where the camera looks
	int addSector(EditorUI::EditorInterface& ui);				// its number, or 0
}
