#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

struct CKObject;
struct CKTrigger;
struct CKConditionNode;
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
		bool update(EditorUI::EditorInterface& ui);
		int find(const CKObject* object) const;

		std::vector<RuleLine> whenLines(EditorUI::EditorInterface& ui, int rule);
		std::vector<RuleLine> doLines(EditorUI::EditorInterface& ui, int rule);
		// Values of an object with their names. known: the name is explained, not only a name from the code
		struct Setting { std::string name, value; bool known; };
		std::vector<Setting> settings(EditorUI::EditorInterface& ui, int thing);

		int eventsWithOwner = 0, eventsTotal = 0; // for tests
		std::vector<CKComparedData*> withoutOwner;
	private:
		std::unordered_map<const CKComparedData*, CKObject*> m_owners;
		size_t m_signature = 0;
		double m_lastBuild = -1.0;

		void build(EditorUI::EditorInterface& ui);
		void findOwners(EditorUI::EditorInterface& ui);
		int add(EditorUI::EditorInterface& ui, CKObject* object);
		CKObject* subject(CKComparedData* data) const;
		void conditionLinks(EditorUI::EditorInterface& ui, CKConditionNode* node, int rule);
		void conditionLines(EditorUI::EditorInterface& ui, CKConditionNode* node, int depth, std::vector<RuleLine>& lines);
	};
}
