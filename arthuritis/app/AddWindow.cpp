#include "AddWindow.h"
#include "Fences.h"
#include "Terrain.h"
#include "NewSector.h"
#include "Together.h"
#include "AddThings.h"
#include "Catalog.h"
#include "WalkingMap.h"
#include "Lift.h"
#include "MapWindow.h"
#include "Names.h"
#include "OtherLevel.h"
#include "Fight.h"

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
		ImGui::SetItemTooltip("Makes a new trigger: WHEN this happens, DO something. You choose what below.");
	}
	return false;
}

CKHook* AddWindow::add(EditorInterface& ui, MapWindow& map, CKHook* original, KEnvironment* source)
{
	Vector3 where = placeInFront(ui);
	if (original->isSubclassOf<GameOG::CKHkArLedge>()) where.y += 1.5f;	// in the air, low enough to jump on it
	CKHook* hook = copyThing(ui, original, where, source);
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

bool AddWindow::addZone(EditorInterface& ui, MapWindow& map, bool ball)
{
	CKDetectorEvent* zone = arthuritis::addZone(ui, ball, placeInFront(ui) + Vector3(0.0f, ball ? 1.0f : 1.4f, 0.0f));
	if (!zone) {
		m_message = "This could not be added.";
		return false;
	}
	ui.showDetectors = true;
	map.logic.changed();
	map.updateLogic(ui);
	forgetOldName(zone);
	map.selectAny(ui, zone);	// nothing uses it yet
	ui.selectDetector(zone);
	m_message = "Added: " + names().of(zone);
	return true;
}

bool AddWindow::addFight(EditorInterface& ui, MapWindow& map, bool gate, bool brute)
{
	Vector3 place;
	if (!placeForFight(ui, place)) {
		m_message = "Enemies need a floor. Look at a floor first.";
		return false;
	}
	if (const int there = sectorOfFights(ui.kenv); there && there != sectorAt(ui.kenv, place)) {
		m_message = fmt::format("All new fights have to be in the same sector so far: sector {}.", there);
		return false;
	}
	KEnvironment* other = OtherLevel::load(ui.kenv, 2);
	auto* zone = other ? arthuritis::addFight(ui, place, *other) : nullptr;
	if (!zone) {
		m_message = "This could not be added.";
		return false;
	}
	if (brute && setBrute(ui, zone, true)) setEnemiesAtOnce(ui, zone, 0, *other);
	const bool cage = addCageToFight(ui, zone) != nullptr;
	const bool locked = gate && addGateToFight(ui, zone, 2), starts = !locked && addStartToFight(ui, zone);
	ui.showSquadBoxes = true;
	map.logic.changed();
	map.updateLogic(ui);
	forgetOldName(zone);
	map.selectAny(ui, zone);
	m_message = "Added: " + names().of(zone) + ". Its handle is the sword: click it to choose the fight, move it to move the fight" + (locked ? ". It starts when a hero enters the zone in the middle. The three triggers for it are in the Triggers window."
		: gate ? ". The gate could not be added." : starts ? ". It starts when a hero enters the small zone in the middle." : ". It needs a trigger that starts it.") + (cage ? " The cage for caught heroes comes with it." : " There was no room for a cage.");
	return true;
}

int AddWindow::newSector(EditorInterface& ui, MapWindow& map)
{
	m_message = together && together->active() ? "Not while you edit together: the other PC would not get the sector. Stop it first, then share the level again." : whyNoNewSector(ui);
	if (!m_message.empty()) return 0;
	const int number = addSector(ui);
	if (!number) {
		m_message = "This could not be added.";
		return 0;
	}
	map.logic.changed();
	map.updateLogic(ui);
	m_message = fmt::format("Added: sector {}, with a loading tunnel in the edge of the floor in front of you. To get rid of it, load the level again without saving.", number);
	return number;
}

CNode* AddWindow::addFence(EditorInterface& ui, MapWindow& map, const FenceKind& kind)
{
	KEnvironment* source = levelHasFence(ui.kenv, kind) ? &ui.kenv : nullptr;
	for (size_t i = 0; i < kind.levels.size() && !source; ++i)
		if (KEnvironment* other = OtherLevel::load(ui.kenv, kind.levels[i]); other && levelHasFence(*other, kind)) source = other;
	CNode* fence = source ? arthuritis::addFence(ui, kind, placeInFront(ui), *source) : nullptr;
	if (!fence) {
		m_message = "This could not be added.";
		return nullptr;
	}
	map.logic.changed();
	map.updateLogic(ui);
	map.selectAny(ui, fence);
	ui.selNode = fence;
	ui.selectEverywhere(fence);
	m_message = "Added: " + nameOfAdded(ui.kenv, fence) + ". Heroes and enemies cannot pass it or jump over it.";
	return fence;
}

CNode* AddWindow::addTerrain(EditorInterface& ui, MapWindow& map, TerrainKind kind)
{
	const Vector3 place = placeInFront(ui);
	m_message = whyNoTerrain(ui.kenv, place);
	if (!m_message.empty()) return nullptr;
	CNode* node = arthuritis::addTerrain(ui, kind, place);
	if (!node) {
		m_message = "This could not be added.";
		return nullptr;
	}
	map.logic.changed();
	map.updateLogic(ui);
	map.selectAny(ui, node);
	ui.selNode = node;
	ui.selectEverywhere(node);
	m_message = "Added: " + nameOfAdded(ui.kenv, node) + (kind == TerrainKind::GROUND ? ". Its size is in the Details window." : ". Its steeper sides are darker.");
	return node;
}

CKBeaconKluster* AddWindow::addMarker(EditorInterface& ui, const MarkerKind& kind)
{
	const Vector3 where = placeInFront(ui) + Vector3(0.0f, markerAboveFloor(kind.id), 0.0f);
	CKBeaconKluster* kluster = arthuritis::addMarker(ui, kind, where);
	if (!kluster) {
		m_message = "This could not be added.";
		return nullptr;
	}
	const int sector = sectorAt(ui.kenv, where);
	ui.showBeacons = true;
	ui.selectBeacon(sector, (int)ui.kenv.levelObjects.getFirst<CKSrvBeacon>()->beaconSectors[sector].beaconKlusters.size() - 1, kind.handler, 0);
	m_message = "Added: " + nameOfAdded(ui.kenv, kluster);
	return kluster;
}

// "1-5, 10"
static std::string levelRanges(const std::vector<int>& levels)
{
	std::string text;
	for (size_t i = 0; i < levels.size();) {
		size_t end = i;
		while (end + 1 < levels.size() && levels[end + 1] == levels[end] + 1) ++end;
		if (!text.empty()) text += ", ";
		text += std::to_string(levels[i]);
		if (end > i) text += (end > i + 1 ? "-" : ", ") + std::to_string(levels[end]);
		i = end + 1;
	}
	return text;
}

static const char* kindOf(uint32_t type)
{
	switch (type >> 6) {
	case 21: return "Plates";
	case 101: return "Gates";
	case 45: return "Bridges";
	case 233: case 231: return "Lifts and moving things";
	case 86: case 102: return "Things that break";
	case 208: return "Characters";
	case 12: return "Push blocks";
	case 29: return "Swing bars";
	case 3: case 4: case 5: case 8: return "Light puzzles";
	}
	return "Other things";
}

void AddWindow::makeRows(EditorInterface& ui)
{
	m_rows.clear();
	m_markers = markersToAdd(ui);
	std::vector<std::pair<std::string, CKHook*>> here;
	for (CKHook* hook : thingsToCopy(ui.kenv)) here.push_back({ lookKey(lookOf(ui.kenv, hook)), hook });
	for (const char* kind : { "Plates", "Gates", "Bridges", "Lifts and moving things", "Things that break", "Light puzzles", "Characters", "Push blocks", "Swing bars", "Other things" }) {
		for (const Look& look : allLooks()) {
			if (strcmp(kindOf(look.type), kind)) continue;
			Row row{ kind, look.key, look.english, look.french, look.levels };
			row.otherLevels = strcmp(kind, "Push blocks") && strcmp(kind, "Swing bars");
			for (auto& [key, hook] : here)
				if (key == look.key && !row.here) row.here = hook;
			m_rows.push_back(row);
		}
		// Things that only this level has
		for (auto& [key, hook] : here)
			if (!strcmp(kindOf(hook->getClassFullID()), kind) && std::none_of(m_rows.begin(), m_rows.end(), [&](auto& row) { return row.id == key; })) {
				Row row{ kind, key, simpleName(ui.kenv, hook, false), simpleName(ui.kenv, hook, true) };
				row.here = hook;
				m_rows.push_back(row);
			}
	}
	for (TerrainKind kind : { TerrainKind::GROUND, TerrainKind::TEST_HILL }) {
		const bool hill = kind == TerrainKind::TEST_HILL;
		Row row{ "Ground", hill ? "terrain hill" : "terrain ground", hill ? "Test hill (4 slopes)" : "Ground (flat)", hill ? "Colline d'essai (4 pentes)" : "Sol (plat)" };
		row.terrain = (int)kind;
		m_rows.push_back(row);
	}
	for (int i = 0; i < (int)fenceKinds().size(); ++i) {
		auto& kind = fenceKinds()[i];
		Row row{ "Fences and barriers", kind.model, kind.english, kind.french, kind.levels };
		row.fence = i;
		m_rows.push_back(row);
	}
	for (bool gate : { false, true }) {
		Row row{ "Fights", gate ? "fight gate" : "fight small", gate ? "Fight with a locked gate" : "Fight with two small seides", gate ? "Combat avec porte a cadenas" : "Combat contre deux petits seides", { 2 } };
		row.fight = true;
		row.gate = gate;
		row.whyNot = whyNoFights(ui.kenv);
		row.otherLevels = row.whyNot.empty();
		m_rows.push_back(row);
	}
	{
		Row row{ "Fights", "fight brute", "Fight with a brute", "Combat contre un seide brutasse", { 3, 6, 8, 9, 10, 12 } };
		row.fight = row.brute = true;
		row.whyNot = whyNoFights(ui.kenv);
		if (row.whyNot.empty() && !canHaveBrute(ui.kenv)) row.whyNot = "Only in a level that has a brute already.";
		row.otherLevels = row.whyNot.empty();
		m_rows.push_back(row);
	}
	for (int i = 0; i < 2 && !whoCanBeNoticed(ui.kenv).empty(); ++i) {
		Row row{ "Zones", fmt::format("zone {}", i), i ? "Zone (Ball)" : "Zone (Box)", i ? "Zone (boule)" : "Zone (boite)" };
		row.zone = i;
		m_rows.push_back(row);
	}
	for (int i = 0; i < (int)m_markers.size(); ++i) {
		Row row{ "Markers", fmt::format("marker {} {}", m_markers[i].word, m_markers[i].name), m_markers[i].word, m_markers[i].word };
		row.marker = i;
		m_rows.push_back(row);
	}
}

CKHook* AddWindow::addRow(EditorInterface& ui, MapWindow& map, const Row& row)
{
	if (row.here) return add(ui, map, row.here);
	if (row.otherLevels)
		for (int level : row.levels) {
			KEnvironment* other = OtherLevel::load(ui.kenv, level);
			if (!other) continue;
			for (CKHook* hook : thingsToCopy(*other, true))
				if (lookKey(lookOf(*other, hook)) == row.id) return add(ui, map, hook, other);
		}
	m_message = "This could not be added.";
	return nullptr;
}

void AddWindow::window(EditorInterface& ui, MapWindow& map)
{
	if (!show) return;
	ImGui::SetNextWindowSize(ImVec2(360.0f, 560.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowPos(ImVec2(10.0f, 110.0f), ImGuiCond_FirstUseEver);
	if (!ImGui::Begin("Add", &show)) {
		ImGui::End();
		return;
	}
	const int sector = sectorAt(ui.kenv, placeInFront(ui));
	if (sector <= 0) {
		ImGui::TextWrapped("Nothing can be added to this level.");
		ImGui::End();
		return;
	}
	if (m_levelLoads != ui.levelLoads || m_version != map.logic.version()) {
		if (m_levelLoads != ui.levelLoads) m_message.clear();
		m_levelLoads = ui.levelLoads;
		m_version = map.logic.version();
		makeRows(ui);
	}

	ImGui::SetNextItemWidth(-1.0f);
	ImGui::InputTextWithHint("##search", "Search", m_search, sizeof(m_search));
	auto lower = [](std::string s) { for (char& c : s) c = (char)std::tolower((unsigned char)c); return s; };
	const std::string wanted = lower(m_search);
	const Row* chosen = nullptr;
	auto canAdd = [](const Row& row) { return row.here || row.marker != -1 || row.zone != -1 || row.otherLevels; };
	const float below = ImGui::GetTextLineHeightWithSpacing() * 7.5f + ImGui::GetFrameHeightWithSpacing();
	if (ImGui::BeginTable("##things", 2, ImGuiTableFlags_ScrollY | ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerV, ImVec2(0.0f, std::max(120.0f, ImGui::GetContentRegionAvail().y - below)))) {
		ImGui::TableSetupScrollFreeze(0, 1);
		ImGui::TableSetupColumn("Thing", ImGuiTableColumnFlags_WidthStretch, 1.0f);
		ImGui::TableSetupColumn("In levels", ImGuiTableColumnFlags_WidthStretch, 0.35f);
		ImGui::TableHeadersRow();
		for (size_t i = 0; i < m_rows.size();) {
			size_t end = i;
			std::vector<const Row*> shown;
			for (; end < m_rows.size() && m_rows[end].kind == m_rows[i].kind; ++end) {
				if (m_rows[end].id == m_chosen) chosen = &m_rows[end];
				if (wanted.empty() || lower(m_rows[end].english + "\n" + m_rows[end].french + "\n" + m_rows[end].kind).find(wanted) != std::string::npos) shown.push_back(&m_rows[end]);
			}
			const std::string& kind = m_rows[i].kind;
			i = end;
			if (shown.empty()) continue;
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			if (!wanted.empty()) ImGui::SetNextItemOpen(true);
			// Searching opens all of them, but not for good
			const std::string title = fmt::format("{} ({})###{}{}", kind, shown.size(), kind, wanted.empty() ? "" : "search");
			if (!ImGui::TreeNodeEx(title.c_str(), ImGuiTreeNodeFlags_SpanAllColumns)) continue;
			for (const Row* row : shown) {
				ImGui::PushID(row->id.c_str());
				ImGui::TableNextRow();
				ImGui::TableNextColumn();
				ImGui::BeginDisabled(!canAdd(*row));
				if (ImGui::Selectable((names().useFrench ? row->french : row->english).c_str(), row->id == m_chosen, ImGuiSelectableFlags_SpanAllColumns)) {
					m_chosen = row->id;
					chosen = row;
				}
				ImGui::EndDisabled();
				if (!canAdd(*row) && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("%s", row->whyNot.empty() ? "This can only be added in a level that already has one." : row->whyNot.c_str());
				else if (row->marker != -1 && !m_markers[row->marker].name.empty()) ImGui::SetItemTooltip("%s", m_markers[row->marker].name.c_str());
				ImGui::TableNextColumn();
				ImGui::TextDisabled("%s", row->zone != -1 || row->terrain != -1 ? "" : row->marker != -1 || row->levels.empty() ? "this one" : levelRanges(row->levels).c_str());
				ImGui::PopID();
			}
			ImGui::TreePop();
		}
		ImGui::EndTable();
	}
	const bool visible = ui.isSectorShown(sector);
	ImGui::BeginDisabled(!chosen || !canAdd(*chosen) || !visible);
	if (ImGui::Button("Add in front of me")) {
		const Row row = *chosen;	// the list can change while adding
		if (row.marker != -1) addMarker(ui, m_markers[row.marker]);
		else if (row.zone != -1) addZone(ui, map, row.zone == 1);
		else if (row.terrain != -1) addTerrain(ui, map, (TerrainKind)row.terrain);
		else if (row.fence != -1) addFence(ui, map, fenceKinds()[row.fence]);
		else if (row.fight) addFight(ui, map, row.gate, row.brute);
		else addRow(ui, map, row);
	}
	ImGui::EndDisabled();
	if (!visible) {
		ImGui::SameLine();
		if (ImGui::Button(fmt::format("Show sector {}", sector).c_str()) && sector < (int)ui.shownSectors.size())
			ui.shownSectors[sector] = true;
	}
	if (ImGui::Button("New sector with a tunnel")) newSector(ui, map);
	ImGui::SetItemTooltip("Adds an empty sector with a floor, behind the edge of the floor you look at.\nA loading tunnel joins the two: one sector goes and the other one comes while the heroes walk through.");
	if (!m_message.empty()) ImGui::TextWrapped("%s", m_message.c_str());
	ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
	ImGui::TextWrapped("New things go into sector %d, the floor in front of you. To carry them: middle mouse button, then hold the white dot. They stick to the floor, except ledges. Push blocks also stand on squares of one metre. Hold Alt to place them freely. To turn: hold Ctrl and drag the ring. To remove: the Delete key. To make them do something: the Triggers window.", sector);
	ImGui::PopStyleColor();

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
	if (!plan.gate && plan.start) lines.push_back("The zone that starts it is removed too.");
	if (plan.gate) lines.push_back(plan.start ? "Its locked gate and the zone that starts it are removed too." : "Its locked gate is removed too.");
	if (plan.cage) lines.push_back("Its cage is removed too.");
	if (!plan.rules.empty()) {
		lines.push_back("These triggers wait for it and are removed too:");
		for (CKTrigger* rule : plan.rules) lines.push_back("  - " + names().of(rule));
	}
	if (!plan.commands.empty()) {
		lines.push_back("These triggers stay, but lose their commands for it:");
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
