#pragma once

#include <string>
#include <utility>
#include <vector>

struct CGround;
struct CKBeaconKluster;
struct CKComparedData;
struct CKHook;
struct CKObject;
struct CKSceneNode;
struct CKTrigger;
struct CSGBranch;
struct EventNode;
struct KEnvironment;
struct Matrix;
struct Vector3;
namespace EditorUI { struct EditorInterface; }

namespace arthuritis {
	struct Logic;

	// ---- New things: copies of plates, gates and ledges of the same level ----

	// Things can only be added to the last sector: anywhere else the numbers of later sounds and grounds would change,
	// and some types with links to them are still raw bytes. See facts/adding-things-in-the-editor.md
	int sectorForNewThings(const KEnvironment& kenv);
	// Empty if it can be copied, otherwise the reason
	std::string whyNotCopied(EditorUI::EditorInterface& ui, CKHook* hook);
	std::vector<CKHook*> thingsToCopy(EditorUI::EditorInterface& ui);	// one of each kind, plates first
	CKHook* copyThing(EditorUI::EditorInterface& ui, CKHook* original, const Vector3& place);
	// Some things are only a marker (beacon) in the sector. The game puts one from a pool there: breakable things, eggs, surprises
	struct MarkerKind { int handler, id; std::string word, name; };
	std::vector<MarkerKind> markersToAdd(EditorUI::EditorInterface& ui);
	CKBeaconKluster* addMarker(EditorUI::EditorInterface& ui, const MarkerKind& kind, const Vector3& place);
	void nameMarker(EditorUI::EditorInterface& ui, CKBeaconKluster* kluster, int handler);
	float markerAboveFloor(int id);
	CSGBranch* modelOfPool(EditorUI::EditorInterface& ui, CKObject* pool);

	std::string nameOfAdded(const KEnvironment& kenv, CKObject* object);	// also for markers
	bool isAdded(const KEnvironment& kenv, CKObject* object);	// made with copyThing or the scripts for the test level

	// The floor straight below (or slightly above) a place. ignore: the thing itself
	bool floorAt(EditorUI::EditorInterface& ui, const Vector3& place, CKHook* ignore, float& height);
	Vector3 placeInFront(EditorUI::EditorInterface& ui);
	std::vector<CGround*> groundsOfAdded(KEnvironment& kenv);	// of all added things
	// Added things stick to the floor while they are carried close to it
	void stickToFloor(EditorUI::EditorInterface& ui, CKSceneNode* node, Matrix& place);

	// ---- New rules, and the event a rule waits for ----

	struct EventSlot { std::string slot, word, french; EventNode* node; };
	// Everything an object can report, as far as the names are known
	std::vector<EventSlot> eventSlots(EditorUI::EditorInterface& ui, CKObject* object);
	// WHEN the event happens DO nothing yet. sector: of the sender, 0 if it is not known
	CKTrigger* newRule(EditorUI::EditorInterface& ui, CKObject* sender, const std::string& slot, int sector);
	// Can the event of this value be changed? Not if its sender is a type that is still raw bytes
	bool canChangeEvent(EditorUI::EditorInterface& ui, const Logic& logic, CKComparedData* data);
	bool setEvent(EditorUI::EditorInterface& ui, const Logic& logic, CKComparedData* data, CKObject* sender, const std::string& slot);

	// ---- Removing things and rules that were added ----

	struct Removal {
		CKObject* object = nullptr;
		std::string reason;				// why it cannot be removed, or empty
		std::vector<CKTrigger*> rules;	// they wait for it, and are removed too
		std::vector<std::pair<CKTrigger*, int>> commands;	// rules that stay, but lose this many commands for it
	};
	bool canBeRemoved(const KEnvironment& kenv, CKObject* object);	// a quick answer, planRemoval looks closer
	Removal planRemoval(EditorUI::EditorInterface& ui, CKObject* object);
	// Returns how many parts could not be deleted because something unknown still uses them. Should always be 0
	int removeThing(EditorUI::EditorInterface& ui, CKObject* object);

	// An older version lost the invisible wall of gates that were resized. Takes it from another gate like it. Returns how many
	int repairBarriers(EditorUI::EditorInterface& ui);

	// The first plate of the test level sits in a hole in the floor. The hole closes when the plate leaves
	void closeHoleOfTestPlate(EditorUI::EditorInterface& ui);
	void hookMoved(EditorUI::EditorInterface& ui, CKHook* hook);
}
