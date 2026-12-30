#pragma once

#include <string>
#include <vector>

struct CKObject;
namespace EditorUI { struct EditorInterface; }

// What the Details window knows about the types of things. The texts are in arthuritis/data/details.tsv
namespace arthuritis {
	// One sentence, or nullptr
	const char* whatItIs(CKObject* object);

	struct SettingInfo { std::string name, format; };
	// Readable name of a member, or nullptr. format: "yesno", "seconds" or empty
	const SettingInfo* settingInfo(CKObject* object, const char* member);

	// Clearer word for an event of this type, such as "released" instead of "deactivation"
	std::string eventWord(CKObject* object, const std::string& event);

	// Name to show for any object, also if it does not take part in the logic
	std::string nameOfAny(EditorUI::EditorInterface& ui, CKObject* object);
	// Is it worth to go there with a click?
	bool canVisit(CKObject* object);

	// More about a thing than single settings, such as the states of a squad
	struct DetailRow {
		std::string name, text;
		CKObject* object = nullptr;	// can be clicked, shown after the text
	};
	struct DetailSection {
		std::string title;
		bool open = true;
		bool first = false;	// belongs before the commands, because it says what the thing is
		std::vector<DetailRow> rows;
	};
	std::vector<DetailSection> sectionsOf(EditorUI::EditorInterface& ui, CKObject* object);
}
