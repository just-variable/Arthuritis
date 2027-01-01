#pragma once

#include <string>
#include <utility>
#include <vector>

struct CGround;
struct CKDetectorEvent;
struct CKDetectedMovable;
struct CKBeaconKluster;
struct CKComparator;
struct CKComparedData;
struct CKHook;
struct CKObject;
struct CKSceneNode;
struct CKTrigger;
struct CNode;
struct CSGBranch;
struct CKGrpSquadX2;
struct EventNode;
struct KEnvironment;
struct Matrix;
struct Vector3;
namespace EditorUI { struct EditorInterface; }
namespace GameX2 { struct CKGrpFightZone; }
namespace GameOG { struct CKHkArFightDoor; struct CKHkArHeroCage; }

namespace arthuritis {
	struct Logic;

	// ---- New things: copies of things of the same level, or of another one ----

	// Things can only be added to the last sector: anywhere else the numbers of later sounds and grounds would change,
	// and some types with links to them are still raw bytes. See facts/adding-things-in-the-editor.md
	int sectorForNewThings(const KEnvironment& kenv);
	// The sectors made with the editor and the one before them can all get new things: nothing raw links to what is in them.
	// This is the one with the floor at this place, or the nearest
	int sectorAt(KEnvironment& kenv, const Vector3& place);
	int firstOwnSector(KEnvironment& kenv);
	int sectorOfFights(KEnvironment& kenv);	// all new fights are in the same sector: they share their enemies. 0 if there are none
	CGround* flatFloor(KEnvironment& kenv, int sector);	// the big flat floor of a test sector, or nothing
	void nameNew(KEnvironment& kenv, CKObject* object, const std::string& name);
	// Empty if it can be copied, otherwise the reason
	std::string whyNotCopied(KEnvironment& kenv, CKHook* hook);
	std::vector<CKHook*> thingsToCopy(KEnvironment& kenv, bool forOtherLevel = false);	// one of each kind, plates first
	bool canComeFromOtherLevels(CKHook* hook);
	std::string lookOf(const KEnvironment& kenv, CKHook* hook);	// its type and models: the same for things that look the same
	CKHook* copyThing(EditorUI::EditorInterface& ui, CKHook* original, const Vector3& place, KEnvironment* source = nullptr);	// source: the level of the original, if it is another one
	// A model without a thing, for the sector file `to`. original: one of the level file of src
	CNode* copyScenery(EditorUI::EditorInterface& ui, CNode* original, KEnvironment& src, int to);
	// Some things are only a marker (beacon) in the sector. The game puts one from a pool there: breakable things, eggs, surprises
	struct MarkerKind { int handler, id; std::string word, name; };
	std::vector<MarkerKind> markersToAdd(EditorUI::EditorInterface& ui);
	CKBeaconKluster* addMarker(EditorUI::EditorInterface& ui, const MarkerKind& kind, const Vector3& place);
	void nameMarker(EditorUI::EditorInterface& ui, CKBeaconKluster* kluster, int handler);
	float markerAboveFloor(int id);
	CSGBranch* modelOfPool(EditorUI::EditorInterface& ui, CKObject* pool);

	// Deletes objects, also if they are linked with each other. Returns how many could not be deleted
	int destroyObjects(KEnvironment& kenv, const std::vector<CKObject*>& objects);

	// Invisible areas that notice heroes
	CKDetectorEvent* addZone(EditorUI::EditorInterface& ui, bool ball, const Vector3& middle, int sector = -1);	// -1: the one with the floor there, 0: the common part
	std::vector<std::pair<std::string, CKDetectedMovable*>> whoCanBeNoticed(KEnvironment& kenv);
	void zoneWindow(KEnvironment& kenv, CKDetectorEvent* zone);	// settings in the Details window

	// Two small enemies with swords, from level 2. Fight mode of the enemy group has to be switched on by a trigger
	std::string whyNoFights(KEnvironment& kenv);	// empty if one can be added
	// strangers: gets everything that still links to the other level. Must be empty
	GameX2::CKGrpFightZone* addFight(EditorUI::EditorInterface& ui, const Vector3& place, KEnvironment& src, std::vector<CKObject*>* strangers = nullptr);
	// How many enemies of a new fight are there at the same time. src: level 2, where they come from
	const int MOST_AT_ONCE = 6;
	int enemiesAtOnce(GameX2::CKGrpFightZone* zone);
	bool setEnemiesAtOnce(EditorUI::EditorInterface& ui, GameX2::CKGrpFightZone* zone, int count, KEnvironment& src);
	bool fitSoldiers(EditorUI::EditorInterface& ui, KEnvironment& src);	// makes or removes enemies, so that all fights have enough
	// How strong the enemies of a new fight are, 0 to 3. -1 = settings that the editor did not make
	const int STRENGTHS = 4;
	int strengthOf(GameX2::CKGrpFightZone* zone, bool brute = false);
	bool setStrength(KEnvironment& kenv, GameX2::CKGrpFightZone* zone, int strength, bool brute = false);
	// Things added with an older version could not be hit by shots of Betameche. Returns how many were repaired
	int giveTargets(KEnvironment& kenv);
	// The cage of a fight, with the mosquito that holds it. Enemies carry caught heroes there. See facts/hero-cage.md
	GameOG::CKHkArHeroCage* cageOf(KEnvironment& kenv, GameX2::CKGrpFightZone* zone);
	GameOG::CKHkArHeroCage* addCage(EditorUI::EditorInterface& ui, GameX2::CKGrpFightZone* zone, const Vector3& place, KEnvironment& src);
	bool placeForCage(EditorUI::EditorInterface& ui, GameX2::CKGrpFightZone* zone, Vector3& place);	// next to the middle, on the floor. false if there is no room
	bool goodForCage(EditorUI::EditorInterface& ui, GameX2::CKGrpFightZone* zone, const Vector3& place);
	void moveCage(EditorUI::EditorInterface& ui, GameX2::CKGrpFightZone* zone, const Vector3& way);
	void triggersForCage(EditorUI::EditorInterface& ui, GameX2::CKGrpFightZone* zone);	// only adds what is missing
	// Enemies of a fight without a cage must not carry heroes there
	bool fitCarrying(KEnvironment& kenv, GameX2::CKGrpFightZone* zone, bool onlyCheck = false);	// true: it was right
	// A brute next to the small enemies. Only in levels that have one
	bool canHaveBrute(KEnvironment& kenv);
	bool hasBrute(GameX2::CKGrpFightZone* zone);
	bool chooseKeyCarrier(KEnvironment& kenv, GameX2::CKGrpFightZone* zone, bool onlyCheck = false);
	bool isComplete(KEnvironment& kenv, GameX2::CKGrpFightZone* zone);	// false: made by an older version, something is missing
	bool repairFight(EditorUI::EditorInterface& ui, GameX2::CKGrpFightZone* zone);
	bool setBrute(EditorUI::EditorInterface& ui, GameX2::CKGrpFightZone* zone, bool brute);
	void moveFight(GameX2::CKGrpFightZone* zone, const Vector3& place);	// with its spawn places
	Vector3 middleOf(GameX2::CKGrpFightZone* zone);	// the sword
	// Where enemies appear. See facts/spawn-places.md
	// Flying seides, from level 9. They are in the squad of the sword, like the brute. See facts/how-to-add-flying-seides.md
	const int MOST_FLYING = 3, FLYING_LEVEL = 9;
	int fewestAtOnce(KEnvironment& kenv, GameX2::CKGrpFightZone* zone);	// small ones. 0 if others can do it all
	int flyingKind(GameX2::CKGrpFightZone* zone);	// number in the pools of the fight, or -1
	int flyingAtOnce(GameX2::CKGrpFightZone* zone);
	bool setFlying(EditorUI::EditorInterface& ui, GameX2::CKGrpFightZone* zone, int count, KEnvironment& src);	// 0 removes them
	// Archers: a squad of their own in a fight, with their own sword and the place where they drop in. See facts/how-to-add-archers.md
	const int MOST_ARCHERS = 3;
	CKGrpSquadX2* archersOf(KEnvironment& kenv, GameX2::CKGrpFightZone* zone);
	int archersAtOnce(KEnvironment& kenv, GameX2::CKGrpFightZone* zone);
	int archerKind(GameX2::CKGrpFightZone* zone);	// number in the pools of the fight, or -1
	std::string whyNoArchers(KEnvironment& kenv, GameX2::CKGrpFightZone* zone);	// empty: possible
	bool setArchers(EditorUI::EditorInterface& ui, GameX2::CKGrpFightZone* zone, int count, KEnvironment& src);	// at the same time. 0 removes them
	bool shootOften(GameX2::CKGrpFightZone* zone);
	bool setShootOften(EditorUI::EditorInterface& ui, GameX2::CKGrpFightZone* zone, bool often, KEnvironment& src);
	void moveArchers(KEnvironment& kenv, GameX2::CKGrpFightZone* zone, const Vector3& place);
	void triggersForArchers(EditorUI::EditorInterface& ui, GameX2::CKGrpFightZone* zone);	// only adds what is missing
	int normalPlaces(GameX2::CKGrpFightZone* zone);	// spawn places without the one of the archers, which is the last
	const int MOST_PLACES = 12;
	const float DROP_HEIGHT = 8.0f;
	bool dropsFromAbove(uint8_t flags);
	void placesChanged(GameX2::CKGrpFightZone* zone);	// after every change of the places
	void placesToFloor(EditorUI::EditorInterface& ui, GameX2::CKGrpFightZone* zone);
	bool placeOnFloor(EditorUI::EditorInterface& ui, Vector3& place, bool above);	// false if the floor is far away
	bool canWalkFrom(EditorUI::EditorInterface& ui, const Vector3& place);
	void setDropsFromAbove(EditorUI::EditorInterface& ui, GameX2::CKGrpFightZone* zone, int number, bool above);
	int addSpawnPlace(GameX2::CKGrpFightZone* zone, const Vector3& place);	// its number, or -1
	bool removeSpawnPlace(GameX2::CKGrpFightZone* zone, int number);	// not the last one
	void notBehindGate(GameX2::CKGrpFightZone* zone, const Vector3& gate);	// takes away the places on the other side
	void spreadPlaces(EditorUI::EditorInterface& ui, GameX2::CKGrpFightZone* zone);
	// The gate of a fight. An enemy brings a key for each padlock. See facts/how-to-add-a-locked-gate.md
	GameOG::CKHkArFightDoor* gateOf(KEnvironment& kenv, GameX2::CKGrpFightZone* zone);
	GameOG::CKHkArFightDoor* addGate(EditorUI::EditorInterface& ui, GameX2::CKGrpFightZone* zone, int padlocks, const Vector3& place, KEnvironment& src);
	void linkGate(KEnvironment& kenv, GameX2::CKGrpFightZone* zone, GameOG::CKHkArFightDoor* gate);
	void unlinkGate(KEnvironment& kenv, GameOG::CKHkArFightDoor* gate);
	void setPadlocks(EditorUI::EditorInterface& ui, GameOG::CKHkArFightDoor* gate, int count);	// only fewer than now
	// The zone that starts a fight without a gate. Returns the one it has already, or null
	CKDetectorEvent* startOf(KEnvironment& kenv, GameX2::CKGrpFightZone* zone);
	// A squad starts in state 0, where no enemies come. A trigger has to switch it to state 1
	bool isWoken(KEnvironment& kenv, GameX2::CKGrpFightZone* zone);
	bool wakeSquad(KEnvironment& kenv, GameX2::CKGrpFightZone* zone);	// adds that to the trigger that starts the fight
	// gate can be null
	void triggersForGate(EditorUI::EditorInterface& ui, GameX2::CKGrpFightZone* zone, GameOG::CKHkArFightDoor* gate, CKDetectorEvent* start);

	std::string nameOfAdded(const KEnvironment& kenv, CKObject* object);	// also for markers
	bool isAdded(const KEnvironment& kenv, CKObject* object);	// made with copyThing or the scripts for the test level

	// The floor straight below (or slightly above) a place. ignore: the thing itself
	// without: more grounds that are ignored
	bool floorAt(EditorUI::EditorInterface& ui, const Vector3& place, CKHook* ignore, float& height, const std::vector<CGround*>& without = {});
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

	// ---- Conditions: a rule does something only if a thing has a state, such as "completely closed" ----

	// kind: 0 yes or no, 1 number, 2 number with a point. Only states that the rules of the game ask for, from data/states.tsv
	struct State { uint32_t first, second, kind; std::string french, english; };
	const std::vector<State>& statesOf(CKObject* object);
	CKComparator* addCondition(EditorUI::EditorInterface& ui, CKTrigger* rule, CKObject* object, const State& state);
	// Only parts that were added: the numbers of the others are used in raw data
	bool canRemoveCondition(const KEnvironment& kenv, CKTrigger* rule, CKComparator* condition);
	void removeCondition(EditorUI::EditorInterface& ui, CKTrigger* rule, CKComparator* condition);

	// ---- Removing things and rules that were added ----

	struct Removal {
		CKObject* object = nullptr;
		std::string reason;				// why it cannot be removed, or empty
		GameOG::CKHkArFightDoor* gate = nullptr;	// goes with its fight
		GameOG::CKHkArHeroCage* cage = nullptr;		// this one too
		CKDetectorEvent* start = nullptr;	// the zone that starts that fight
		std::vector<CKTrigger*> rules;	// they wait for it, and are removed too
		std::vector<std::pair<CKTrigger*, int>> commands;	// rules that stay, but lose this many commands for it
	};
	bool canBeRemoved(const KEnvironment& kenv, CKObject* object);	// a quick answer, planRemoval looks closer
	Removal planRemoval(EditorUI::EditorInterface& ui, CKObject* object);
	// Returns how many parts could not be deleted because something unknown still uses them. Should always be 0
	int removeThing(EditorUI::EditorInterface& ui, CKObject* object);

	// An older version lost the invisible wall of gates that were resized. Takes it from another gate like it. Returns how many
	int repairBarriers(EditorUI::EditorInterface& ui);
	// Cameras left over from a removed gate or cage. The game crashes on them when a level is closed
	int repairCameras(EditorUI::EditorInterface& ui);

	// The first plate of the test level sits in a hole in the floor. The hole closes when the plate leaves
	void closeHoleOfTestPlate(EditorUI::EditorInterface& ui);
	void hookMoved(EditorUI::EditorInterface& ui, CKHook* hook);
}
