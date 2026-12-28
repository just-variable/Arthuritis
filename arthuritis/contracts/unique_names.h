#pragma once
#include <string>
#include <vector>

namespace arthuritis {
	struct NamedThing {
		std::string name;
		int sector = 0;		// 0 is the sector that all others share
	};

	// Gives every thing a name that no other thing in the list has. The result has the same order and size.
	// - A name that occurs once stays as it is.
	// - If a name occurs more often, but always in the same sector, add a number: "Gate 1", "Gate 2", in the order of the list.
	// - If it occurs in different sectors, add the sector: "Gate (S3)", and for sector 0 "Gate (common)".
	//   Things that also share the sector get the number before it: "Gate 1 (S3)", "Gate 2 (S3)". Numbers start at 1 in each sector.
	// - A name that would be equal to any other name of the input or of the result is not used:
	//   take the next number. If there was no number yet, start with 2: "Gate 2 (S3)".
	//
	// A simple way that does all of this:
	//   1. Put all input names into a set "used". Count how often each name occurs, and how often each (name, sector) pair occurs.
	//   2. For each thing whose name occurs more than once:
	//        tag = " (S3)" or " (common)" if the name occurs in different sectors, otherwise "".
	//        If the name occurs in different sectors and its (name, sector) pair occurs once: try name + tag first, then numbers from 2.
	//        Otherwise: try numbers from 1. Keep the next number per (name, sector) pair, so that 20000 names stay fast.
	//        A try with a number is name + " " + number + tag. Take the first one that is not in "used", and put it into "used".
	std::vector<std::string> makeUnique(const std::vector<NamedThing>& things);
}
