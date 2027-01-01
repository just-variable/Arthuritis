#pragma once

#include <array>
#include <string>
#include <utility>
#include <vector>

struct CGround;
struct CKObject;
struct CNode;
struct KEnvironment;
struct Vector3;
namespace EditorUI { struct EditorInterface; }

namespace arthuritis {
	// Ground made with the editor: a model in the sector, and a ground (12,18) that is made from the model. So every shape can be walked on.
	// See facts/terrain.md
	enum class TerrainKind { GROUND, TEST_HILL };
	std::string whyNoTerrain(KEnvironment& kenv, const Vector3& place);	// empty if it can be added there
	CNode* addTerrain(EditorUI::EditorInterface& ui, TerrainKind kind, const Vector3& place);
	bool isTerrain(const KEnvironment& kenv, CKObject* object);			// the model
	bool isTestHill(const KEnvironment& kenv, CKObject* object);
	bool isGroundOfTerrain(const KEnvironment& kenv, CGround* ground);
	CGround* groundOfTerrain(KEnvironment& kenv, CKObject* terrain);
	void terrainMoved(EditorUI::EditorInterface& ui, CKObject* terrain);	// its ground follows
	int removeTerrain(EditorUI::EditorInterface& ui, CKObject* terrain);	// how many parts could not be deleted
	// Only of a flat ground. Length, height, width in metres
	const int LARGEST_GROUND = 60, HIGHEST_GROUND = 20;
	std::array<int, 3> sizeOfGround(CKObject* terrain);
	void setSizeOfGround(EditorUI::EditorInterface& ui, CKObject* terrain, const std::array<int, 3>& size);
	void terrainWindow(EditorUI::EditorInterface& ui, CKObject* terrain);	// settings in the Details window

	// Walking maps of the game are mostly free below this, and mostly walls above it
	const float STEEPEST_WALK = 40.0f;
}
