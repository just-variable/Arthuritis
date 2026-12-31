#pragma once

struct CKDetectorEvent;
namespace EditorUI { struct EditorInterface; }
struct Vector3;
namespace GameX2 { struct CKGrpFightZone; }
namespace GameOG { struct CKHkArFightDoor; struct CKHkArHeroCage; }

namespace arthuritis {
	// The floor in front of the camera, where enemies can walk. False if there is none
	// A zone in the middle that starts it when a hero enters, for a fight without a gate
	CKDetectorEvent* addStartToFight(EditorUI::EditorInterface& ui, GameX2::CKGrpFightZone* zone);
	bool placeForFight(EditorUI::EditorInterface& ui, Vector3& place);
	// A locked gate behind the fight, and a zone and triggers that make it work. Null if it is not possible
	GameOG::CKHkArFightDoor* addGateToFight(EditorUI::EditorInterface& ui, GameX2::CKGrpFightZone* zone, int padlocks);
	void gateWindow(EditorUI::EditorInterface& ui, GameOG::CKHkArFightDoor* gate);
	// The cage for caught heroes, next to the middle, with its triggers
	GameOG::CKHkArHeroCage* addCageToFight(EditorUI::EditorInterface& ui, GameX2::CKGrpFightZone* zone);
	void cageWindow(EditorUI::EditorInterface& ui, GameOG::CKHkArHeroCage* cage);
	// Settings of an added fight, in the Details window
	// Returns true if things were added
	bool fightWindow(EditorUI::EditorInterface& ui, GameX2::CKGrpFightZone* zone);
}
