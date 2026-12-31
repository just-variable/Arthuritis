#include "Fight.h"
#include "AddThings.h"
#include "WalkingMap.h"
#include "OtherLevel.h"

#include "EditorInterface.h"
#include "KEnvironment.h"
#include "CoreClasses/CKGroup.h"
#include "CoreClasses/CKLogic.h"
#include "CoreClasses/CKNode.h"
#include "GameClasses/CKGameOG.h"
#include "GameClasses/CKGameX2.h"

#include <imgui/imgui.h>

#include <algorithm>

bool arthuritis::placeForFight(EditorUI::EditorInterface& ui, Vector3& place)
{
	place = placeInFront(ui);
	float height;
	if (!floorAt(ui, place, nullptr, height)) return false;
	place.y = height;
	if (!hasWalkingMap(ui.kenv, place)) makeWalkingMap(ui, place);
	return true;
}

static CKDetectorEvent* startZone(EditorUI::EditorInterface& ui, const Vector3& middle)
{
	CKDetectorEvent* start = arthuritis::addZone(ui, false, middle + Vector3(0.0f, 1.4f, 0.0f));
	if (start)
		if (auto* box = std::get_if<AABoundingBox>(&start->dbGeometry->mgShape)) {
			box->highCorner = middle + Vector3(4.0f, 3.0f, 4.0f);
			box->lowCorner = middle - Vector3(4.0f, 0.5f, 4.0f);
		}
	ui.showDetectors = true;
	return start;
}

CKDetectorEvent* arthuritis::addStartToFight(EditorUI::EditorInterface& ui, GameX2::CKGrpFightZone* zone)
{
	if (zone->fightData.spawnPoints.empty()) return nullptr;
	CKDetectorEvent* start = startZone(ui, middleOf(zone));
	if (start) triggersForGate(ui, zone, nullptr, start);
	return start;
}

GameOG::CKHkArFightDoor* arthuritis::addGateToFight(EditorUI::EditorInterface& ui, GameX2::CKGrpFightZone* zone, int padlocks)
{
	KEnvironment* other = OtherLevel::load(ui.kenv, 2);
	if (!other || zone->fightData.spawnPoints.empty()) return nullptr;
	// Behind the fight, seen from here
	const Vector3 middle = middleOf(zone);
	const bool alongX = std::abs(ui.camera.direction.x) > std::abs(ui.camera.direction.z);
	const Vector3 away = alongX ? Vector3(ui.camera.direction.x < 0.0f ? -1.0f : 1.0f, 0.0f, 0.0f) : Vector3(0.0f, 0.0f, ui.camera.direction.z < 0.0f ? -1.0f : 1.0f);
	Vector3 place = middle + away * 9.0f;
	if (float height; floorAt(ui, place + Vector3(0.0f, 1.0f, 0.0f), nullptr, height)) place.y = height;
	auto* gate = addGate(ui, zone, padlocks, place, *other);
	if (!gate) return nullptr;
	if (CKDetectorEvent* old = startOf(ui.kenv, zone)) {	// the new one also closes the gate
		const Removal plan = planRemoval(ui, old);
		if (plan.reason.empty() && plan.rules.size() == 1 && plan.commands.empty()) removeThing(ui, old);
	}
	notBehindGate(zone, place);
	if (auto* cage = cageOf(ui.kenv, zone)) {	// it could be in the way
		const Vector3 now = cage->node->getGlobalMatrix().getTranslationVector();
		if (Vector3 better; !goodForCage(ui, zone, now) && placeForCage(ui, zone, better)) moveCage(ui, zone, better - now);
	}
	triggersForGate(ui, zone, gate, startZone(ui, middle));
	return gate;
}

void arthuritis::gateWindow(EditorUI::EditorInterface& ui, GameOG::CKHkArFightDoor* gate)
{
	ImGui::SeparatorText("Locked gate");
	ImGui::Text("Padlocks: %d", gate->gatePadlocks);
	if (gate->gatePadlocks > 1) {
		ImGui::SameLine();
		if (ImGui::Button("Remove one")) setPadlocks(ui, gate, gate->gatePadlocks - 1);
	}
	ImGui::TextWrapped("An enemy of its fight brings a key for each padlock. After the last one the gate opens by itself.");
}

GameOG::CKHkArHeroCage* arthuritis::addCageToFight(EditorUI::EditorInterface& ui, GameX2::CKGrpFightZone* zone)
{
	KEnvironment* other = OtherLevel::load(ui.kenv, 2);
	Vector3 place;
	if (!other || !placeForCage(ui, zone, place)) return nullptr;
	auto* cage = addCage(ui, zone, place, *other);
	if (cage && (gateOf(ui.kenv, zone) || startOf(ui.kenv, zone))) triggersForCage(ui, zone);	// otherwise they come with the zone that starts it
	return cage;
}

static void cageTime(GameOG::CKHkArHeroCage* cage)
{
	float& time = cage->cageNumbers[GameOG::CKHkArHeroCage::TIME];
	ImGui::SliderFloat("Time to save a hero", &time, 5.0f, 120.0f, "%.0f s", ImGuiSliderFlags_AlwaysClamp);
	ImGui::SetItemTooltip("Then the mosquito flies away with the hero, and the game is over.\nMost cages of the game have 15 seconds, one has 75.");
}

void arthuritis::cageWindow(EditorUI::EditorInterface& ui, GameOG::CKHkArHeroCage* cage)
{
	ImGui::SeparatorText("Cage");
	ImGui::PushItemWidth(-ImGui::CalcTextSize("Time to save a hero").x - ImGui::GetStyle().ItemInnerSpacing.x);
	cageTime(cage);
	ImGui::PopItemWidth();
	ImGui::TextWrapped("Enemies carry a beaten hero to it. Then it closes and goes up. Another hero can jump on it to pull it down.");
}

// The red spheres of a fight
static void placesList(EditorUI::EditorInterface& ui, GameX2::CKGrpFightZone* zone)
{
	auto& spots = zone->fightData.spawnPoints;
	ImGui::SeparatorText("Spawn places");
	ImGui::TextWrapped("Enemies come from the red spheres. Click one to move it.");
	const int selected = ui.selectedSpot(zone);
	int gone = -1;
	for (int i = 0; i < (int)spots.size(); ++i) {
		ImGui::PushID(i);
		if (ImGui::RadioButton(("Place " + std::to_string(i + 1)).c_str(), i == selected)) ui.selectSpot(zone, i);
		bool above = arthuritis::dropsFromAbove(spots[i].flags);
		ImGui::SameLine();
		if (ImGui::Checkbox("From above", &above)) arthuritis::setDropsFromAbove(ui, zone, i, above);
		ImGui::SetItemTooltip("Enemies drop down here. The sphere moves up.");
		if (spots.size() > 1) {
			ImGui::SameLine();
			if (ImGui::SmallButton("Remove")) gone = i;
		}
		if (!arthuritis::canWalkFrom(ui, spots[i].position)) ImGui::TextWrapped("Enemies cannot walk here. Move this one.");
		ImGui::PopID();
	}
	if (gone != -1) {
		arthuritis::removeSpawnPlace(zone, gone);
		ui.selectSpot(zone, -1);
	}
	ImGui::BeginDisabled(spots.size() >= arthuritis::MOST_PLACES);
	if (ImGui::Button("Add a spawn place"))
		if (Vector3 place; arthuritis::placeForFight(ui, place)) ui.selectSpot(zone, arthuritis::addSpawnPlace(zone, place));
	ImGui::EndDisabled();
	ImGui::SetItemTooltip("On the floor in front of you.");
	bool hidden = std::all_of(spots.begin(), spots.end(), [](auto& spot) { return (spot.flags & 7) == 1; });
	if (ImGui::Checkbox("Only where the player does not look", &hidden))
		for (auto& spot : spots) spot.flags = (spot.flags & ~7) | (hidden ? 1 : 0);
	ImGui::SetItemTooltip("Uses the places behind the camera. If all of them can be seen, any place is used.");
}

bool arthuritis::fightWindow(EditorUI::EditorInterface& ui, GameX2::CKGrpFightZone* zone)
{
	bool added = false;
	auto* gate = gateOf(ui.kenv, zone);
	ImGui::SeparatorText("Fight");
	ImGui::PushItemWidth(-ImGui::CalcTextSize("Enemies in total").x - ImGui::GetStyle().ItemInnerSpacing.x);
	if (gate) ImGui::TextWrapped("New enemies come until its locked gate is open.");
	else if (!zone->fightData.pools.empty() && enemiesAtOnce(zone) > 0) {
		int enemies = zone->fightData.pools[0].numEnemies;
		if (ImGui::SliderInt("Enemies in total", &enemies, 1, 30, "%d", ImGuiSliderFlags_AlwaysClamp)) zone->fightData.pools[0].numEnemies = (uint16_t)std::max(enemies, 1);
		ImGui::SetItemTooltip("How many have to be beaten.");
	}
	// Making enemies takes a moment, so only when the slider is let go
	static GameX2::CKGrpFightZone* changing = nullptr;
	static int atOnce = 0;
	if (changing != zone) atOnce = enemiesAtOnce(zone);
	ImGui::SliderInt("At the same time", &atOnce, hasBrute(zone) ? 0 : 1, MOST_AT_ONCE, "%d", ImGuiSliderFlags_AlwaysClamp);
	changing = ImGui::IsItemActive() ? zone : nullptr;
	if (ImGui::IsItemDeactivatedAfterEdit())
		if (KEnvironment* other = OtherLevel::load(ui.kenv, 2)) {
			setEnemiesAtOnce(ui, zone, atOnce, *other);
			added = true;
		}
	ImGui::SetItemTooltip("When one is beaten, the next one comes.");
	static const char* const strengths[STRENGTHS] = { "Easy", "Medium", "Hard", "Very hard" };
	auto strengthList = [&](const char* label, bool brute) {
		const int strength = strengthOf(zone, brute);
		if (!ImGui::BeginCombo(label, strength >= 0 ? strengths[strength] : "Its own")) return;
		for (int i = 0; i < STRENGTHS; ++i)
			if (ImGui::Selectable(strengths[i], i == strength)) added |= setStrength(ui.kenv, zone, i, brute);
		ImGui::EndCombo();
	};
	strengthList("Strength", false);
	ImGui::SetItemTooltip("Easy: yellow eyes.\nMedium: red eyes first, then yellow, so more than twice the life.\nHard: more life, and they attack more often.\nVery hard: harder than any small enemy of the game.");
	bool brute = hasBrute(zone);
	if ((brute || canHaveBrute(ui.kenv)) && ImGui::Checkbox("With a brute", &brute)) added |= setBrute(ui, zone, brute);
	ImGui::SetItemTooltip("One big enemy in the middle. It fights alone if \"At the same time\" is 0.");
	if (hasBrute(zone)) {
		int brutes = zone->fightData.pools[1].numEnemies;
		if (gate && enemiesAtOnce(zone) == 0) ImGui::TextWrapped("One brute comes for each padlock and brings the key.");
		else if (ImGui::SliderInt("Brutes in total", &brutes, 1, 5, "%d", ImGuiSliderFlags_AlwaysClamp)) zone->fightData.pools[1].numEnemies = (uint16_t)brutes;
		else ImGui::SetItemTooltip("They come one after the other.");
		strengthList("Its strength", true);
		ImGui::SetItemTooltip("Medium is the brute of the game.");
	}
	float size = zone->zoneSize1.x;
	if (ImGui::SliderFloat("Size", &size, 10.0f, 60.0f, "%.0f m", ImGuiSliderFlags_AlwaysClamp)) {
		zone->zoneSize1.x = zone->zoneSize1.z = size;
		zone->zoneSize2.x = zone->zoneSize2.z = size + 16.0f;
	}
	ImGui::SetItemTooltip("How wide the area of the fight is.");
	ImGui::PopItemWidth();
	ImGui::SeparatorText("Cage for caught heroes");
	if (auto* cage = cageOf(ui.kenv, zone)) {
		ImGui::PushItemWidth(-ImGui::CalcTextSize("Time to save a hero").x - ImGui::GetStyle().ItemInnerSpacing.x);
		cageTime(cage);
		ImGui::PopItemWidth();
		ImGui::TextWrapped("Click the cage to move or remove it.");
	}
	else {
		static GameX2::CKGrpFightZone* noRoom = nullptr;
		if (ImGui::Button("Add a cage")) {
			added |= addCageToFight(ui, zone) != nullptr;
			noRoom = cageOf(ui.kenv, zone) ? nullptr : zone;
		}
		ImGui::SetItemTooltip("Enemies carry beaten heroes to it. It comes when the fight starts and leaves when it is over.");
		if (noRoom == zone) ImGui::TextWrapped("There is no room for it. It needs a free floor near the sword.");
	}
	placesList(ui, zone);
	if (!isComplete(ui.kenv, zone)) {
		ImGui::TextWrapped("This fight was made with an older version. Something is missing.");
		if (ImGui::Button("Repair this fight")) added |= repairFight(ui, zone);
		ImGui::SetItemTooltip("Corrects what older versions did wrong: enemies that wake up, the button sequence of the brute, who brings the key, and who carries heroes.");
	}
	if (ImGui::Button("Move it in front of me")) {
		if (Vector3 place; placeForFight(ui, place)) {
			const Vector3 way = place - middleOf(zone);
			moveFight(zone, place);
			placesToFloor(ui, zone);
			moveCage(ui, zone, way);
		}
		ui.showSquadBoxes = true;
	}
	ImGui::SetItemTooltip("Look at a floor of the last sector first.");
	if (!gate) {
		static int padlocks = 2;
		if (ImGui::Button("Add a locked gate")) added = addGateToFight(ui, zone, padlocks) != nullptr;
		ImGui::SetItemTooltip("Behind the fight, seen from here. Enemies bring the keys. A zone and three triggers for it are added too.");
		ImGui::SameLine();
		ImGui::SetNextItemWidth(ImGui::GetFontSize() * 6.0f);
		ImGui::SliderInt("Padlocks", &padlocks, 1, 3, "%d", ImGuiSliderFlags_AlwaysClamp);
		if (startOf(ui.kenv, zone)) ImGui::TextWrapped("It starts when a hero enters the small zone in the middle.");
		else if (!added) {
			if (ImGui::Button("Start it when a hero comes")) added = addStartToFight(ui, zone) != nullptr;
			ImGui::SetItemTooltip("Adds a zone in the middle and a trigger. Without it, one of your own triggers has to start the fight.");
		}
	}
	return added;
}
