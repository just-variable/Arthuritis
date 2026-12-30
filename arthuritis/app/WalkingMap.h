#pragma once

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

	// Can heroes push this added block? If not: it is not in the middle of a square, or has no map around it
	bool canBePushed(EditorUI::EditorInterface& ui, CKHook* block);
	bool makePushable(EditorUI::EditorInterface& ui, CKHook* block);
}
