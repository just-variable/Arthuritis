#pragma once

#include "vecmat.h"

#include <functional>
#include <vector>

struct CKBeaconKluster;
struct CKDetectorBase;
struct CKGrpSquadX2;
struct CKHook;
struct CKObject;
struct CSGBranch;
struct CKSceneNode;

namespace EditorUI {
	struct EditorInterface;

	// Building blocks of the toolbar
	struct ToolbarTools {
		std::function<void(const char* title, bool* show, int icon, const char* description)> button;
		std::function<void(const char* title)> groupStart;
		std::function<void()> groupEnd, separator;
	};

	struct CameraKeys {
		Vector3 way;		// where the user wants to go, level
		bool fast = false, spacePressed = false;
	};

	// A place of the shell that is drawn as a red sphere and can be clicked and moved
	struct ShellSpot {
		CKObject* owner = nullptr;
		int number = 0;
		Vector3 position;
	};

	// Another program around the same editor, such as Arthuritis: it brings its own toolbar and windows.
	// Without a shell, the editor is the classic XXL Editor.
	struct EditorShell {
		virtual ~EditorShell() = default;
		virtual const char* title() = 0;
		virtual void toolbar(EditorInterface& ui, const ToolbarTools& tools) = 0;
		virtual void windows(EditorInterface& ui) = 0;
		// Moves the camera in another way than flying. Returns true if it did
		virtual bool moveCamera(EditorInterface& ui, const CameraKeys& keys, float seconds) { return false; }
		// A plate or gate was moved, with its grounds
		virtual void hookMoved(EditorInterface& ui, CKHook* hook) {}
		// The user pressed Delete on an object in the 3D view
		virtual void removeAsked(EditorInterface& ui, CKHook* hook) {}
		// The same for scenery: models that belong to no object
		virtual void sceneryMoved(EditorInterface& ui, CKSceneNode* node) {}
		virtual void removeSceneryAsked(EditorInterface& ui, CKSceneNode* node) {}
		// The same for beacons. The shell knows more about their objects than the editor
		virtual void removeDetectorAsked(EditorInterface& ui, CKDetectorBase* detector) {}
		virtual void removeBeaconAsked(EditorInterface& ui, CKBeaconKluster* kluster) {}
		virtual void beaconCopied(EditorInterface& ui, CKBeaconKluster* kluster, int handlerIndex) {}
		virtual void adjustCarriedBeacon(EditorInterface& ui, CKBeaconKluster* kluster, int handlerId, Matrix& place) {}
		virtual CSGBranch* beaconModel(EditorInterface& ui, CKObject* handler) { return nullptr; }
		// The sword of a squad was moved. Returns true if the shell moved the whole fight instead
		virtual bool squadMoved(EditorInterface& ui, CKGrpSquadX2* squad, const Matrix& place) { return false; }
		virtual void removeSquadAsked(EditorInterface& ui, CKGrpSquadX2* squad) {}
		virtual std::vector<ShellSpot> spots(EditorInterface& ui) { return {}; }
		virtual void moveSpot(EditorInterface& ui, const ShellSpot& spot, const Vector3& place) {}
		virtual int copySpot(EditorInterface& ui, const ShellSpot& spot) { return -1; }	// the number of the new one
		virtual bool removeSpot(EditorInterface& ui, const ShellSpot& spot) { return false; }
		// Opens its own window about the selected thing, if it has something to show
		virtual bool showDetails(EditorInterface& ui) { return false; }
		// A tool of the shell works with the mouse in the 3D view: clicks select nothing. Returns the help for the bottom line, or null
		virtual const char* mouseTool() { return nullptr; }
		// Handles to change the size of the selected thing. resizeTool is called every frame meanwhile, and returns true if the mouse is at a handle
		virtual bool canResize(EditorInterface& ui) { return false; }
		virtual bool resizeTool(EditorInterface& ui) { return false; }
		// Last changes before the level is written
		virtual void beforeSave(EditorInterface& ui) {}
		virtual void afterSave(EditorInterface& ui) {}
		// Lines of its own in the 3D view
		virtual void draw3D(EditorInterface& ui) {}
		// An object is carried: the shell can correct its place, for example put it on the floor
		virtual void adjustCarried(EditorInterface& ui, CKSceneNode* node, Matrix& place) {}
	};
}
