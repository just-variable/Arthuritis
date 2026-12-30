#pragma once

#include "CoreClasses/CKLogic.h"
#include <functional>
#include <string>
#include <vector>

struct CKGroup;

namespace EditorUI
{
	struct EditorInterface;

	void IGTriggerEditor(EditorInterface& ui);

	// Another program, such as Arthuritis, can offer better lists to choose the target, the command and the value of an action.
	// They return true if something changed
	struct ActionPickers {
		// target and command: of the action whose value is chosen. target is nullptr if the target itself is chosen
		std::function<bool(EditorInterface& ui, const char* label, KAnyPostponedRef& ref, CKObject* target, int command)> object;
		std::function<bool(EditorInterface& ui, CKTrigger::Action& action)> command;
	};
	extern ActionPickers actionPickers;

	// How the triggers and an object (hook or group) are connected
	struct ObjectLogic {
		struct Command { CKTrigger* trigger; CKTrigger::Action* action; };
		struct Reaction { CKTrigger* trigger; std::string text; };
		std::vector<Command> commands;		// triggers that send something to the object
		std::vector<Reaction> reactions;	// triggers that wait for something from the object
	};
	ObjectLogic getObjectLogic(KEnvironment& kenv, CKObject* obj);
	CKGroup* getParentGroup(KEnvironment& kenv, CKObject* hookOrGroup);
	void IGObjectLogic(EditorInterface& ui, CKObject* hookOrGroup);
}