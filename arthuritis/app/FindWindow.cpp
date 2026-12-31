#define NOMINMAX
#include "FindWindow.h"
#include "MapWindow.h"

#include "EditorInterface.h"
#include "KEnvironment.h"

#include <imgui/imgui.h>
#include <fmt/format.h>

#include <cmath>
#include <unordered_set>

using namespace EditorUI;
using namespace arthuritis;

static const float NEAR_DISTANCE = 30.0f;

void FindWindow::collect(EditorInterface& ui)
{
	std::vector<CKObject*> objects;
	for (auto& category : ui.kenv.levelObjects.categories)
		for (auto& type : category.type)
			for (CKObject* object : type.objects) {
				const int number = object->getClassCategory();
				const TypeInfo* info = findType(classOf(object));
				// The steps of a cutscene are parts of it, and 3D objects are in the scene graph
				if (m_everything || number == 2 || number == 4 || (info && info->group != STEPS && number != 11))
					objects.push_back(object);
			}
	m_list.collect(ui, objects);
}

void FindWindow::filter(EditorInterface& ui, MapWindow& map)
{
	std::unordered_set<CKObject*> withLogic;
	if (m_withLogic)
		for (auto& link : map.logic.links) {
			withLogic.insert(map.logic.things[link.from].object);
			withLogic.insert(map.logic.things[link.to].object);
		}
	const Vector3 camera = ui.camera.position;
	if (m_near)
		for (auto& item : m_list.items) {
			Vector3 place;
			item.distance = placeOfThing(item.object, place) ? (place - camera).len3() : -1.0f;
		}
	m_list.filter([&](const ThingList::Item& item) {
		if (m_sector >= 0 && item.sector != m_sector) return false;
		if (m_sector == SHOWN_SECTORS && !(item.sector && ui.isSectorShown(item.sector))) return false;
		if (m_withLogic && !withLogic.contains(item.object)) return false;
		return !m_near || (item.distance >= 0.0f && item.distance <= NEAR_DISTANCE);
	});
	if (m_near)
		m_list.sortByDistance();
	m_camera[0] = camera.x; m_camera[1] = camera.y; m_camera[2] = camera.z;
	m_lastMeasure = ImGui::GetTime();
	m_shownSectors.assign(ui.shownSectors.begin(), ui.shownSectors.end());
}

void FindWindow::window(EditorInterface& ui, MapWindow& map)
{
	if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_F, false)) {
		show = true;
		m_list.focusSearch = m_list.replaceSearch = true;
		ImGui::SetWindowFocus("Find");
	}
	if (!show)
		return;
	ImGui::SetNextWindowPos({ 5.0f, 105.0f }, ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize({ 700.0f, 560.0f }, ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSizeConstraints({ 480.0f, 250.0f }, { 10000.0f, 10000.0f });
	ImGui::SetNextWindowBgAlpha(1.0f);
	if (!ImGui::Begin("Find", &show)) {
		ImGui::End();
		return;
	}
	bool changed = false;
	if (m_version != map.logic.version()) {
		// Another level, or things were added, removed or renamed
		if (m_sector > (int)ui.shownSectors.size() - 1)
			m_sector = ALL_SECTORS;
		collect(ui);
		m_version = map.logic.version();
		changed = true;
	}
	if (ImGui::IsWindowAppearing())
		m_list.focusSearch = true;
	const bool searchChanged = m_list.drawSearch("Search everything: gate, plate, music...");

	bool clickedFilter = false;
	auto sectorText = [](int sector) -> std::string {
		return sector == ALL_SECTORS ? "All sectors" : sector == SHOWN_SECTORS ? "Shown sectors" : sector == WHOLE_LEVEL ? "Whole level" : fmt::format("Sector {}", sector);
	};
	ImGui::SetNextItemWidth(130.0f);
	if (ImGui::BeginCombo("##sector", sectorText(m_sector).c_str(), ImGuiComboFlags_HeightLargest)) {
		auto choice = [&](int sector, const char* help) {
			if (ImGui::Selectable(sectorText(sector).c_str(), m_sector == sector)) {
				m_sector = sector;
				clickedFilter = true;
			}
			if (help) ImGui::SetItemTooltip("%s", help);
		};
		choice(ALL_SECTORS, nullptr);
		choice(SHOWN_SECTORS, "The sectors that the 3D view shows.");
		choice(WHOLE_LEVEL, "Things that belong to no single sector, such as the heroes, the main camera and many sounds.");
		for (int i = 1; i < (int)ui.shownSectors.size(); ++i)
			choice(i, nullptr);
		ImGui::EndCombo();
	}
	ImGui::SameLine();
	clickedFilter |= ImGui::Checkbox("Near the camera", &m_near);
	ImGui::SetItemTooltip("Only objects and detectors around the camera of the 3D view, the nearest first.\nOther things, such as triggers and music, have no place in the level.");
	ImGui::SameLine();
	clickedFilter |= ImGui::Checkbox("With logic", &m_withLogic);
	ImGui::SetItemTooltip("Only things that a trigger watches or gives a command to, and the triggers themselves.");
	ImGui::SameLine();
	if (ImGui::Checkbox("Show everything", &m_everything)) {
		collect(ui);
		clickedFilter = true;
	}
	ImGui::SetItemTooltip("Also shows internal parts of the game. You should not need them.");
	if (clickedFilter)
		m_list.focusSearch = true;

	if (m_sector == SHOWN_SECTORS && !std::equal(m_shownSectors.begin(), m_shownSectors.end(), ui.shownSectors.begin(), ui.shownSectors.end()))
		changed = true;
	if (m_near && ImGui::GetTime() - m_lastMeasure > 0.3) {
		const Vector3 c = ui.camera.position;
		if (std::hypot(c.x - m_camera[0], c.y - m_camera[1], c.z - m_camera[2]) > 1.0f)
			changed = true;
	}
	if (changed || clickedFilter || searchChanged)
		filter(ui, map);
	if (m_list.drawCategories())
		filter(ui, map);
	ImGui::SameLine();

	ImGui::BeginChild("things");
	const int clicked = m_list.drawTable(ui, map.selected(), m_near);
	ImGui::EndChild();
	if (clicked != -1) {
		CKObject* object = m_list.items[clicked].object;
		map.selectAny(ui, object);
		if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
			map.flyTo(ui, object);
	}
	ImGui::End();
}
