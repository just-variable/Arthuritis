#include "ArthuritisShell.h"
#include "AddThings.h"
#include "Names.h"
#include "Picker.h"
#include "EditorUI/EnglishNames.h"

#include "EditorInterface.h"
#include "KEnvironment.h"
#include "imguiimpl.h"
#include "window.h"

#include <imgui/imgui.h>
#include <SDL2/SDL.h>

using namespace EditorUI;

void arthuritis::Shell::toolbar(EditorInterface& ui, const ToolbarTools& tools)
{
	// Short names, also for the old windows
	names().update(ui);
	if (!EnglishNames::shortNames)
		EnglishNames::shortNames = [](CKObject* object) -> const std::string& { return names().of(object); };

	installPickers(map);

	if (const std::string& opened = ui.openedLevelText(); opened != m_windowTitle) {
		m_windowTitle = opened;
		SDL_SetWindowTitle(ui.g_window->getSDLWindow(), ("Arthuritis - " + m_windowTitle).c_str());
	}

	tools.groupStart("Level");
	tools.button("Main", &ui.wndShowMain, 0, "Load and save the level, and choose what the 3D view shows.");
	tools.button("Scene graph", &ui.wndShowSceneGraph, 1, "All visible things in the level, sector by sector.");
	tools.groupEnd();
	tools.separator();

	// The old windows, until the logic map, the list and the details replace them
	tools.groupStart("Logic");
	tools.button("Find", &find.show, 4, "One list to find everything: objects, rules, cutscenes, sounds and more. (Ctrl + F)");
	tools.button("Add", &adding.show, 11, "Puts a new plate or gate into the level, and makes new rules.");
	tools.button("Logic map", &map.showMap, 10, "What causes what: objects, rules, scenes and sounds with lines between them.");
	tools.button("Details", &map.showDetails, 15, "Everything about the selected thing.");
	tools.button("Lines in the level", &map.levelLines.show, 2, "Lines in the 3D view from the selected thing to everything it is connected to.\nThe arrow points at what is changed.");
	tools.button("What happens if...?", &map.whatIf.show, 17, "Choose an event, such as stepping on a plate, and see step by step what follows.\nAlso shows rules that look broken.");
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
		ImGui::MenuItem("French names", nullptr, &names().useFrench);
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
	map.logicNeeded = find.show || adding.show;
	map.windows(ui);
	find.window(ui, map);
	adding.window(ui, map);
	map.removing.window(ui, map);	// the last one
}

void arthuritis::Shell::hookMoved(EditorInterface& ui, CKHook* hook)
{
	arthuritis::hookMoved(ui, hook);
}

void arthuritis::Shell::removeAsked(EditorInterface& ui, CKHook* hook)
{
	map.removing.ask(ui, (CKObject*)hook);
}

void arthuritis::Shell::adjustCarried(EditorInterface& ui, CKSceneNode* node, Matrix& place)
{
	stickToFloor(ui, node, place);
}

void arthuritis::Shell::removeBeaconAsked(EditorInterface& ui, CKBeaconKluster* kluster)
{
	if (kluster) map.removing.ask(ui, (CKObject*)kluster);
}

void arthuritis::Shell::beaconCopied(EditorInterface& ui, CKBeaconKluster* kluster, int handlerIndex)
{
	nameMarker(ui, kluster, handlerIndex);
}

void arthuritis::Shell::adjustCarriedBeacon(EditorInterface& ui, CKBeaconKluster* kluster, int handlerId, Matrix& place)
{
	const Vector3 position = place.getTranslationVector();
	float height;
	if (kluster && isAdded(ui.kenv, (CKObject*)kluster) && floorAt(ui, position, nullptr, height) && position.y - height < 4.0f)
		place._42 = height + markerAboveFloor(handlerId);
}

CSGBranch* arthuritis::Shell::beaconModel(EditorInterface& ui, CKObject* handler)
{
	return modelOfPool(ui, handler);
}
