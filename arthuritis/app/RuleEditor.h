#pragma once

#include <string>

struct CKObject;
struct CKTrigger;
namespace EditorUI { struct EditorInterface; }

namespace arthuritis {
	struct Logic;
	struct MapWindow;

	// The WHEN and DO parts of a rule with parts that can be clicked to change them.
	// goTo is set if the user wants to see a thing of the rule. Returns true if the rule was changed
	bool editRule(EditorUI::EditorInterface& ui, MapWindow& map, CKTrigger* rule, CKObject*& goTo);
	// Was it changed here since the level was loaded? Changes that were taken back do not count
	bool ruleChanged(const Logic& logic, CKTrigger* rule);
	void undoRule(EditorUI::EditorInterface& ui, Logic& logic, CKTrigger* rule);

	// "Show (1) or hide (0)" -> "Show" and "hide". Returns false if the command has no such words
	bool onOffWords(const std::string& name, std::string& yes, std::string& no);
}
