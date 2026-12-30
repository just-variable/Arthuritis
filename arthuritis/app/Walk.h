#pragma once

#include "vecmat.h"

#include <vector>

struct CGround;
struct KEnvironment;
namespace EditorUI { struct EditorInterface; struct CameraKeys; }

namespace arthuritis {
	// Walking through the level instead of flying, on the floors and against the walls that the game uses for the heroes.
	// Pressing Space twice switches, as in Minecraft. The size, speed and gravity are guessed, not taken from the game
	struct Walk {
		static constexpr float EYES = 1.6f, RADIUS = 0.35f, STEP = 0.5f;	// highest step that needs no jump
		static constexpr float SPEED = 7.0f, FAST = 14.0f, GRAVITY = 25.0f, JUMP = 9.0f;

		bool active = false;
		bool onFloor = false;
		int rescued = 0;			// how often the user fell out of the level and was put back
		float feet(const EditorUI::EditorInterface& ui) const;	// height

		// Moves the camera. Returns false if the user flies: then the editor moves it
		bool move(EditorUI::EditorInterface& ui, const EditorUI::CameraKeys& keys, float seconds);
		void start(EditorUI::EditorInterface& ui);
		void levelChanged() { active = false; }
	private:
		struct Wall { Vector3 a, b; float low, high; };
		struct Floor { Vector3 a, b, c; };
		std::vector<Wall> m_walls;
		std::vector<Floor> m_floors;
		float m_fall = 0.0f;		// speed upwards
		float m_smooth = 0.0f;		// the eyes follow a step a little later
		bool m_landed = false;		// was on a floor since the start
		Vector3 m_eyes, m_safe;		// where the camera was left, and the last place on a floor
		uint32_t m_lastSpace = 0;
		int m_levelLoads = -1;

		void collect(KEnvironment& kenv, const Vector3& feet, float reach);
		bool floorBelow(const Vector3& feet, float& height) const;
		bool blocks(const Wall& wall, float height) const { return wall.high > height + STEP && wall.low < height + EYES; }
		bool wallBetween(const Vector3& from, const Vector3& to) const;
		void pushOut(Vector3& feet) const;
	};
}
