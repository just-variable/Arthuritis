#pragma once

#include <string>
#include <utility>
#include <vector>

struct CGround;
struct CKObject;
struct CKSceneNode;
struct CNode;
struct KEnvironment;
struct Matrix;
struct Vector3;
namespace EditorUI { struct EditorInterface; }

namespace arthuritis {
	// Scenery that can be added: fences, planks, posts, plants... In the game it is only a model that no trigger can use. What stops
	// or carries the heroes is an invisible ground. See facts/fences-and-barriers.md and facts/scenery-and-planks.md
	enum class SceneryUse { WALL, NOTHING, FLOOR, STAIRS, CURVE };	// the ground a new one gets. The last three can be walked on
	struct SceneryKind {
		const char *model;					// start of the name of its model
		const char *english, *french;
		std::vector<int> levels;			// that have it
		const char *group;
		SceneryUse use;
	};
	extern const char* const FENCES;		// the first group
	const std::vector<SceneryKind>& sceneryKinds();
	const SceneryKind* sceneryKind(const KEnvironment& kenv, CKObject* node);	// also for the ones of the game, or nullptr
	bool isFenceKind(const SceneryKind* kind);
	bool isPlanksKind(const SceneryKind* kind);	// one can walk on it
	bool levelHasScenery(KEnvironment& kenv, const SceneryKind& kind);

	// source: a level that has it, can be the open one
	CNode* addScenery(EditorUI::EditorInterface& ui, const SceneryKind& kind, const Vector3& place, KEnvironment& source);
	CNode* addNext(EditorUI::EditorInterface& ui, CKObject* planks);	// the same planks once more, where these end. Stairs go on upwards
	bool canGoOn(const KEnvironment& kenv, CKObject* planks);
	bool isNewScenery(const KEnvironment& kenv, CKObject* object);	// made with addScenery
	bool isNewPlanks(const KEnvironment& kenv, CKObject* object);
	CGround* wallOfFence(KEnvironment& kenv, CKObject* fence);		// or of something else that is solid
	CGround* floorOfPlanks(KEnvironment& kenv, CKObject* planks);
	bool isWallOfFence(const KEnvironment& kenv, CGround* ground);
	bool isFloorOfPlanks(const KEnvironment& kenv, CGround* ground);
	void setSolid(EditorUI::EditorInterface& ui, CKObject* scenery, bool solid);	// gives it a wall or takes it away
	void newSceneryMoved(EditorUI::EditorInterface& ui, CKObject* scenery);	// its ground follows
	int removeScenery(EditorUI::EditorInterface& ui, CKObject* scenery);	// how many parts could not be deleted
	float lowestPoint(CKObject* scenery);									// of the model, below its place

	// Short names for models of the scenery, such as "Moss 12". English and French
	std::pair<std::string, std::string> sceneryName(const KEnvironment& kenv, CKObject* node);
}
