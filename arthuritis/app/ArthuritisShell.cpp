#include "ArthuritisShell.h"
#include "Light.h"
#include "AddThings.h"
#include "GameGrounds.h"
#include "Fences.h"
#include "Terrain.h"
#include "Names.h"
#include "WalkingMap.h"
#include "Picker.h"
#include "EditorUI/EnglishNames.h"

#include "EditorInterface.h"
#include "KEnvironment.h"
#include "CoreClasses/CKGroup.h"
#include "CoreClasses/CKLogic.h"
#include "GameClasses/CKGameX2.h"
#include "imguiimpl.h"
#include "window.h"

#include <imgui/imgui.h>
#include <SDL2/SDL.h>

using namespace EditorUI;

void arthuritis::Shell::toolbar(EditorInterface& ui, const ToolbarTools& tools)
{
	together.update(ui, map);	// before all windows: it can remove things and pictures that they show
	// Short names, also for the old windows
	names().update(ui);
	if (!EnglishNames::shortNames)
		EnglishNames::shortNames = [](CKObject* object) -> const std::string& { return names().of(object); };

	installPickers(map);
	adding.together = &together;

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
	tools.button("Find", &find.show, 4, "One list to find everything: objects, triggers, cutscenes, sounds and more. (Ctrl + F)");
	tools.button("Add", &adding.show, 11, "Puts new things into the level, such as plates, gates and lifts.");
	tools.button("Terrain", &matter.show, 3, "Shape the ground with balls of matter: drop them, pile them up, take some away.");
	tools.button("Logic map", &map.showMap, 10, "What causes what: objects, triggers, scenes and sounds with lines between them.");
	tools.button("Details", &map.showDetails, 15, "Everything about the selected thing.");
	tools.button("Lines in the level", &map.levelLines.show, 2, "Lines in the 3D view from the selected thing to everything it is connected to.\nThe arrow points at what is changed.");
	tools.button("What happens if...?", &map.whatIf.show, 17, "Choose an event, such as stepping on a plate, and see step by step what follows.\nAlso shows triggers that look broken.");
	tools.button("Hooks", &ui.wndShowHooks, 5, "Things that do something, such as doors, plates and enemies.");
	tools.button("Triggers", &map.triggers.show, 7, "The triggers of the selected thing: WHEN something happens, DO something.\nHere you change them and make new ones.");
	tools.button("Detectors", &ui.wndShowDetectors, 8, "Areas that notice when someone enters or leaves them.");
	tools.button("Counters", &ui.wndShowCounters, 21, "Counters and timers that the triggers use.");
	tools.groupEnd();
	tools.separator();

	tools.groupStart("More");
	tools.button("Cutscenes", &scenes.show, 20, "Cutscenes, dialogues and cameras of this level.\nSee step by step what happens, look through the cameras and listen to the voices.");
	tools.button("Voice lines", &voices.show, 23, "Everything the characters say, in all levels.\nListen to it, or save it as MP3 or WAV files.");
	tools.button("Together", &together.show, 12, "Edit a level with somebody on another PC.");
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
		ImGui::MenuItem("Old window for triggers", nullptr, &ui.wndShowTriggers);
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

// The new fights are moved as a whole, with their borders, the places where enemies appear and the zone that starts them
bool arthuritis::Shell::squadMoved(EditorInterface& ui, CKGrpSquadX2* squad, const Matrix& place)
{
	auto* fight = squad->parentGroup ? squad->parentGroup->dyncast<GameX2::CKGrpFightZone>() : nullptr;
	if (!fight || squad->phases.empty() || !canBeRemoved(ui.kenv, fight)) return false;
	Vector3 to = place.getTranslationVector();
	if (float height; ui.carry.active && !ui.g_window->isAltPressed() && floorAt(ui, to, nullptr, height) && to.y - height < 4.0f) to.y = height;
	if (m_movedFight != fight || m_movedVersion != (int)map.logic.version()) {
		m_movedFight = fight;
		m_movedVersion = (int)map.logic.version();
		m_movedStart = planRemoval(ui, fight).start;
	}
	if (squad == archersOf(ui.kenv, fight)) {	// they have their own sword
		moveArchers(ui.kenv, fight, to);
		return ui.showSquadBoxes = m_fightMoved = true;
	}
	const Matrix& old = squad->phases[0].mat;
	const Vector3 way = to - Vector3(old._41, old._42, old._43);
	moveFight(fight, to);
	moveCage(ui, fight, way);
	if (m_movedStart) {
		auto& shape = m_movedStart->cast<CKDetectorEvent>()->dbGeometry->mgShape;
		if (auto* box = std::get_if<AABoundingBox>(&shape)) {
			box->lowCorner += way;
			box->highCorner += way;
		}
		else if (auto* ball = std::get_if<BoundingSphere>(&shape)) ball->center += way;
	}
	ui.showSquadBoxes = m_fightMoved = m_swordMoved = true;
	return true;
}

// The places where enemies of the new fights appear
std::vector<EditorUI::ShellSpot> arthuritis::Shell::spots(EditorInterface& ui)
{
	std::vector<EditorUI::ShellSpot> list;
	const int sector = sectorOfFights(ui.kenv);
	if (ui.kenv.version != KEnvironment::KVERSION_ARTHUR || sector <= 0 || !ui.isSectorShown(sector)) return list;
	for (CKObject* object : ui.kenv.levelObjects.getClassType<GameX2::CKGrpFightZone>().objects) {
		if (!isAdded(ui.kenv, object)) continue;	// the fights of the game have beacons there
		auto& places = object->cast<GameX2::CKGrpFightZone>()->fightData.spawnPoints;
		for (int i = 0; i < normalPlaces(object->cast<GameX2::CKGrpFightZone>()); ++i) list.push_back({ object, i, places[i].position });
	}
	return list;
}

void arthuritis::Shell::moveSpot(EditorInterface& ui, const EditorUI::ShellSpot& spot, const Vector3& place)
{
	auto* fight = spot.owner->cast<GameX2::CKGrpFightZone>();
	auto& point = fight->fightData.spawnPoints[spot.number];
	point.position = place;
	if (ui.carry.active && !ui.g_window->isAltPressed()) placeOnFloor(ui, point.position, dropsFromAbove(point.flags));
	placesChanged(fight);
	m_fightMoved = true;
}

int arthuritis::Shell::copySpot(EditorInterface& ui, const EditorUI::ShellSpot& spot)
{
	auto* fight = spot.owner->cast<GameX2::CKGrpFightZone>();
	const auto old = fight->fightData.spawnPoints[spot.number];
	const int number = addSpawnPlace(fight, old.position);
	if (number != -1) fight->fightData.spawnPoints[number].flags = old.flags;
	placesChanged(fight);
	return number;
}

bool arthuritis::Shell::removeSpot(EditorInterface& ui, const EditorUI::ShellSpot& spot)
{
	return removeSpawnPlace(spot.owner->cast<GameX2::CKGrpFightZone>(), spot.number);
}

void arthuritis::Shell::removeSquadAsked(EditorInterface& ui, CKGrpSquadX2* squad)
{
	if (canBeRemoved(ui.kenv, squad)) map.removing.ask(ui, squad);	// archers
	else if (squad->parentGroup) map.removing.ask(ui, squad->parentGroup.get());
}

bool arthuritis::Shell::showDetails(EditorInterface& ui)
{
	return map.selected() && (map.showDetails = true);
}

void arthuritis::Shell::windows(EditorInterface& ui)
{
	if (std::exchange(m_levelLoads, (int)ui.levelLoads) != (int)ui.levelLoads && ui.kenv.levelLoaded && ui.kenv.version == KEnvironment::KVERSION_ARTHUR) {
		giveTargets(ui.kenv);
		blendOldPiles(ui.kenv);
	}
	// Enemies need a walking map where the fight was put down
	if (m_fightMoved && !ui.g_window->getMouseDown(SDL_BUTTON_LEFT)) {
		m_fightMoved = false;
		const bool swordMoved = std::exchange(m_swordMoved, false);
		auto* fight = map.selected() ? map.selected()->dyncast<GameX2::CKGrpFightZone>() : nullptr;
		if (fight && fight->childGroup && fight->childGroup->isSubclassOf<CKGrpSquadX2>()) {
			Vector3 place = fight->childGroup->cast<CKGrpSquadX2>()->phases[0].mat.getTranslationVector();
			if (float height; floorAt(ui, place + Vector3(0.0f, 0.5f, 0.0f), nullptr, height)) {
				place.y = height;
				if (!hasWalkingMap(ui.kenv, place)) makeWalkingMap(ui, place);
			}
			if (swordMoved) placesToFloor(ui, fight);
			for (auto& spot : fight->fightData.spawnPoints)
				if (float height; floorAt(ui, spot.position, nullptr, height))
					if (const Vector3 floor(spot.position.x, height, spot.position.z); !hasWalkingMap(ui.kenv, floor)) makeWalkingMap(ui, floor);
		}
	}
	map.logicNeeded = find.show || adding.show || scenes.show || map.triggers.show;
	map.windows(ui);
	find.window(ui, map);
	adding.window(ui, map);
	voices.window(ui);
	scenes.window(ui, map);
	matter.window(ui, map);
	map.removing.window(ui, map);	// the last one
	together.window(ui, map);
}

void arthuritis::Shell::hookMoved(EditorInterface& ui, CKHook* hook)
{
	arthuritis::hookMoved(ui, hook);
}

void arthuritis::Shell::sceneryMoved(EditorInterface& ui, CKSceneNode* node)
{
	CKObject* object = (CKObject*)node;
	if (isNewScenery(ui.kenv, object)) newSceneryMoved(ui, object);
	if (isTerrain(ui.kenv, object)) terrainMoved(ui, object);
}

void arthuritis::Shell::removeSceneryAsked(EditorInterface& ui, CKSceneNode* node)
{
	map.removing.ask(ui, (CKObject*)node);
}

void arthuritis::Shell::removeAsked(EditorInterface& ui, CKHook* hook)
{
	map.removing.ask(ui, (CKObject*)hook);
}

const char* arthuritis::Shell::mouseTool()
{
	if (!matter.active()) return nullptr;
	switch (matter.mode) {
	case MatterTool::DROP: return "TERRAIN   Hold the left button: drop matter   Mouse wheel: size of the ball   Escape: stop";
	case MatterTool::SLIDE: return "TERRAIN   Hold the left button: paint where heroes slide down   Mouse wheel: size   Escape: stop";
	case MatterTool::WALK: return "TERRAIN   Hold the left button: paint where heroes can walk again   Mouse wheel: size   Escape: stop";
	case MatterTool::TEXTURE: return "TERRAIN   Hold the left button: paint the texture, or click a side of a ground   Mouse wheel: size   Escape: stop";
	case MatterTool::ERASE: return "TERRAIN   Hold the left button: take matter away   Mouse wheel: size of the ball   Escape: stop";
	}
	return "TERRAIN   Hold the left button: smooth   Mouse wheel: size of the ball   Escape: stop";
}

bool arthuritis::Shell::canResize(EditorInterface& ui) { return isFlatGround(ui.kenv, map.selected()); }
bool arthuritis::Shell::resizeTool(EditorInterface& ui) { return resizeGround(ui, map.selected()); }

void arthuritis::Shell::beforeSave(EditorInterface& ui)
{
	arthuritis::refreshGrounds(ui.kenv);
	arthuritis::orderGrounds(ui.kenv);	// first without the copies, so that it stays like this afterwards
	if (arthuritis::cutFloors(ui.kenv)) arthuritis::orderGrounds(ui.kenv);
}

void arthuritis::Shell::afterSave(EditorInterface& ui)
{
	arthuritis::restoreFloors(ui.kenv);
}

void arthuritis::Shell::draw3D(EditorInterface& ui)
{
	if (ui.kenv.version != KEnvironment::KVERSION_ARTHUR || !ui.kenv.levelLoaded) return;
	together.draw3D(ui);
	matter.draw3D(ui);
	const uint32_t yellow = 0xFFFFE040;
	for (auto& line : lightLines(ui.kenv, map.selected())) {
		if (!ui.isSectorShown(line.sector)) continue;
		// A line is only one pixel wide
		for (const Vector3& side : { Vector3(0.0f, 0.0f, 0.0f), Vector3(0.0f, 0.02f, 0.0f), Vector3(0.02f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 0.02f) })
			ui.gfx->drawLine3D(line.from + side, line.to + side, yellow);
	}
}

void arthuritis::Shell::adjustCarried(EditorInterface& ui, CKSceneNode* node, Matrix& place)
{
	stickToFloor(ui, node, place);
}

void arthuritis::Shell::removeBeaconAsked(EditorInterface& ui, CKBeaconKluster* kluster)
{
	if (kluster) map.removing.ask(ui, (CKObject*)kluster);
}

void arthuritis::Shell::removeDetectorAsked(EditorInterface& ui, CKDetectorBase* detector)
{
	map.removing.ask(ui, (CKObject*)detector);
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
