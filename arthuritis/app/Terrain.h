#pragma once

#include <array>
#include <compare>
#include <memory>
#include <string>
#include <utility>
#include <vector>

struct CGround;
struct CKObject;
struct CNode;
struct KEnvironment;
struct Matrix;
struct RwGeometry;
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
	bool isFlatGround(const KEnvironment& kenv, CKObject* object);
	bool isGroundOfTerrain(const KEnvironment& kenv, CGround* ground);
	std::vector<CGround*> groundsOfTerrain(KEnvironment& kenv, CKObject* terrain);	// a pile has one for every 8 x 8 metres
	void terrainMoved(EditorUI::EditorInterface& ui, CKObject* terrain);	// its ground follows
	int removeTerrain(EditorUI::EditorInterface& ui, CKObject* terrain);	// how many parts could not be deleted
	// Only of a flat ground. Length, height, width in metres
	const int LARGEST_GROUND = 60, HIGHEST_GROUND = 60;
	std::array<int, 3> sizeOfGround(CKObject* terrain);
	void setSizeOfGround(EditorUI::EditorInterface& ui, CKObject* terrain, const std::array<int, 3>& size);

	// Handles at its sides and corners and above it, for the mouse. Returns true if the mouse is at one of them
	bool resizeGround(EditorUI::EditorInterface& ui, CKObject* terrain);

	// Where heroes slide down. It is kept in the model, as a tiny difference in how solid the color of a corner is
	bool slidesDown(uint32_t color);
	void setSliding(uint32_t& color, bool on);
	bool slidesDown(const RwGeometry& model, const std::array<uint16_t, 3>& corners);	// a triangle

	// What is painted on a part of it
	struct TerrainPicture {
		std::string texture;				// empty: the one of the floor
		float size = 0.0f;					// metres until it repeats
		auto operator<=>(const TerrainPicture&) const = default;
	};
	// A model can have one texture only, so there is one for each. See facts/textures-in-models.md
	struct TerrainPart {
		TerrainPicture picture;
		std::shared_ptr<RwMiniClump> model;
		bool soft = false;					// a thin layer above the others that fades out, so that two textures blend
		bool operator==(const TerrainPart&) const = default;
	};
	std::vector<TerrainPart> partsOfTerrain(CKObject* terrain);		// the soft ones come last
	void blendOldPiles(KEnvironment& kenv);	// those of an older version of the editor have hard borders between textures
	// The whole side at this place of a flat ground or the test hill. slide: 1 on, 0 off, -1 as it is. Empty if nothing changes
	std::vector<TerrainPart> paintSide(KEnvironment& kenv, CNode* terrain, const Vector3& place, int slide, const TerrainPicture* picture);
	// Makes sure that a sector has this texture
	bool bringTexture(EditorUI::EditorInterface& ui, int sector, const std::string& texture);
	float sizeOfFloorPicture(KEnvironment& kenv, int sector);

	// Any shape. Its corners are in the place of the level, moved by `origin`
	struct TerrainShape {
		std::vector<Vector3> corners;
		std::vector<float> light;									// 1 is as bright as the floor
		std::vector<uint8_t> slide;									// heroes slide down here. Can be empty
		std::vector<std::array<float, 2>> picture;					// x and z where the picture is taken from. Empty: straight from above
		std::vector<uint16_t> look;									// of each corner: which of `looks`. Empty: the first
		std::vector<TerrainPicture> looks = { TerrainPicture() };
		std::vector<std::array<uint16_t, 3>> triangles;				// counter-clockwise from outside
	};
	// With the picture of the floor, which goes on without a visible border
	std::vector<TerrainPart> makePileModel(KEnvironment& kenv, int sector, const TerrainShape& shape, const Vector3& origin);
	std::string freePileName(KEnvironment& kenv);
	CNode* findTerrain(KEnvironment& kenv, const std::string& name, int sector = -1);	// -1: in all sectors
	std::shared_ptr<RwMiniClump> modelOfTerrain(CKObject* terrain);	// all parts together, without the soft ones. The material of a triangle is the number of its part
	// Makes it if there is none with this name. The walking map is not changed yet
	CNode* setPile(EditorUI::EditorInterface& ui, const std::string& name, int sector, const std::vector<TerrainPart>& parts, const Matrix& place);

	// Makes the grounds of all terrain again: those of an older version of the editor have fewer walls
	void refreshGrounds(KEnvironment& kenv);

	// Puts higher grounds before lower ones in the lists of the own sectors. Returns how many lists changed
	int orderGrounds(KEnvironment& kenv);

	void terrainWindow(EditorUI::EditorInterface& ui, CKObject* terrain);	// settings in the Details window

	// Walking maps of the game are mostly free below this, and mostly walls above it
	const float STEEPEST_WALK = 40.0f;
}
