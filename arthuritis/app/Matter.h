#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "Terrain.h"
#include "WalkingMap.h"
#include "vecmat.h"

struct CGround;
struct CKObject;
struct CNode;
struct RwMiniClump;
namespace EditorUI { struct EditorInterface; }

namespace arthuritis {
	struct MapWindow;

	// The top of a pile of matter, on a grid of one metre that is the same for the whole level. Like sand: matter falls straight down,
	// and slides down where the pile is too steep. There is no file for it: the model of a pile has its corners on the grid, so the heights
	// are read from there again. See facts/terrain.md
	struct Heights {
		int x = 0, z = 0, width = 0, depth = 0;	// of the first point, and the number of points
		std::vector<float> top, base;			// base: the ground below it. NaN: there is none, and no matter either
		std::vector<uint8_t> slide;				// painted: heroes slide down here
		std::vector<uint16_t> look, side;		// of the square from this point to the next ones: which of `looks`, for the top and for vertical sides
		std::vector<TerrainPicture> looks = { TerrainPicture() };	// the first one is the floor
		std::vector<uint8_t> joined;			// 1: to the next point in x, 2: in z. Always a slope, however steep. Otherwise a big difference is a vertical side

		size_t at(int px, int pz) const { return (size_t)(pz - z) * width + (px - x); }
		bool contains(int px, int pz) const { return px >= x && pz >= z && px < x + width && pz < z + depth; }
		float matter(size_t i) const { return top[i] > base[i] ? top[i] - base[i] : 0.0f; }	// also 0 without ground
		bool empty() const;
	};

	Vector3 mouseWay(EditorUI::EditorInterface& ui);	// from the camera, where the mouse or the crosshair points

	struct MatterTool {
		bool show = false;
		enum Mode { OFF, DROP, ERASE, SMOOTH, SLIDE, WALK, TEXTURE } mode = OFF;
		bool sand = true;			// matter slides down where it is too steep. Without, sides can be vertical
		bool soft = true;			// only without sand: Erase takes less away at the edge of the circle
		float size = 4.0f;			// of the ball, in metres
		TerrainPicture picture;		// for the brush
		float steepest = 35.0f;		// where matter starts to slide, in degrees

		bool active() const { return show && mode != OFF; }
		void window(EditorUI::EditorInterface& ui, MapWindow& map);	// also works with the mouse in the 3D view
		void draw3D(EditorUI::EditorInterface& ui);
		CNode* addGround(EditorUI::EditorInterface& ui, MapWindow& map, TerrainKind kind);	// in front of the camera

		// Everything the mouse does. finish: when the button is let go
		void work(EditorUI::EditorInterface& ui, Mode what, const Vector3& place);
		void finish(EditorUI::EditorInterface& ui, MapWindow& map);
		bool canUndo() const { return !m_undo.empty(); }
		void undo(EditorUI::EditorInterface& ui, MapWindow& map);
		void forget();				// another level was opened

	private:
		struct Ball { Vector3 place; float size; uint32_t start; };
		struct Before { std::string name; std::vector<TerrainPart> parts; Matrix place; int sector; };	// no parts: it was not there
		std::map<std::string, Heights> m_work;	// piles that are being changed
		std::vector<Before> m_stroke;
		std::vector<BlockedSquare> m_blocked;	// by these piles on the walking map, before the button was pressed
		std::vector<std::vector<Before>> m_undo;
		std::vector<Ball> m_falling;
		std::string m_last, m_message;
		Vector3 m_mouse, m_aim, m_way, m_from;
		bool m_onGround = false, m_pressed = false, m_removed = false;
		uint32_t m_next = 0;
		int m_levelLoads = -1;
		struct Picture { std::string name; int sector; bool onFloors; };	// sector: where it is from, -1 the whole level
		std::vector<Picture> m_pictures;	// without those one can see through
		bool m_allPictures = false, m_listed = false;
		char m_search[64] = "";
		void listPictures(EditorUI::EditorInterface& ui);
		void pictureWindow(EditorUI::EditorInterface& ui);

		Heights& open(EditorUI::EditorInterface& ui, CNode* pile, int sector);
		void store(EditorUI::EditorInterface& ui, const std::string& name, int sector);
		void remember(EditorUI::EditorInterface& ui, const std::string& name, int sector);
		void mouse(EditorUI::EditorInterface& ui, MapWindow& map);
		void paint(EditorUI::EditorInterface& ui, Mode what, const Vector3& place, int sector);	// what is not a pile: the whole side
		bool groundToHill(EditorUI::EditorInterface& ui, const Vector3& place, int sector);	// the flat ground at this place. False: it stays one
		void letGo(EditorUI::EditorInterface& ui, MapWindow& map);	// of removed piles: they can still be selected
	};
}
