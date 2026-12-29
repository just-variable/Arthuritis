#pragma once
#include <cstdint>
#include <vector>

namespace arthuritis {
	// Back and forward as in a web browser. An id stands for a game object, 0 means "nothing".
	class History {
	public:
		// The user selected something. Everything that could be reached with forward() is dropped.
		// Does nothing if id is 0 or already the current one. At most 200 ids are kept, the oldest are dropped.
		void visit(uint32_t id);
		// The selected id, or 0 if there is none
		uint32_t current() const;
		bool canGoBack() const;
		bool canGoForward() const;
		// Move by one and return the new current id. If that is not possible, nothing changes and current() is returned.
		uint32_t back();
		uint32_t forward();
		// The last ids given to visit(), newest first, each id only once, at most count.
		// Going back or forward does not change this list. A visit() that does nothing does not either.
		std::vector<uint32_t> recent(int count) const;
		// The object was deleted: remove every place where it occurs, also from recent().
		// If that leaves the same id twice next to each other, only one of them stays.
		// If it was the current one, the one before it becomes current, or the first one if there is none before it.
		void forget(uint32_t id);
	private:
		std::vector<uint32_t> m_ids;		// all places, oldest first
		int m_position = -1;				// index of the current one in m_ids, -1 if there is none
		std::vector<uint32_t> m_recent;		// newest first, each id once
	};
}
