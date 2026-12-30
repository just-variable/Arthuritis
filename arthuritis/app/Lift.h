#pragma once

#include <string>

struct CKHook;
struct Vector3;
namespace GameX2 { struct CKHkPlatform; }

namespace arthuritis {
	// Moving platforms (2,233). What the numbers mean was read from the game code, see facts/adding-lifts-and-bridges.md
	struct LiftSettings {
		float up = 0.0f, forward = 0.0f, side = 0.0f;	// how far it goes, in metres. Forward and side as it stands
		float speed = 2.0f, back = 2.0f, pause = 2.0f;	// metres per second, seconds at both ends
		bool byItself = true;	// back and forth without a rule
	};
	LiftSettings liftSettings(const GameX2::CKHkPlatform* lift);
	void setLift(GameX2::CKHkPlatform* lift, const LiftSettings& settings);
	// A copy forgets the way of the original and gets a simple one
	void newLift(GameX2::CKHkPlatform* lift);
	std::string liftSize(const GameX2::CKHkPlatform* lift);	// "4 x 2 m"
	bool tilts(const GameX2::CKHkPlatform* lift);	// under the weight of a hero

	void liftWindow(GameX2::CKHkPlatform* lift);	// the settings in the Details window
}
