#pragma once

#include <array>
#include <memory>
#include <string>
#include <utility>
#include <vector>

struct CGround;
struct CKObject;
struct CNode;
struct KEnvironment;
struct Matrix;
struct RwMiniClump;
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
	bool isPile(const KEnvironment& kenv, CKObject* object);			// matter, see Matter.h
	bool isGroundOfTerrain(const KEnvironment& kenv, CGround* ground);
	std::vector<CGround*> groundsOfTerrain(KEnvironment& kenv, CKObject* terrain);	// a pile has one for every 8 x 8 metres
	void terrainMoved(EditorUI::EditorInterface& ui, CKObject* terrain);	// its ground follows
	int removeTerrain(EditorUI::EditorInterface& ui, CKObject* terrain);	// how many parts could not be deleted
	// Only of a flat ground. Length, height, width in metres
	const int LARGEST_GROUND = 60, HIGHEST_GROUND = 20;
	std::array<int, 3> sizeOfGround(CKObject* terrain);
	void setSizeOfGround(EditorUI::EditorInterface& ui, CKObject* terrain, const std::array<int, 3>& size);

	// Any shape. Its corners are in the place of the level, moved by `origin`
	struct TerrainShape {
		std::vector<Vector3> corners;
		std::vector<float> light;									// 1 is as bright as the floor
		std::vector<std::array<uint16_t, 3>> triangles;				// counter-clockwise from outside
	};
	// With the picture of the floor, which goes on without a visible border
	std::shared_ptr<RwMiniClump> makePileModel(KEnvironment& kenv, int sector, const TerrainShape& shape, const Vector3& origin);
	std::string freePileName(KEnvironment& kenv);
	CNode* findTerrain(KEnvironment& kenv, const std::string& name, int sector = -1);	// -1: in all sectors
	std::shared_ptr<RwMiniClump> modelOfTerrain(CKObject* terrain);
	// Makes it if there is none with this name. The walking map is not changed yet
	CNode* setPile(EditorUI::EditorInterface& ui, const std::string& name, int sector, std::shared_ptr<RwMiniClump> model, const Matrix& place);

	void terrainWindow(EditorUI::EditorInterface& ui, CKObject* terrain);	// settings in the Details window

	// Walking maps of the game are mostly free below this, and mostly walls above it
	const float STEEPEST_WALK = 40.0f;
}
