#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

struct CKObject;
struct KEnvironment;

namespace arthuritis {
	// Keeps the same level equal on two computers. See facts/idea-multiplayer-editing.md
	struct LevelSync {
		using Bytes = std::vector<uint8_t>;

		// One object that is new, changed or gone
		struct Change {
			enum Kind : uint8_t { NEW, CHANGED, GONE };
			Kind kind = CHANGED;
			uint32_t uid = 0, type = 0;
			int32_t sector = -1;
			uint32_t place = 0xFFFFFFFF;	// in the list of its type, for a new one. Otherwise it comes last
			uint32_t start = 0, end = 0;	// so many bytes stay the same at the start and at the end
			Bytes middle;
		};
		struct Commit {
			std::vector<Change> changes;
			std::vector<std::pair<uint32_t, uint8_t>> types;	// types of objects that are switched on or off
			bool empty() const { return changes.empty() && types.empty(); }
			Bytes write() const;
			bool read(const Bytes& bytes);	// false if it is damaged
		};

		// Both sides must have the same level. uids: the numbers of the other side, in the order of the file, for somebody who joins later
		bool begin(KEnvironment& kenv, uint8_t player, const std::vector<uint32_t>* uids = nullptr);
		std::vector<uint32_t> uidsInOrder(KEnvironment& kenv) const;
		void end();
		bool running() const { return !m_objects.empty(); }

		// What was changed here since the last time. undo: takes it back again
		Commit collect(KEnvironment& kenv, Commit* undo = nullptr);
		int lostLinks = 0;	// links to things that are not in the level any more: should stay 0
		// What somebody else changed. False if it does not fit: then nothing was done
		bool apply(KEnvironment& kenv, const Commit& commit);
		// Looks at a part of the level, for about so long. True if something was changed here
		bool glance(KEnvironment& kenv, int microseconds);
		bool changedHere(KEnvironment& kenv, const Commit& commit) const;	// any of the objects of this commit
		uint64_t sum() const { return m_sum; }	// the same number on both sides: the same level

		Commit everything() const;	// all objects as they are known, for checks

		uint32_t uidOf(CKObject* object) const;
		CKObject* object(uint32_t uid) const;

	private:
		struct Known { uint32_t type; int32_t sector; Bytes bytes; };
		std::map<CKObject*, uint32_t> m_uids;
		std::unordered_map<uint32_t, CKObject*> m_objects;
		std::unordered_map<uint32_t, Known> m_known;
		std::map<uint32_t, uint8_t> m_types;
		std::map<std::pair<int, uint32_t>, std::vector<uint32_t>> m_order;	// uids of a type in a sector, as in the level
		void rememberOrder(KEnvironment& kenv);
		uint64_t m_sum = 0;
		int m_glanceSector = -1, m_glanceCategory = 0, m_glanceType = 0, m_glanceIndex = 0, m_glancePass = 0;
		size_t m_glanceCount = 0;
		void remember(uint32_t uid, Known&& known);
		void forget(uint32_t uid);
		uint32_t m_next = 0;

		Bytes bytesOf(KEnvironment& kenv, CKObject* object, int sector) const;
	};
}
