#pragma once

#include <string>
#include <vector>

struct CKObject;
struct CKTrigger;
namespace EditorUI { struct EditorInterface; }

namespace arthuritis {
	struct MapWindow;

	// Everything about the triggers of the selected thing: the ones it starts, the ones that change it, new ones, and one of them to change.
	// The only place where triggers are changed
	struct TriggerWindow {
		bool show = false;

		void window(EditorUI::EditorInterface& ui, MapWindow& map);
		void open(CKTrigger* trigger);		// shows this one, the selected thing stays the same
		void forget() { m_all.clear(); m_found.clear(); m_allVersion = -1; m_object = m_seen = nullptr; m_trigger = nullptr; m_renaming = false; }	// other level, or things were removed
		CKObject* object() const { return m_object; }
		CKTrigger* trigger() const { return m_trigger; }

		struct Row { CKTrigger* trigger; std::string when, does; };
		std::vector<Row> starts, changes;	// what the window shows
	private:
		CKObject* m_object = nullptr;	// never a trigger
		CKObject* m_seen = nullptr;		// what was selected the last time
		CKTrigger* m_trigger = nullptr;
		int m_logicVersion = -1;
		bool m_renaming = false, m_focus = false;
		char m_name[128] = "";
		char m_search[100] = "";
		std::vector<Row> m_all;			// every trigger of the level, for the search
		std::vector<int> m_found;
		std::string m_searched;
		int m_allVersion = -1;

		void follow(MapWindow& map);
		void find(EditorUI::EditorInterface& ui, MapWindow& map);	// the search over all triggers
		void list(EditorUI::EditorInterface& ui, MapWindow& map);
		void one(EditorUI::EditorInterface& ui, MapWindow& map);
	};
}
