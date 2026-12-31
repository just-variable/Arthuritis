#pragma once

#include <vector>

struct KEnvironment;

namespace arthuritis {
	// A second level of the original game, loaded next to the open one, to take things from. Only for reading, it is never saved
	struct OtherLevel {
		static std::vector<int> choices(const KEnvironment& open);	// all levels but the open one
		// Stays loaded until another one is asked for. nullptr if it does not exist
		static KEnvironment* load(const KEnvironment& open, int number);
		static void unload();
	};
}
