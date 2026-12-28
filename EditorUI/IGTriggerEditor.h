#pragma once

#include "CoreClasses/CKLogic.h"
#include <string>
#include <vector>

struct CKGroup;

namespace EditorUI
{
	struct EditorInterface;

	void IGTriggerEditor(EditorInterface& ui);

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