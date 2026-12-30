#pragma once
#include <string>

#include "AddWindow.h"
#include "EditorShell.h"
#include "FindWindow.h"
#include "MapWindow.h"
#include "Walk.h"

namespace arthuritis {
	struct Shell : EditorUI::EditorShell {
		const char* title() override { return "Arthuritis, based on XXL Editor by AdrienTD"; }
		void toolbar(EditorUI::EditorInterface& ui, const EditorUI::ToolbarTools& tools) override;
		void windows(EditorUI::EditorInterface& ui) override;
		bool moveCamera(EditorUI::EditorInterface& ui, const EditorUI::CameraKeys& keys, float seconds) override { return walk.move(ui, keys, seconds); }
		void removeBeaconAsked(EditorUI::EditorInterface& ui, CKBeaconKluster* kluster) override;
		void beaconCopied(EditorUI::EditorInterface& ui, CKBeaconKluster* kluster, int handlerIndex) override;
		void adjustCarriedBeacon(EditorUI::EditorInterface& ui, CKBeaconKluster* kluster, int handlerId, Matrix& place) override;
		CSGBranch* beaconModel(EditorUI::EditorInterface& ui, CKObject* handler) override;
		void hookMoved(EditorUI::EditorInterface& ui, CKHook* hook) override;
		void removeAsked(EditorUI::EditorInterface& ui, CKHook* hook) override;
		void adjustCarried(EditorUI::EditorInterface& ui, CKSceneNode* node, Matrix& place) override;

		MapWindow map;
		FindWindow find;
		AddWindow adding;
		Walk walk;
	
private:
	std::string m_windowTitle;
};
}
