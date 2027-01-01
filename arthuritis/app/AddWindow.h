#pragma once

#include "AddThings.h"

#include <string>
#include <vector>

struct CKHook;
struct CKObject;
struct CKTrigger;
struct CNode;
struct KEnvironment;
namespace EditorUI { struct EditorInterface; }

namespace arthuritis {
	struct MapWindow;
	struct Together;
	struct FenceKind;
	enum class TerrainKind;

	// Puts new things into the level
	struct AddWindow {
		bool show = false;

		void window(EditorUI::EditorInterface& ui, MapWindow& map);
		CKHook* add(EditorUI::EditorInterface& ui, MapWindow& map, CKHook* original, KEnvironment* source = nullptr);	// in front of the camera
		bool addZone(EditorUI::EditorInterface& ui, MapWindow& map, bool ball);
		bool addFight(EditorUI::EditorInterface& ui, MapWindow& map, bool gate = false, bool brute = false);
		CNode* addFence(EditorUI::EditorInterface& ui, MapWindow& map, const FenceKind& kind);
		CNode* addTerrain(EditorUI::EditorInterface& ui, MapWindow& map, TerrainKind kind);
		CKBeaconKluster* addMarker(EditorUI::EditorInterface& ui, const MarkerKind& kind);
		int newSector(EditorUI::EditorInterface& ui, MapWindow& map);	// behind the edge of the floor the camera looks at. Its number, or 0
		Together* together = nullptr;
	private:
		// Things that look the same are one row, no matter how many levels have them
		struct Row {
			std::string kind;				// "Gates"
			std::string id;					// stays the same when the list is made again
			std::string english, french;
			std::vector<int> levels;		// original levels that have it
			CKHook* here = nullptr;			// one in the open level
			int marker = -1;				// or a marker
			int zone = -1;					// or a zone: 0 box, 1 ball
			int fence = -1;					// or a fence, in the list of fenceKinds
			int terrain = -1;				// or a TerrainKind
			bool fight = false, gate = false, brute = false;	// or a fight, from level 2, with a locked gate
			std::string whyNot;				// it cannot be added here
			bool otherLevels = true;		// can be brought from another level
		};
		std::vector<Row> m_rows;
		std::vector<MarkerKind> m_markers;
		std::string m_chosen;	// id of a row
		char m_search[64] = "";
		void makeRows(EditorUI::EditorInterface& ui);
		CKHook* addRow(EditorUI::EditorInterface& ui, MapWindow& map, const Row& row);
		int m_levelLoads = -1, m_version = -1;
		std::string m_message;
	};

	void forgetOldName(CKObject* object);	// of a new thing

	// Asks before something is removed, and says what else goes with it
	struct RemoveQuestion {
		void ask(EditorUI::EditorInterface& ui, CKObject* object);
		void window(EditorUI::EditorInterface& ui, MapWindow& map);	// must be the last window: it can delete things
		void remove(EditorUI::EditorInterface& ui, MapWindow& map);
		std::vector<std::string> lines;		// what the question says
		bool possible = false;
	private:
		CKObject* m_object = nullptr;
		bool m_open = false;
		int m_levelLoads = -1;
	public:
		void forget() { m_object = nullptr; }	// the thing may be gone
	};

	// "New rule when it is..." with one button for each event. Shows it in the Triggers window. Returns true if one was made
	bool newRuleButtons(EditorUI::EditorInterface& ui, MapWindow& map, CKObject* sender);
}
