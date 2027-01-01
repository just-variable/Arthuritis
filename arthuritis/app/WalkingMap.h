#pragma once

#include <vector>

struct CGround;
struct CKHook;
struct KEnvironment;
struct Vector3;
namespace EditorUI { struct EditorInterface; }

namespace arthuritis {
	// The game only knows where characters can go from walking maps (CKPFGraphNode): squares of one metre.
	// Without one, heroes cannot push a block and friends cannot find their way. See facts/walking-maps.md
	bool hasWalkingMap(KEnvironment& kenv, const Vector3& place);
	// Makes maps for the whole floor around a place in the last sector. Returns how many
	int makeWalkingMap(EditorUI::EditorInterface& ui, const Vector3& place);
	// The same for a tunnel in the common part, and ways to the floors at both doors. out: the direction from the first door to the second
	int makeTunnelMap(EditorUI::EditorInterface& ui, const Vector3& first, const Vector3& second, const Vector3& out);

	// Fences stand on the map as walls, so that friends walk around them. before: the corners of the wall of one that was moved or removed
	void fencesOnMap(EditorUI::EditorInterface& ui, const std::vector<Vector3>& before);

	// Steep parts and high edges of ground that was made with the editor are walls on the map. before: what was blocked when it was moved or removed
	struct BlockedSquare { int x, z; float floor; };	// floor: the height of the map there
	std::vector<BlockedSquare> blockedByTerrain(EditorUI::EditorInterface& ui, const std::vector<CGround*>& grounds);	// all of one piece
	void terrainOnMap(EditorUI::EditorInterface& ui, const std::vector<BlockedSquare>& before);

	// Can heroes push this added block? If not: it is not in the middle of a square, or has no map around it
	bool canBePushed(EditorUI::EditorInterface& ui, CKHook* block);
	bool makePushable(EditorUI::EditorInterface& ui, CKHook* block);
}
