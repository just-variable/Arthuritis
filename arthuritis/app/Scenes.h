#pragma once

#include <map>
#include <string>
#include <vector>

#include "Voices.h"
#include "vecmat.h"

struct CKCameraBase;
struct CKCinematicNode;
struct CKCinematicScene;
struct CKObject;
struct CKSekens;
struct CKTrigger;
struct KEnvironment;

namespace arthuritis {
	// One thing that happens in a cutscene. See facts/how-cutscenes-work.md
	struct SceneStep {
		enum Kind { CAMERA, LINE, ANIMATION, WALK, TELEPORT, PAUSE, FILM, PICTURE, SOUND, EVENT, LOCK, OTHER };
		Kind kind = OTHER;
		CKCinematicNode* node = nullptr;		// of a spoken line: the step that starts the dialogue, or null if the trigger does
		float start = -1.0f, end = -1.0f;		// seconds after the scene started. start -1: never reached. end -1: until the end of the scene
		bool about = false;						// its end is a guess
		CKObject* actor = nullptr;				// who does it, or whom the camera watches
		CKCameraBase* camera = nullptr;
		float glide = 0.0f;						// seconds until the camera is there, 0: cut
		const CKSekens* dialogue = nullptr;		// LINE: what is said. Otherwise the step ends with a line of it
		int line = -1;
		CKTrigger* by = nullptr;				// this trigger starts it, not another step
	};

	struct SceneScript {
		std::vector<SceneStep> steps;			// in the order in which they happen
		struct Talk { const CKSekens* dialogue; float start; };
		std::vector<Talk> talks;				// recordings to play
		float length = 0.0f;
		bool ends = false;						// its END was reached
		bool repeats = false;					// goes round and round until something stops it
		struct Wait { CKTrigger* trigger; float time; };
		std::vector<Wait> waits;				// it goes on when these triggers do something. Times after that are as if they came at once
		std::vector<CKTrigger*> starters;
	};

	// Goes through the scene like the game does
	SceneScript scriptOf(KEnvironment& kenv, CKCinematicScene* scene, const std::map<const CKSekens*, Speech>& speech);
	std::vector<CKTrigger*> triggersWith(KEnvironment& kenv, const CKObject* target, int event);

	struct View { Vector3 from, to; };
	// progress: how far it is on its path, 0 to 1. Only for cameras that travel along one
	View viewOf(CKCameraBase* camera, float progress = 0.0f);
	const char* cameraKind(CKCameraBase* camera);
	std::vector<CKCameraBase*> camerasOf(KEnvironment& kenv);
}
