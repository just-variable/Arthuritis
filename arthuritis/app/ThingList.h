#pragma once

#include "../contracts/search.h"

#include <functional>
#include <string>
#include <utility>
#include <vector>

struct CKObject;
struct KEnvironment;
struct Vector3;
namespace EditorUI { struct EditorInterface; }

namespace arthuritis {
	enum Category {
		DOORS, SWITCHES, PLATFORMS, BREAKABLES, HEROES, CHARACTERS, CUTSCENES, DIALOGUES, SOUNDS, CAMERAS, AREAS, RULES, TIMERS, EFFECTS, LEVEL, OTHER, STEPS, INTERNAL, CATEGORY_COUNT
	};
	struct TypeInfo { int category, id; Category group; const char* name; };	// name can be nullptr
	extern const std::vector<TypeInfo> targetTypes;	// all kinds of targets that the actions of the 14 levels use
	extern const std::vector<TypeInfo> valueTypes;	// things that the game gives along with a command, such as the place of an explosion

	using ClassId = std::pair<int, int>;
	ClassId classOf(CKObject* object);
	const TypeInfo* findType(ClassId id);
	std::string typeText(const KEnvironment& kenv, CKObject* object);	// "Door"
	std::string nameText(const KEnvironment& kenv, CKObject* object);	// short name, never empty
	// The sector that a thing or rule belongs to, or 0: unknown, or for the whole level
	int sectorOfThing(EditorUI::EditorInterface& ui, CKObject* object);
	// Where a thing is in the 3D view. Returns false if it has no place
	bool placeOfThing(CKObject* object, Vector3& place);

	// Things with a search, categories on the left and a table on the right. The parts are drawn one by one,
	// so that every window can have its own filters. The objects must be collected again after every change of the level
	struct ThingList {
		struct Item { CKObject* object; Category category; int sector; float distance = -1.0f; };
		std::vector<Item> items;
		std::vector<int> found, shown;	// indices of items: in all categories, and in the chosen one
		char query[128] = "";
		int category = -1;				// -1: all
		bool replaceSearch = false;		// typing replaces the old words. Set it together with focusSearch
		bool focusSearch = false;		// after a click on a filter or category, so that the user can go on typing

		void collect(EditorUI::EditorInterface& ui, const std::vector<CKObject*>& objects);	// sorted by category, type and name
		// Searches, and leaves out everything that keep does not want
		void filter(const std::function<bool(const Item&)>& keep);
		void sortByDistance();			// after filter()

		// These return true if filter() must be called
		bool drawSearch(const char* hint);
		bool drawCategories();
		// Returns the item that was clicked, or chosen with Enter, or -1
		int drawTable(EditorUI::EditorInterface& ui, CKObject* current, bool withDistance = false);
		// A small table without a header
		int drawRows(EditorUI::EditorInterface& ui, const char* id, const std::vector<int>& rows, CKObject* current);
	private:
		std::vector<SearchItem> m_texts;
		std::vector<std::string> m_types;
		int m_counts[CATEGORY_COUNT] = {};
		int m_cursor = 0;
		bool m_typing = false, m_scrollUp = false;

		void show();
		bool drawRow(EditorUI::EditorInterface& ui, int index, bool marked, bool withDistance);
	};
}
