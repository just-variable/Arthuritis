#define NOMINMAX
#include "Picker.h"
#include "MapWindow.h"
#include "Names.h"
#include "ThingList.h"

#include "EditorInterface.h"
#include "EditorUI/EditorWidgets.h"
#include "EditorUI/EnglishNames.h"
#include "EditorUI/IGTriggerEditor.h"
#include "KEnvironment.h"
#include "CoreClasses/CKLogic.h"
#include "CoreClasses/CKHook.h"
#include "CoreClasses/CKGroup.h"

#include <imgui/imgui.h>
#include <fmt/format.h>

#include <algorithm>
#include <set>

using namespace EditorUI;
using namespace arthuritis;

namespace {
	template <class F> void forEachAction(EditorInterface& ui, F&& f)
	{
		for (CKObject* object : ui.kenv.levelObjects.getClassType<CKTrigger>().objects)
			for (auto& act : object->cast<CKTrigger>()->actions)
				if (act.target.bound && act.target.get())
					f(act);
	}

	// Only one list can be open at a time
	struct ObjectList : ThingList {
		std::vector<int> quick;			// selected, favourites, recent
		int levelLoads = 0;
		bool everything = false;
		bool thisSector = false, wholeLevel = false;	// stay as they are for the next list
		int sector = 0;					// of the rule, 0: it belongs to the whole level
		bool inSector(const Item& item) const { return !thisSector || !sector || item.sector == sector || (item.sector == 0 && wholeLevel); }
	} g_list;

	void collect(EditorInterface& ui, MapWindow& map, CKObject* current, CKObject* target, int command)
	{
		std::set<ClassId> allowed;
		forEachAction(ui, [&](CKTrigger::Action& act) {
			if (!target)
				allowed.insert(classOf(act.target.get()));
			else if (act.event == command && classOf(act.target.get()) == classOf(target) && act.value.index() == 3)
				if (auto& ref = std::get<3>(act.value); ref.bound && ref.get())
					allowed.insert(classOf(ref.get()));
		});
		if (!target)
			for (auto& t : targetTypes) allowed.insert({ t.category, t.id });
		else if (allowed.empty())
			for (auto& t : valueTypes) allowed.insert({ t.category, t.id });

		auto& list = g_list;
		list.levelLoads = ui.levelLoads;
		list.sector = sectorOfThing(ui, ui.selectedTrigger.get());
		std::vector<CKObject*> objects;
		for (auto& category : ui.kenv.levelObjects.categories)
			for (auto& type : category.type)
				for (CKObject* object : type.objects)
					if (list.everything || object == current || allowed.contains(classOf(object)))
						objects.push_back(object);
		list.collect(ui, objects);

		// What the user worked with last is probably what they look for
		list.quick.clear();
		auto addQuick = [&](CKObject* object) {
			for (int i = 0; i < (int)list.items.size(); ++i)
				if (list.items[i].object == object && std::find(list.quick.begin(), list.quick.end(), i) == list.quick.end())
					list.quick.push_back(i);
		};
		if (map.selected()) addQuick(map.selected());
		for (CKObject* object : map.recent(12))
			if (list.quick.size() < 4) addQuick(object);
		for (CKObject* object : names().favourites())
			if (list.quick.size() < 8) addQuick(object);
	}

	// Looks like a dropdown. Returns true if it was clicked
	bool dropdownButton(const char* id, const std::string& text, float width, uint32_t color = 0)
	{
		ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, { 0.0f, 0.5f });
		ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));
		if (color) ImGui::PushStyleColor(ImGuiCol_Text, color);
		std::string shown = text;
		const float room = (width > 0.0f ? width : ImGui::GetContentRegionAvail().x) - 26.0f;
		if (ImGui::CalcTextSize(shown.c_str()).x > room) {
			while (shown.size() > 1 && ImGui::CalcTextSize((shown + "...").c_str()).x > room) {
				shown.pop_back();
				while (shown.size() > 1 && ((unsigned char)shown.back() & 0xC0) == 0x80) shown.pop_back();	// whole letters
			}
			if (((unsigned char)shown.back() & 0xC0) == 0xC0) shown.pop_back();
			shown += "...";
		}
		const bool clicked = ImGui::Button((shown + "###" + id).c_str(), { width, 0.0f });
		if (color) ImGui::PopStyleColor();
		ImGui::PopStyleColor();
		ImGui::PopStyleVar();
		const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
		const float x = b.x - 12.0f, y = (a.y + b.y) / 2.0f;
		ImGui::GetWindowDrawList()->AddTriangleFilled({ x - 4.0f, y - 2.0f }, { x + 4.0f, y - 2.0f }, { x, y + 3.0f }, 0xFFFFFFFF);
		return clicked;
	}

	// Returns true if the user chose something
	bool objectPopup(EditorInterface& ui, MapWindow& map, CKObject* current, CKObject* target, int command, CKObject*& choice)
	{
		auto& list = g_list;
		bool changed = false;
		if (ImGui::IsWindowAppearing()) {
			list.query[0] = 0;
			list.category = -1;
			list.everything = false;
			collect(ui, map, current, target, command);
			list.focusSearch = changed = true;
		}
		else if (list.levelLoads != ui.levelLoads) {	// its objects are gone
			ImGui::CloseCurrentPopup();
			return false;
		}
		const bool searchChanged = list.drawSearch(target ? "Search..." : "Search: door, music, plate...");
		if (list.sector) {
			changed |= ImGui::Checkbox(fmt::format("Show only actions in this sector ({})###sector", list.sector).c_str(), &list.thisSector);
			ImGui::SetItemTooltip("Only things in the same sector as the trigger.");
			if (list.thisSector) {
				ImGui::SameLine();
				changed |= ImGui::Checkbox("and the whole level", &list.wholeLevel);
				ImGui::SetItemTooltip("Also things that belong to no single sector, such as the heroes, the main camera and many sounds.");
			}
		}
		else {
			bool off = false;
			ImGui::BeginDisabled();
			ImGui::Checkbox("Show only actions in this sector###sector", &off);
			ImGui::EndDisabled();
			if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
				ImGui::SetTooltip("This trigger belongs to the whole level, not to one sector.");
		}
		ImGui::SameLine();
		if (ImGui::Checkbox("Show everything", &list.everything)) {
			collect(ui, map, current, target, command);
			changed = true;
		}
		ImGui::SetItemTooltip("Also shows internal parts of the game that no action uses. You should not need them.");
		if (changed) list.focusSearch = true;
		auto filter = [&] { list.filter([&](const ThingList::Item& item) { return list.inSector(item); }); };
		if (changed || searchChanged)
			filter();
		if (list.drawCategories())
			filter();
		ImGui::SameLine();

		ImGui::BeginChild("things");
		int clicked = -1;
		if (!list.query[0] && list.category == -1) {
			std::vector<int> quick = list.quick;
			std::erase_if(quick, [&](int i) { return !list.inSector(list.items[i]); });
			if (!quick.empty()) {
				ImGui::SeparatorText("Selected, recent and favourites");
				clicked = list.drawRows(ui, "quick", quick, current);
				ImGui::SeparatorText("All");
			}
		}
		if (const int i = list.drawTable(ui, current); i != -1)
			clicked = i;
		ImGui::EndChild();
		if (clicked != -1)
			choice = list.items[clicked].object;
		return clicked != -1;
	}

	bool pickObject(EditorInterface& ui, MapWindow& map, const char* label, KAnyPostponedRef& ref, CKObject* target, int command)
	{
		CKObject* current = ref.ref.get();
		ImGui::PushID(label);
		const float width = ImGui::CalcItemWidth();
		const std::string text = current ? nameText(ui.kenv, current) + "   (" + typeText(ui.kenv, current) + ")" : target ? "Nothing chosen" : "Choose what this action is for...";
		if (dropdownButton("object", text, width, current ? 0 : 0xFF40C8FF))
			ImGui::OpenPopup("choose");
		if (current)
			ImGui::SetItemTooltip("%s", EnglishNames::withoutPath(ui.kenv.getObjectName(current)).c_str());
		// Things can still be dragged here from other windows
		bool changed = false;
		if (ImGui::BeginDragDropTarget()) {
			if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("CKObject")) {
				ref.ref.anyreset(*(CKObject**)payload->Data);
				changed = ref.ref.get() != current;
			}
			ImGui::EndDragDropTarget();
		}
		if (current) IGObjectDragDropSource(ui, current);
		if (target) {
			ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x);
			ImGui::TextUnformatted(label);
		}
		ImGui::SetNextWindowSize({ 760.0f, 480.0f }, ImGuiCond_Always);
		ImGui::SetNextWindowBgAlpha(1.0f);
		if (ImGui::BeginPopup("choose")) {
			CKObject* choice = nullptr;
			if (objectPopup(ui, map, current, target, command, choice)) {
				ref.ref.anyreset(choice);
				changed = choice != current;
				ImGui::CloseCurrentPopup();
			}
			if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
				ImGui::CloseCurrentPopup();
			ImGui::EndPopup();
		}
		ImGui::PopID();
		return changed;
	}

	struct Command { int first, last; std::string name; int uses; };

	// What a thing can be told to do: commands with a name, and others that the game uses for things of this type
	std::vector<Command> commandsOf(EditorInterface& ui, CKObject* target, const CKTrigger::Action& action)
	{
		std::vector<Command> list;
		auto& encyclopedia = ui.g_encyclo;
		encyclopedia.getEventJson(0, 0);	// loads it if needed
		auto addAll = [&](const nlohmann::json& events) {
			for (auto& event : events) {
				auto [first, last] = Encyclopedia::decodeRange(event.at("id").get_ref<const std::string&>());
				if (std::none_of(list.begin(), list.end(), [&](auto& c) { return c.first <= first && first <= c.last; }))
					list.push_back({ first, last, event.at("name").get<std::string>(), 0 });
			}
		};
		for (int id : target->getClassHierarchy()) {
			auto it = encyclopedia.kclasses.find(id);
			if (it == encyclopedia.kclasses.end())
				continue;
			if (auto events = it->second.find("events"); events != it->second.end())
				addAll(events.value());
			if (auto sets = it->second.find("includeSets"); sets != it->second.end())
				for (auto& name : sets.value())
					if (auto set = encyclopedia.eventSets.find(name.get_ref<const std::string&>()); set != encyclopedia.eventSets.end())
						addAll(set->second.at("events"));
		}
		forEachAction(ui, [&](CKTrigger::Action& act) {
			if (classOf(act.target.get()) != classOf(target))
				return;
			auto it = std::find_if(list.begin(), list.end(), [&](auto& c) { return c.first <= act.event && act.event <= c.last; });
			if (it == list.end() && &act == &action)
				return;	// it may be left from another target
			if (it == list.end())
				it = list.insert(list.end(), { act.event, act.event, "", 0 });
			++it->uses;
		});
		std::stable_sort(list.begin(), list.end(), [](auto& a, auto& b) {
			if (a.name.empty() != b.name.empty()) return b.name.empty();
			return a.uses > b.uses;
		});
		return list;
	}

	std::string commandText(const Command& command)
	{
		std::string s = command.name;
		if (s.empty())
			return fmt::format("Unknown command {:04X}", command.first);
		if (size_t p = s.find(" (probably)"); p != s.npos)
			s.replace(p, 11, "?");
		return s;
	}

	// The game expects a certain kind of value with each command: use the same as its own actions
	void useValueTypeOfGame(EditorInterface& ui, CKTrigger::Action& action)
	{
		int uses[4] = {};
		forEachAction(ui, [&](CKTrigger::Action& act) {
			if (&act != &action && act.event == action.event && classOf(act.target.get()) == classOf(action.target.get()))
				++uses[act.value.index()];
		});
		const int best = int(std::max_element(uses, uses + 4) - uses);
		if (uses[best] == 0 || (int)action.value.index() == best)
			return;
		switch (best) {
		case 0: action.value.emplace<0>(); break;
		case 1: action.value.emplace<1>(); break;
		case 2: action.value.emplace<2>(); break;
		case 3: action.value.emplace<3>(); break;
		}
	}

	bool pickCommand(EditorInterface& ui, CKTrigger::Action& action)
	{
		const float width = ImGui::CalcItemWidth();
		CKObject* target = action.target.bound ? action.target.get() : nullptr;
		if (!target) {
			ImGui::BeginDisabled();
			dropdownButton("command", "First choose what it is for", width);
			ImGui::EndDisabled();
			return false;
		}
		const nlohmann::json* json = ui.g_encyclo.getEventJson(target->getClassHierarchy(), action.event);
		Command current{ action.event, action.event, "", 0 };
		if (json) {
			auto [first, last] = Encyclopedia::decodeRange(json->at("id").get_ref<const std::string&>());
			current = { first, last, json->at("name").get<std::string>(), 0 };
		}
		const bool range = current.first != current.last;
		bool changed = false;
		std::string text = commandText(current);
		if (!json) {
			// Probably the target was changed, and the command belongs to the old one
			bool usedByGame = false;
			forEachAction(ui, [&](CKTrigger::Action& act) { usedByGame |= &act != &action && act.event == action.event && classOf(act.target.get()) == classOf(target); });
			if (!usedByGame)
				text = action.event == 0 ? "Choose what it should do" : fmt::format("Command {:04X} may not fit. Click to choose another", action.event);
		}
		if (dropdownButton("command", text, range ? width - 60.0f : width, json ? 0 : 0xFF40C8FF))
			ImGui::OpenPopup("chooseCommand");
		ImGui::SetItemTooltip("%s\nCommand %04X. A question mark means: probably, but not tested in the game.", text.c_str(), action.event);
		if (range) {
			ImGui::SameLine();
			ImGui::SetNextItemWidth(60.0f - ImGui::GetStyle().ItemSpacing.x);
			int index = action.event - current.first;
			if (ImGui::InputInt("##index", &index, 0, 0)) {
				action.event = (uint16_t)std::clamp(current.first + index, current.first, current.last);
				changed = true;
			}
		}
		ImGui::SetNextWindowSizeConstraints({ 460.0f, 0.0f }, { 760.0f, 420.0f });
		ImGui::SetNextWindowBgAlpha(1.0f);
		if (ImGui::BeginPopup("chooseCommand")) {
			static std::vector<Command> list;
			if (ImGui::IsWindowAppearing())
				list = commandsOf(ui, target, action);
			ImGui::TextDisabled("What should \"%s\" do?", nameText(ui.kenv, target).c_str());
			bool unknown = false;
			if (ImGui::BeginTable("commands", 2)) {
				ImGui::TableSetupColumn("name", ImGuiTableColumnFlags_WidthStretch);
				ImGui::TableSetupColumn("uses", ImGuiTableColumnFlags_WidthFixed, 150.0f);
				for (auto& command : list) {
					ImGui::TableNextRow();
					ImGui::TableNextColumn();
					if (command.name.empty() && !unknown) {
						unknown = true;
						ImGui::SeparatorText("Not understood yet");
						ImGui::TableNextRow();
						ImGui::TableNextColumn();
					}
					const bool isCurrent = command.first <= action.event && action.event <= command.last;
					if (ImGui::Selectable(fmt::format("{}###{}", commandText(command), command.first).c_str(), isCurrent, ImGuiSelectableFlags_SpanAllColumns) && !isCurrent) {
						action.event = (uint16_t)command.first;
						useValueTypeOfGame(ui, action);
						changed = true;
					}
					ImGui::SetItemTooltip("Command %04X", command.first);
					ImGui::TableNextColumn();
					if (command.uses) ImGui::TextDisabled("used %dx in this level", command.uses);
				}
				ImGui::EndTable();
			}
			if (list.empty())
				ImGui::TextDisabled("No command is known for things of this type.");
			ImGui::Separator();
			ImGui::SetNextItemWidth(60.0f);
			changed |= ImGui::InputScalar("Other command (number, for experts)", ImGuiDataType_U16, &action.event, nullptr, nullptr, "%04X", ImGuiInputTextFlags_CharsHexadecimal);
			if (ImGui::IsKeyPressed(ImGuiKey_Escape, false))
				ImGui::CloseCurrentPopup();
			ImGui::EndPopup();
		}
		return changed;
	}
}

void arthuritis::installPickers(MapWindow& map)
{
	if (actionPickers.object)
		return;
	actionPickers.object = [&map](EditorInterface& ui, const char* label, KAnyPostponedRef& ref, CKObject* target, int command) { return pickObject(ui, map, label, ref, target, command); };
	actionPickers.command = [](EditorInterface& ui, CKTrigger::Action& action) { return pickCommand(ui, action); };
}
