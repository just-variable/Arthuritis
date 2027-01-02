#pragma once

#include <map>
#include <string>
#include <tuple>
#include <vector>

namespace arthuritis {
	struct VoiceLine;

	// Groups of voice lines made by the user, such as "Angry". A line is in one group at most.
	// Kept in voice-groups.tsv next to the own names, for all levels and languages. See facts/voice-lines.md
	struct VoiceGroups {
		enum { NONE = -1 };
		struct Group { int id; std::string name; };

		void load();
		const std::vector<Group>& all() const { return m_groups; }	// sorted by name
		int of(const VoiceLine& line) const;
		const std::string& name(int id) const;						// empty for NONE
		bool isEmpty(int id) const;
		int add(const std::string& name);							// the id of the one that already has this name, if there is one
		void removeEmpty(int id);
		// Also for the same recording elsewhere, mostly in other levels
		void set(const VoiceLine& line, int id, const std::vector<VoiceLine>& lines);
		bool save() const;

		static std::string tidy(const std::string& name);			// without tabs and spaces around it
	private:
		using Key = std::tuple<int, int, int>;						// level, recording, part
		std::vector<Group> m_groups;
		std::map<Key, int> m_lines;
		int m_nextId = 0;
	};
}
