#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace arthuritis {
	// One thing that can be added. Many levels have the same one under different names. From data/looks.tsv
	struct Look {
		std::string key;
		uint32_t type;
		std::vector<int> levels;	// original levels that have it
		std::string english, french;
	};
	const std::vector<Look>& allLooks();
	// The type and 3D models out of lookOf(), without settings such as times: the same for things that look the same
	std::string lookKey(const std::string& look);
}
