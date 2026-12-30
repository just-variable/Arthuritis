#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

struct CKObject;
struct CKTrigger;
struct CKConditionNode;
struct CKComparator;
struct CKComparedData;
namespace EditorUI { struct EditorInterface; }

namespace arthuritis {
	enum class Kind { Object, Rule, RuleGroup, Group, Scene, Dialogue, Sound, Timer, Detector, Camera, Effect, Other, COUNT };
	const char* kindName(Kind kind);
	uint32_t kindColor(Kind kind);

	// Something that takes part in the logic of a level
	struct Thing {
		CKObject* object = nullptr;
		Kind kind = Kind::Other;
		std::string english, french;	// short names
		std::string original;			// name in the game files, without the path
		std::string full;				// the whole English text, or empty
		std::string type;
		int sector = 0;					// 0: common or unknown
		const std::string& name(bool useFrench) const { return useFrench || english.empty() ? french : english; }
	};

	// `from` causes something in `to`. The text says what happens, such as "released" or "open door". Both are indices of things
	struct MapLink {
		int from, to;
		std::string text;
	};

	// One line of the WHEN or DO part of a rule: "<text before> [thing] <text after>"
	struct RuleLine {
		int depth = 0;
		std::string before, after;
		int thing = -1;
	};

	// All things of the level and how they are connected. A link says: `from` causes something in `to`.
	struct Logic {
		std::vector<Thing> things;
		std::vector<MapLink> links;
		std::unordered_map<const CKObject*, int> indices;

		// Builds everything anew if the level changed. Things keep their index only until then.
		// Returns true if it was rebuilt
		// periodic: also about once a second, to see changes of the rules
		bool update(EditorUI::EditorInterface& ui, bool periodic = true);
		int find(const CKObject* object) const;
		// Adds a thing without any links, such as a sound that no rule uses. It stays until the next level
		int include(EditorUI::EditorInterface& ui, CKObject* object);
		int version() const { return m_version; }	// changes when things were added, removed or renamed

		// Parts of one line of WHEN: whose, what, compared with what
		CKObject* subjectOf(CKComparator* cmp) const;
		std::string whatText(EditorUI::EditorInterface& ui, CKComparator* cmp) const;
		std::string valueText(EditorUI::EditorInterface& ui, CKComparator* cmp) const;
		std::string compareText(EditorUI::EditorInterface& ui, CKComparator* cmp) const;	// "value is 0"
		void changed() { m_signature = 0; }	// things were added, or a rule waits for another event now
		void refresh() { m_lastBuild = -10.0; }	// a rule was changed: build again at the next update

		std::vector<RuleLine> whenLines(EditorUI::EditorInterface& ui, int rule);
		std::vector<RuleLine> doLines(EditorUI::EditorInterface& ui, int rule);
		// Values of an object with their names. known: the name is explained, not only a name from the code
		struct Setting { std::string name, value; bool known; CKObject* object = nullptr; };
		std::vector<Setting> settings(EditorUI::EditorInterface& ui, int thing);
		// What it could report, but no rule and nothing else is connected to
		std::vector<std::string> unusedEvents(EditorUI::EditorInterface& ui, int thing);

		// Every object sends its events through fixed slots, such as "pressed" and "released". All rules that wait for the same
		// event are in the same slot
		struct EventSource { CKObject* owner = nullptr; std::string slot; };
		const EventSource* sourceOf(const CKComparedData* data) const;

		int eventsWithOwner = 0, eventsTotal = 0; // for tests
		std::vector<CKComparedData*> withoutOwner;
	private:
		std::unordered_map<const CKComparedData*, EventSource> m_owners;
		size_t m_signature = 0;
		int m_namesVersion = -1;
		double m_lastBuild = -1.0;
		int m_version = 0;
		std::vector<CKObject*> m_included;

		void build(EditorUI::EditorInterface& ui);
		void findOwners(EditorUI::EditorInterface& ui);
		int add(EditorUI::EditorInterface& ui, CKObject* object);
		CKObject* subject(CKComparedData* data) const;
		void conditionLinks(EditorUI::EditorInterface& ui, CKConditionNode* node, int rule);
		void conditionLines(EditorUI::EditorInterface& ui, CKConditionNode* node, int depth, std::vector<RuleLine>& lines);
	};
}
