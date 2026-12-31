#pragma once

#include <string>
#include <vector>

struct KEnvironment;
struct CKObject;

// Words for the numbers in the commands of squads. See facts/squad-commands.md
namespace arthuritis {
	// The choices for a command to a squad, such as its states or the kinds of enemies. Empty if the number means nothing known
	std::vector<std::string> squadChoices(KEnvironment& kenv, CKObject* target, int command);
	std::string squadChoice(KEnvironment& kenv, CKObject* target, int command, int number);	// a short one for a sentence, or ""
	std::string squadHelp(int command);
}
