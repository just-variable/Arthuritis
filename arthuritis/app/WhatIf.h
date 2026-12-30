#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

struct CKObject;
struct CKTrigger;
struct CKConditionNode;
struct CKComparator;
namespace EditorUI { struct EditorInterface; }

namespace arthuritis {
	struct MapWindow;

	// "What happens if...?": follows an event through the rules, step by step, and says what is not certain.
	// It starts from how the level is at its beginning. What commands lead to is in data/effects.tsv
	struct WhatIf {
		using EventKey = std::pair<CKObject*, std::string>;	// who sends it, and through which slot
		struct Event { EventKey key; std::string text; int rules = 0; };

		struct Node {
			enum Type { EVENT, RULE, COMMAND } type;
			CKObject* object;			// what is shown and can be clicked
			std::string text;
			std::string when;			// "after 4 s"
			std::vector<std::string> onlyIf;	// a rule does this only if all or some of these are true
			bool later = false;			// not at the start of the level, only after something else changed
			bool again = false;			// was shown before
			bool circle = false;		// and led to this: it goes on forever
			std::string stopped;		// "stopped before that by ..."
			std::vector<int> children;
			uint16_t command = 0;
		};
		std::vector<Node> nodes;		// the first one is the event or rule it starts with
		bool cut = false;				// too long to show all of it

		struct Warning { CKTrigger* rule; int command; std::string text; };
		std::vector<Warning> warnings;

		bool show = false;
		void window(EditorUI::EditorInterface& ui, MapWindow& map);

		std::vector<Event> eventsOf(EditorUI::EditorInterface& ui, MapWindow& map, CKObject* object);
		bool ask(EditorUI::EditorInterface& ui, MapWindow& map, CKObject* object, const std::string& text);	// opens the window with this event
		void follow(EditorUI::EditorInterface& ui, MapWindow& map, const EventKey& event);
		void followRule(EditorUI::EditorInterface& ui, MapWindow& map, CKTrigger* rule);
		void check(EditorUI::EditorInterface& ui, MapWindow& map);	// finds warnings
		void logicChanged() { m_ready = false; m_checked = false; }
		void levelChanged();
	private:
		bool m_ready = false, m_checked = false;
		int m_tab = 0;
		std::map<EventKey, Event> m_events;
		std::map<EventKey, std::vector<CKTrigger*>> m_waiting;				// rules that wait for an event
		std::map<EventKey, std::vector<CKTrigger*>> m_watching;				// rules without events that look at a state
		std::map<CKTrigger*, std::vector<CKObject*>> m_groups;				// rule groups around a rule
		EventKey m_event; CKTrigger* m_rule = nullptr;						// what the window shows
		std::vector<int> m_openWarnings;

		void prepare(EditorUI::EditorInterface& ui, MapWindow& map);
		void simulate(EditorUI::EditorInterface& ui, MapWindow& map, const EventKey* event, CKTrigger* rule);
		void again(EditorUI::EditorInterface& ui, MapWindow& map);
		CKObject* tree(EditorUI::EditorInterface& ui, MapWindow& map, int node, int depth);
	};
}
