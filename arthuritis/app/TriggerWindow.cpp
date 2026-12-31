#include "TriggerWindow.h"
#include "AddThings.h"
#include "MapWindow.h"
#include "Names.h"
#include "RuleEditor.h"
#include "../contracts/search.h"

#include "EditorInterface.h"
#include "KEnvironment.h"
#include "CoreClasses/CKLogic.h"

#include <imgui/imgui.h>
#include <fmt/format.h>

using namespace arthuritis;
using EditorUI::EditorInterface;

namespace {
	std::string nameOf(const Logic& logic, int thing) { return logic.things[thing].name(names().useFrench); }

	// "pressed", or with the name of the sender if it is another thing. States come after it: "pressed, if completely closed"
	std::string whenText(const Logic& logic, int trigger, const CKObject* own)
	{
		std::string events, states;
		int more = 0;
		for (auto& l : logic.links) {
			if (l.to != trigger) continue;
			const bool state = l.text.starts_with("if ");
			std::string& text = state ? states : events;
			if (!text.empty()) { ++more; continue; }
			text = logic.things[l.from].object == own ? l.text : nameOf(logic, l.from) + ": " + l.text;
		}
		if (events.empty() && states.empty()) return "(always)";
		std::string text = events + (!events.empty() && !states.empty() ? ", " : "") + states;
		return more ? fmt::format("{} (+{})", text, more) : text;
	}

	std::string doesText(const Logic& logic, int trigger, const CKObject* own)
	{
		std::string text;
		int more = 0;
		for (const bool mine : { true, false })	// first what it does to this thing
			for (auto& l : logic.links) {
				if (l.from != trigger || (logic.things[l.to].object == own) != mine) continue;
				if (!text.empty()) { ++more; continue; }
				text = mine ? l.text : nameOf(logic, l.to) + ": " + l.text;
			}
		if (text.empty()) return "(nothing yet)";
		return more ? fmt::format("{} (+{})", text, more) : text;
	}
}

void TriggerWindow::open(CKTrigger* trigger)
{
	m_trigger = trigger;
	m_renaming = false;
	show = true;
}

void TriggerWindow::follow(MapWindow& map)
{
	auto& logic = map.logic;
	auto partner = [&](CKTrigger* trigger) -> CKObject* {	// a thing to show this trigger with
		const int index = logic.find(trigger);
		for (const bool cause : { true, false })
			for (auto& l : logic.links)
				if ((cause ? l.to : l.from) == index)
					if (CKObject* object = logic.things[cause ? l.from : l.to].object; !object->isSubclassOf<CKTrigger>()) return object;
		return nullptr;
	};
	if (logic.find(m_object) == -1) m_object = nullptr;
	if (logic.find(m_trigger) == -1) m_trigger = nullptr;

	if (CKObject* now = map.selected(); now != m_seen) {
		m_seen = now;
		m_renaming = false;
		if (CKTrigger* trigger = now ? now->dyncast<CKTrigger>() : nullptr) {
			const int index = logic.find(trigger), object = logic.find(m_object);
			const bool connected = std::any_of(logic.links.begin(), logic.links.end(), [&](auto& l) { return object != -1 && (l.from == object && l.to == index || l.to == object && l.from == index); });
			if (!connected) m_object = partner(trigger);
			m_trigger = trigger;
		}
		else {
			m_object = now;
			m_trigger = nullptr;
		}
	}

	starts.clear();
	changes.clear();
	const int own = logic.find(m_object);
	if (own == -1) return;
	std::vector<int> causes, effects;
	auto add = [&](std::vector<int>& list, int thing) {
		if (logic.things[thing].object->isSubclassOf<CKTrigger>() && std::find(list.begin(), list.end(), thing) == list.end()) list.push_back(thing);
	};
	for (auto& l : logic.links) {
		if (l.from == own) add(l.text.starts_with("if ") ? effects : causes, l.to);	// only asking how it is does not start anything
		if (l.to == own) add(effects, l.from);
	}
	for (int i : causes) starts.push_back({ logic.things[i].object->cast<CKTrigger>(), whenText(logic, i, m_object), doesText(logic, i, m_object) });
	for (int i : effects)
		if (std::find(causes.begin(), causes.end(), i) == causes.end()) changes.push_back({ logic.things[i].object->cast<CKTrigger>(), whenText(logic, i, m_object), doesText(logic, i, m_object) });
	if (!m_trigger && !starts.empty()) m_trigger = starts[0].trigger;
	if (!m_trigger && !changes.empty()) m_trigger = changes[0].trigger;
}

void TriggerWindow::find(EditorInterface& ui, MapWindow& map)
{
	auto& logic = map.logic;
	// An empty trigger makes the game crash. It has no connection to anything, so it would be hard to find
	for (CKObject* object : ui.kenv.levelObjects.getClassType<CKTrigger>().objects)
		if (CKTrigger* trigger = object->cast<CKTrigger>(); !trigger->condition) {
			ImGui::PushStyleColor(ImGuiCol_Text, 0xFF5050FF);
			ImGui::TextWrapped("\"%s\" is empty. The game crashes with it.", names().of(trigger).c_str());
			ImGui::PopStyleColor();
			if (ImGui::Button("Show it")) map.select(trigger);
			break;
		}

	ImGui::SetNextItemWidth(-1.0f);
	ImGui::InputTextWithHint("##find", "Search all triggers of the level", m_search, sizeof(m_search), ImGuiInputTextFlags_AutoSelectAll);
	const std::string text = m_search;
	if (text.find_first_not_of(' ') == text.npos) return;
	if (m_allVersion != logic.version() || m_searched != text) {
		if (m_allVersion != logic.version()) {
			m_all.clear();
			for (int i = 0; i < (int)logic.things.size(); ++i)
				if (CKTrigger* trigger = logic.things[i].object->dyncast<CKTrigger>())
					m_all.push_back({ trigger, whenText(logic, i, nullptr), doesText(logic, i, nullptr) });
		}
		m_allVersion = logic.version();
		m_searched = text;
		std::vector<SearchItem> items;
		for (auto& row : m_all) {
			const Thing& thing = logic.things[logic.find(row.trigger)];
			items.push_back({ names().of(row.trigger), thing.english, row.when + " " + row.does, thing.full + " " + thing.original });
		}
		m_found = search(items, text, 200);
	}
	const float height = ImGui::GetTextLineHeightWithSpacing() * (std::clamp<size_t>(m_found.size(), 1, 10) + 1.4f);
	if (ImGui::BeginTable("found", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersInnerV, ImVec2(0.0f, height))) {
		ImGui::TableSetupScrollFreeze(0, 1);
		ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 1.0f);
		ImGui::TableSetupColumn("When", ImGuiTableColumnFlags_WidthStretch, 1.0f);
		ImGui::TableSetupColumn("Do", ImGuiTableColumnFlags_WidthStretch, 1.0f);
		ImGui::TableHeadersRow();
		CKTrigger* clicked = nullptr;
		for (int i : m_found) {
			const Row& row = m_all[i];
			ImGui::PushID(row.trigger);
			ImGui::TableNextColumn();
			const std::string& name = names().of(row.trigger);
			const std::string when = row.trigger->condition ? row.when : "(empty)";
			if (ImGui::Selectable((name + "##row").c_str(), row.trigger == m_trigger, ImGuiSelectableFlags_SpanAllColumns)) clicked = row.trigger;
			if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s\nWHEN %s\nDO %s", name.c_str(), when.c_str(), row.does.c_str());
			ImGui::TableNextColumn();
			ImGui::TextUnformatted(when.c_str());
			ImGui::TableNextColumn();
			ImGui::TextUnformatted(row.does.c_str());
			ImGui::PopID();
		}
		if (m_found.empty()) {
			ImGui::TableNextColumn();
			ImGui::TextDisabled("Nothing found.");
		}
		ImGui::EndTable();
		if (clicked) map.select(clicked);	// the list stays, to look at the next one
	}
}

void TriggerWindow::list(EditorInterface& ui, MapWindow& map)
{
	auto table = [&](const char* title, const std::vector<Row>& rows, const char* empty) {
		ImGui::SeparatorText(title);
		if (rows.empty()) {
			ImGui::TextDisabled("%s", empty);
			return;
		}
		const float height = ImGui::GetTextLineHeightWithSpacing() * (std::min<size_t>(rows.size(), 7) + 1.4f);
		if (!ImGui::BeginTable(title, 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_BordersInnerV, ImVec2(0.0f, height))) return;
		ImGui::TableSetupScrollFreeze(0, 1);
		ImGui::TableSetupColumn("When", ImGuiTableColumnFlags_WidthStretch, 1.0f);
		ImGui::TableSetupColumn("Do", ImGuiTableColumnFlags_WidthStretch, 1.2f);
		ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 0.8f);
		ImGui::TableHeadersRow();
		for (auto& row : rows) {
			ImGui::PushID(row.trigger);
			ImGui::TableNextColumn();
			if (ImGui::Selectable((row.when + "##row").c_str(), row.trigger == m_trigger, ImGuiSelectableFlags_SpanAllColumns)) {
				m_trigger = row.trigger;
				m_renaming = false;
			}
			const std::string& name = names().of(row.trigger);
			if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s\nWHEN %s\nDO %s", name.c_str(), row.when.c_str(), row.does.c_str());
			ImGui::TableNextColumn();
			ImGui::TextUnformatted(row.does.c_str());
			ImGui::TableNextColumn();
			ImGui::TextUnformatted(name.c_str());
			ImGui::PopID();
		}
		ImGui::EndTable();
	};
	table("Triggers it starts", starts, "(none)");
	if (!eventSlots(ui, m_object).empty()) {
		ImGui::TextUnformatted("New trigger for:");
		newRuleButtons(ui, map, m_object);
	}
	else
		ImGui::TextDisabled("It cannot start a trigger itself.");
	table("Triggers that change or check it", changes, "(none)");
}

void TriggerWindow::one(EditorInterface& ui, MapWindow& map)
{
	CKTrigger* trigger = m_trigger;
	ImGui::PushID(trigger);
	ImGui::Spacing();
	ImGui::PushStyleColor(ImGuiCol_Text, kindColor(Kind::Rule));
	ImGui::SeparatorText(names().of(trigger).c_str());
	ImGui::PopStyleColor();

	if (m_renaming) {
		if (m_focus) ImGui::SetKeyboardFocusHere();
		m_focus = false;
		ImGui::SetNextItemWidth(-50.0f);
		const bool enter = ImGui::InputTextWithHint("##name", "empty = normal name", m_name, sizeof(m_name), ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
		const bool cancel = ImGui::IsItemDeactivated() && ImGui::IsKeyPressed(ImGuiKey_Escape);
		ImGui::SameLine();
		if (ImGui::Button("OK") || enter) {
			names().setOwn(trigger, m_name);
			m_renaming = false;
		}
		else if (cancel) m_renaming = false;
	}
	else if (ImGui::Button("Rename")) {
		m_renaming = m_focus = true;
		strncpy_s(m_name, names().of(trigger).c_str(), _TRUNCATE);
	}
	auto button = [&](const char* text, const char* help) {
		ImGui::SameLine();
		if (ImGui::GetContentRegionAvail().x < ImGui::CalcTextSize(text).x + ImGui::GetStyle().FramePadding.x * 2.0f) ImGui::NewLine();
		const bool clicked = ImGui::Button(text);
		ImGui::SetItemTooltip("%s", help);
		return clicked;
	};
	if (!m_renaming) {
		if (canBeRemoved(ui.kenv, trigger) && button("Remove", "Takes this trigger out of the level. It asks first."))
			map.removing.ask(ui, trigger);
		if (ruleChanged(map.logic, trigger) && button("Undo changes", "This trigger is again as it was before your first change here.")) {
			undoRule(ui, map.logic, trigger);
			map.logic.refresh();
		}
		if (button("What happens?", "Shows step by step what follows.")) {
			map.whatIf.show = true;
			map.whatIf.followRule(ui, map, trigger);
		}
		if (button("Show in map", "Shows this trigger in the logic map.")) {
			map.showMap = true;
			map.select(trigger);
		}
	}
	CKObject* goTo = nullptr;
	if (editRule(ui, map, trigger, goTo)) map.logic.refresh();
	ImGui::PopID();
	if (goTo) map.selectAny(ui, goTo);
}

void TriggerWindow::window(EditorInterface& ui, MapWindow& map)
{
	if (!show) return;
	follow(map);
	const ImVec2 screen = ImGui::GetMainViewport()->Size;
	ImGui::SetNextWindowPos({ 10.0f, 105.0f }, ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize({ 460.0f, std::clamp(screen.y - 165.0f, 400.0f, 760.0f) }, ImGuiCond_FirstUseEver);
	// ### : another window than the old one with this name
	if (ImGui::Begin("Triggers###ObjectTriggers", &show)) {
		find(ui, map);
		follow(map);	// a click in the search can choose another one
		if (m_object) {
			const Thing& thing = map.logic.things[map.logic.find(m_object)];
			ImGui::PushStyleColor(ImGuiCol_Text, kindColor(thing.kind));
			ImGui::TextUnformatted(thing.name(names().useFrench).c_str());
			ImGui::PopStyleColor();
			ImGui::SameLine();
			ImGui::TextDisabled("%s", thing.type.c_str());
			list(ui, map);
		}
		else if (!m_trigger)
			ImGui::TextWrapped("Click a thing in the level, such as a plate or a gate. Then its triggers are shown here. Or search for a trigger above.");
		if (m_trigger && map.logic.find(m_trigger) != -1) one(ui, map);
	}
	ImGui::End();
}
