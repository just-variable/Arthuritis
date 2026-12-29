#include "ArthuritisShell.h"

#include "EditorInterface.h"
#include "KEnvironment.h"
#include "imguiimpl.h"

#include <imgui/imgui.h>

using namespace EditorUI;

void arthuritis::Shell::toolbar(EditorInterface& ui, const ToolbarTools& tools)
{
	tools.groupStart("Level");
	tools.button("Main", &ui.wndShowMain, 0, "Load and save the level, and choose what the 3D view shows.");
	tools.button("Scene graph", &ui.wndShowSceneGraph, 1, "All visible things in the level, sector by sector.");
	tools.groupEnd();
	tools.separator();

	// The old windows, until the logic map, the list and the details replace them
	tools.groupStart("Logic");
	tools.button("Logic map", &map.showMap, 10, "What causes what: objects, rules, scenes and sounds with lines between them.");
	tools.button("Details", &map.showDetails, 15, "Everything about the selected thing.");
	tools.button("Hooks", &ui.wndShowHooks, 5, "Things that do something, such as doors, plates and enemies.");
	tools.button("Triggers", &ui.wndShowTriggers, 7, "Rules: WHEN something happens, DO something.");
	tools.button("Detectors", &ui.wndShowDetectors, 8, "Areas that notice when someone enters or leaves them.");
	tools.button("Counters", &ui.wndShowCounters, 21, "Counters and timers that the rules use.");
	tools.groupEnd();
	tools.separator();

	tools.groupStart("More");
	bool openAdvanced = false;
	tools.button("Advanced", &openAdvanced, 16, "All other windows of the old editor.");
	bool resetWindows = false;
	tools.button("Reset windows", &resetWindows, 9, "Puts all windows back to their first place.\nYou can drag every window out of the program, also to another screen.");
	if (resetWindows) {
		ImGuiImpl_ResetWindows();
		map.windowsReset();
	}
	tools.button("Information", &ui.wndShowAbout, 18, "About the editor.");
	if (openAdvanced)
		ImGui::OpenPopup("AdvancedMenu");
	if (ImGui::BeginPopup("AdvancedMenu")) {
		ImGui::SeparatorText("World");
		ImGui::MenuItem("Beacons", nullptr, &ui.wndShowBeacons);
		ImGui::MenuItem("Grounds and walls", nullptr, &ui.wndShowGrounds);
		ImGui::MenuItem("Pathfinding", nullptr, &ui.wndShowPathfinding);
		ImGui::MenuItem("Lines", nullptr, &ui.wndShowLines);
		ImGui::MenuItem("Enemy squads", nullptr, &ui.wndShowSquads);
		ImGui::SeparatorText("Pictures, models and sounds");
		ImGui::MenuItem("Textures", nullptr, &ui.wndShowTextures);
		ImGui::MenuItem("Clones", nullptr, &ui.wndShowClones);
		ImGui::MenuItem("Animation viewer", nullptr, &ui.wndShowAnimViewer);
		ImGui::MenuItem("Sounds", nullptr, &ui.wndShowSounds);
		ImGui::MenuItem("Music", nullptr, &ui.wndShowMusic);
		ImGui::SeparatorText("Scenes and texts");
		ImGui::MenuItem("Cameras", nullptr, &ui.wndShowCamera);
		ImGui::MenuItem("Cutscenes", nullptr, &ui.wndShowCinematic);
		ImGui::MenuItem("Dialogues", nullptr, &ui.wndShowSekens);
		ImGui::MenuItem("Texts and fonts", nullptr, &ui.wndShowLocale);
		ImGui::SeparatorText("For experts");
		ImGui::MenuItem("All objects", nullptr, &ui.wndShowObjects);
		ImGui::MenuItem("Object inspector", nullptr, &ui.wndShowObjInspector);
		ImGui::MenuItem("Collision", nullptr, &ui.wndShowCollision);
		ImGui::MenuItem("Unfinished features", nullptr, &ui.wndShowMisc);
		ImGui::EndPopup();
	}
	tools.groupEnd();
	if (ui.shownSectors.size() > 1) {
		tools.separator();
		tools.groupStart("Sectors (green = shown)");
		ImGui::BeginGroup();
		ui.IGSectorSelector();
		ImGui::EndGroup();
		ImGui::SameLine();
		tools.groupEnd();
	}
}

void arthuritis::Shell::windows(EditorInterface& ui)
{
	map.windows(ui);
}
