#pragma once

#include "AddThings.h"

#include <string>
#include <vector>

struct CKHook;
struct CKObject;
struct CKTrigger;
namespace EditorUI { struct EditorInterface; }

namespace arthuritis {
	struct MapWindow;

	// Puts new things into the level, and makes new rules for the selected thing
	struct AddWindow {
		bool show = false;

		void window(EditorUI::EditorInterface& ui, MapWindow& map);
		CKHook* add(EditorUI::EditorInterface& ui, MapWindow& map, CKHook* original);	// in front of the camera
		CKBeaconKluster* addMarker(EditorUI::EditorInterface& ui, const MarkerKind& kind);
	private:
		std::vector<CKHook*> m_things;
		std::vector<MarkerKind> m_markers;
		int m_chosen = 0;	// first the things, then the markers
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
	};

	// "New rule when it is..." with one button for each event. Selects the new rule and opens it for changes. Returns true if one was made
	bool newRuleButtons(EditorUI::EditorInterface& ui, MapWindow& map, CKObject* sender);
}
