#include "AddWindow.h"
#include "AddThings.h"
#include "WalkingMap.h"
#include "Lift.h"
#include "MapWindow.h"
#include "Names.h"

#include "EditorInterface.h"
#include "KEnvironment.h"
#include "CoreClasses/CKHook.h"
#include "CoreClasses/CKLogic.h"
#include "CoreClasses/CKNode.h"
#include "GameClasses/CKGameOG.h"
#include "GameClasses/CKGameX2.h"
#include "CoreClasses/CKService.h"

#include <imgui/imgui.h>
#include <fmt/format.h>

using namespace arthuritis;
using EditorUI::EditorInterface;

// A removed thing with the same number may have had a name of its own
void arthuritis::forgetOldName(CKObject* object)
{
	if (names().isFavourite(object)) names().setFavourite(object, false);
	if (names().isOwn(object)) names().setOwn(object, "");
}

bool arthuritis::newRuleButtons(EditorInterface& ui, MapWindow& map, CKObject* sender)
{
	const auto slots = eventSlots(ui, sender);
	bool first = true;
	for (auto& s : slots) {
		const float width = ImGui::CalcTextSize(s.word.c_str()).x + ImGui::GetStyle().FramePadding.x * 2.0f;
		if (!first) {
			ImGui::SameLine();
			if (ImGui::GetContentRegionAvail().x < width) ImGui::NewLine();
		}
		first = false;
		if (ImGui::Button((s.word + "##" + s.slot).c_str())) {
			const int index = map.logic.find(sender);
			CKHook* hook = sender->dyncast<CKHook>();
			const int sector = hook ? (int)hook->x2Sector : index != -1 ? map.logic.things[index].sector : 0;
			if (CKTrigger* rule = newRule(ui, sender, s.slot, sector)) {
				map.changeRule(ui, rule);
				return true;
			}
		}
		ImGui::SetItemTooltip("Makes a new rule: WHEN this happens, DO something. You choose what in the Details window.");
	}
	return false;
}

CKHook* AddWindow::add(EditorInterface& ui, MapWindow& map, CKHook* original)
{
	Vector3 where = placeInFront(ui);
	if (original->isSubclassOf<GameOG::CKHkArLedge>()) where.y += 1.5f;	// in the air, low enough to jump on it
	CKHook* hook = copyThing(ui, original, where);
	if (!hook) {
		m_message = "This could not be added.";
		return nullptr;
	}
	// A plate has to be a little above the floor
	Matrix place = hook->node->getGlobalMatrix();
	stickToFloor(ui, hook->node.get(), place);
	ui.moveHook(hook, place);
	const bool stuck = hook->isSubclassOf<GameOG::CKHkArPushStack>() && !makePushable(ui, hook);
	map.logic.changed();
	map.updateLogic(ui);
	forgetOldName(hook);
	map.select(hook);
	ui.selNode = hook->node.get();
	ui.selectEverywhere(hook);
	m_message = "Added: " + names().of(hook);
	if (stuck) m_message += ". Heroes can only push it on a floor.";
	return hook;
}

CKBeaconKluster* AddWindow::addMarker(EditorInterface& ui, const MarkerKind& kind)
{
	const Vector3 where = placeInFront(ui) + Vector3(0.0f, markerAboveFloor(kind.id), 0.0f);
	CKBeaconKluster* kluster = arthuritis::addMarker(ui, kind, where);
	if (!kluster) {
		m_message = "This could not be added.";
		return nullptr;
	}
	const int sector = sectorForNewThings(ui.kenv);
	ui.showBeacons = true;
	ui.selectBeacon(sector, (int)ui.kenv.levelObjects.getFirst<CKSrvBeacon>()->beaconSectors[sector].beaconKlusters.size() - 1, kind.handler, 0);
	m_message = "Added: " + nameOfAdded(ui.kenv, kluster);
	return kluster;
}

void AddWindow::window(EditorInterface& ui, MapWindow& map)
{
	if (!show) return;
	ImGui::SetNextWindowSize(ImVec2(330.0f, 420.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowPos(ImVec2(10.0f, 110.0f), ImGuiCond_FirstUseEver);
	if (!ImGui::Begin("Add", &show)) {
		ImGui::End();
		return;
	}
	const int sector = sectorForNewThings(ui.kenv);
	if (sector <= 0) {
		ImGui::TextWrapped("Nothing can be added to this level.");
		ImGui::End();
		return;
	}
	if (m_levelLoads != ui.levelLoads || m_version != map.logic.version()) {
		if (m_levelLoads != ui.levelLoads) { m_message.clear(); m_chosen = 0; }
		m_levelLoads = ui.levelLoads;
		m_version = map.logic.version();
		m_things = thingsToCopy(ui);
		m_markers = markersToAdd(ui);
	}

	ImGui::SeparatorText("New thing");
	const float rows = (float)std::min<size_t>(std::max<size_t>(m_things.size() + m_markers.size(), 1), 12);
	if (ImGui::BeginListBox("##things", ImVec2(-1.0f, rows * ImGui::GetTextLineHeightWithSpacing() + 6.0f))) {
		if (m_things.empty() && m_markers.empty()) ImGui::TextDisabled("(this level has nothing to copy)");
		for (int i = 0; i < (int)m_things.size(); ++i) {
			CKHook* hook = m_things[i];
			const char* type = hook->isSubclassOf<GameX2::CKHkPressionStone>() ? "Plate" : hook->isSubclassOf<GameOG::CKHkArLedge>() ? "Ledge"
				: hook->isSubclassOf<GameOG::CKHkArPushStack>() ? "Push block" : hook->isSubclassOf<GameOG::CKHkArBar>() ? "Swing bar"
				: hook->isSubclassOf<GameOG::CKHkArBridge>() ? "Bridge" : hook->isSubclassOf<GameX2::CKHkPlatform>() ? "Lift" : "Gate";
			std::string size;
			if (auto* lift = hook->dyncast<GameX2::CKHkPlatform>()) size = " " + liftSize(lift);
			if (auto* bridge = hook->dyncast<GameOG::CKHkArBridge>()) size = fmt::format(" with {} drawers", bridge->bridgeDrawers.size());
			if (ImGui::Selectable(fmt::format("{}{}: like \"{}\"##{}", type, size, names().of(hook), i).c_str(), i == m_chosen))
				m_chosen = i;
		}
		for (int i = 0; i < (int)m_markers.size(); ++i) {
			const int number = (int)m_things.size() + i;
			if (ImGui::Selectable(fmt::format("{}##marker{}", m_markers[i].word, i).c_str(), number == m_chosen))
				m_chosen = number;
			if (!m_markers[i].name.empty()) ImGui::SetItemTooltip("%s", m_markers[i].name.c_str());
		}
		ImGui::EndListBox();
	}
	const bool visible = ui.isSectorShown(sector);
	const int things = (int)m_things.size();
	ImGui::BeginDisabled(m_chosen >= things + (int)m_markers.size() || !visible);
	if (ImGui::Button("Add in front of me")) {
		if (m_chosen < things) add(ui, map, m_things[m_chosen]);
		else addMarker(ui, m_markers[m_chosen - things]);
	}
	ImGui::EndDisabled();
	if (!visible) {
		ImGui::SameLine();
		if (ImGui::Button(fmt::format("Show sector {}", sector).c_str()) && sector < (int)ui.shownSectors.size())
			ui.shownSectors[sector] = true;
	}
	if (!m_message.empty()) ImGui::TextWrapped("%s", m_message.c_str());
	ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
	ImGui::TextWrapped("New things go into sector %d, the last one. To carry them: middle mouse button, then hold the white dot. They stick to the floor, except ledges. Push blocks also stand on squares of one metre. Hold Alt to place them freely. To turn: hold Ctrl and drag the ring. To remove: the Delete key.", sector);
	ImGui::PopStyleColor();

	ImGui::SeparatorText("New rule");
	CKObject* selected = map.selected();
	if (!selected || selected->isSubclassOf<CKTrigger>())
		ImGui::TextWrapped("First select the thing that starts it, such as a plate.");
	else if (eventSlots(ui, selected).empty())
		ImGui::TextWrapped("%s cannot start a rule.", names().of(selected).c_str());
	else {
		ImGui::TextWrapped("WHEN %s:", names().of(selected).c_str());
		newRuleButtons(ui, map, selected);
	}
	ImGui::End();
}

void RemoveQuestion::ask(EditorInterface& ui, CKObject* object)
{
	const Removal plan = planRemoval(ui, object);
	m_object = object;
	m_levelLoads = ui.levelLoads;
	m_open = true;
	possible = plan.reason.empty();
	lines.clear();
	if (!possible) {
		lines.push_back(plan.reason);
		return;
	}
	if (!plan.rules.empty()) {
		lines.push_back("These rules wait for it and are removed too:");
		for (CKTrigger* rule : plan.rules) lines.push_back("  - " + names().of(rule));
	}
	if (!plan.commands.empty()) {
		lines.push_back("These rules stay, but lose their commands for it:");
		for (auto& [rule, count] : plan.commands) lines.push_back("  - " + names().of(rule) + (count > 1 ? fmt::format(" ({} commands)", count) : ""));
	}
	lines.push_back("To get it back, load the level again without saving.");
}

void RemoveQuestion::remove(EditorInterface& ui, MapWindow& map)
{
	if (!m_object || !possible) return;
	ui.carry.active = false;
	ui.rayHits.clear();
	ui.nearestRayHit = nullptr;
	ui.picked = nullptr;
	if (const int left = removeThing(ui, m_object))
		printf("Remove: %d parts are still used\n", left);
	m_object = nullptr;
	map.thingsRemoved(ui);
}

void RemoveQuestion::window(EditorInterface& ui, MapWindow& map)
{
	const char* title = "Remove?";
	if (m_open) ImGui::OpenPopup(title);
	m_open = false;
	const ImVec2 middle = ImGui::GetMainViewport()->GetCenter();
	ImGui::SetNextWindowPos(middle, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
	ImGui::SetNextWindowSizeConstraints(ImVec2(360.0f, 0.0f), ImVec2(480.0f, 500.0f));
	if (!ImGui::BeginPopupModal(title, nullptr, ImGuiWindowFlags_AlwaysAutoResize)) return;
	if (!m_object || m_levelLoads != ui.levelLoads) {
		m_object = nullptr;
		ImGui::CloseCurrentPopup();
		ImGui::EndPopup();
		return;
	}
	ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + 440.0f);
	ImGui::Text(possible ? "Remove \"%s\"?" : "\"%s\" cannot be removed.", nameOfAdded(ui.kenv, m_object).c_str());
	ImGui::Spacing();
	for (auto& line : lines) ImGui::TextUnformatted(line.c_str());
	ImGui::PopTextWrapPos();
	ImGui::Spacing();
	bool removeNow = false;
	if (possible) {
		removeNow = ImGui::Button("Remove");
		ImGui::SameLine();
	}
	if (ImGui::Button(possible ? "Keep it" : "OK") || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
		m_object = nullptr;
		ImGui::CloseCurrentPopup();
	}
	if (removeNow) ImGui::CloseCurrentPopup();
	ImGui::EndPopup();
	if (removeNow) remove(ui, map);
}
