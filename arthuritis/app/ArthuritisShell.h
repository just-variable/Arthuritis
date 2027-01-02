#pragma once
#include <string>

#include "AddWindow.h"
#include "EditorShell.h"
#include "FindWindow.h"
#include "MapWindow.h"
#include "Matter.h"
#include "SceneWindow.h"
#include "Together.h"
#include "VoiceWindow.h"
#include "Walk.h"

namespace arthuritis {
	struct Shell : EditorUI::EditorShell {
		const char* title() override { return "Arthuritis, based on XXL Editor by AdrienTD"; }
		void toolbar(EditorUI::EditorInterface& ui, const EditorUI::ToolbarTools& tools) override;
		void windows(EditorUI::EditorInterface& ui) override;
		bool moveCamera(EditorUI::EditorInterface& ui, const EditorUI::CameraKeys& keys, float seconds) override { return walk.move(ui, keys, seconds); }
		void removeDetectorAsked(EditorUI::EditorInterface& ui, CKDetectorBase* detector) override;
		void removeBeaconAsked(EditorUI::EditorInterface& ui, CKBeaconKluster* kluster) override;
		void beaconCopied(EditorUI::EditorInterface& ui, CKBeaconKluster* kluster, int handlerIndex) override;
		void adjustCarriedBeacon(EditorUI::EditorInterface& ui, CKBeaconKluster* kluster, int handlerId, Matrix& place) override;
		CSGBranch* beaconModel(EditorUI::EditorInterface& ui, CKObject* handler) override;
		void hookMoved(EditorUI::EditorInterface& ui, CKHook* hook) override;
		void sceneryMoved(EditorUI::EditorInterface& ui, CKSceneNode* node) override;
		void removeSceneryAsked(EditorUI::EditorInterface& ui, CKSceneNode* node) override;
		void removeAsked(EditorUI::EditorInterface& ui, CKHook* hook) override;
		bool squadMoved(EditorUI::EditorInterface& ui, CKGrpSquadX2* squad, const Matrix& place) override;
		void removeSquadAsked(EditorUI::EditorInterface& ui, CKGrpSquadX2* squad) override;
		std::vector<EditorUI::ShellSpot> spots(EditorUI::EditorInterface& ui) override;
		void moveSpot(EditorUI::EditorInterface& ui, const EditorUI::ShellSpot& spot, const Vector3& place) override;
		int copySpot(EditorUI::EditorInterface& ui, const EditorUI::ShellSpot& spot) override;
		bool removeSpot(EditorUI::EditorInterface& ui, const EditorUI::ShellSpot& spot) override;
		bool showDetails(EditorUI::EditorInterface& ui) override;
		const char* mouseTool() override;
		bool canResize(EditorUI::EditorInterface& ui) override;
		bool resizeTool(EditorUI::EditorInterface& ui) override;
		void beforeSave(EditorUI::EditorInterface& ui) override;
		void afterSave(EditorUI::EditorInterface& ui) override;
		void draw3D(EditorUI::EditorInterface& ui) override;
		void adjustCarried(EditorUI::EditorInterface& ui, CKSceneNode* node, Matrix& place) override;

		MapWindow map;
		FindWindow find;
		AddWindow adding;
		Walk walk;
		Together together;
		VoiceWindow voices;
		SceneWindow scenes;
		MatterTool matter;
	
private:
	std::string m_windowTitle;
	// The fight that is being moved, the zone that starts it, and when that was looked up
	CKObject *m_movedFight = nullptr, *m_movedStart = nullptr;
	int m_movedVersion = -1, m_levelLoads = -1;
	bool m_fightMoved = false, m_swordMoved = false;
};
}
