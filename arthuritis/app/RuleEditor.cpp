#include "RuleEditor.h"
#include "AddThings.h"
#include "MapWindow.h"
#include "Names.h"
#include "Describe.h"

#include "EditorInterface.h"
#include "EditorUI/IGTriggerEditor.h"
#include "KEnvironment.h"
#include "CKUtils.h"
#include "CoreClasses/CKLogic.h"

#include <imgui/imgui.h>
#include <fmt/format.h>
#include <nlohmann/json.hpp>

#include <cstring>
#include <map>
#include <variant>
#include <vector>

using namespace arthuritis;
using EditorUI::EditorInterface;

namespace {
	using Value = std::variant<uint8_t, uint32_t, float, KWeakRef<CKObject>>;

	template <class V> Value copyValue(const V& value)
	{
		if (auto* b = std::get_if<0>(&value)) return *b;
		if (auto* i = std::get_if<1>(&value)) return *i;
		if (auto* f = std::get_if<2>(&value)) return *f;
		auto& ref = std::get<3>(value);
		return KWeakRef<CKObject>(ref.bound ? ref.get() : nullptr);
	}
	template <class V> void putValue(V& to, const Value& from)
	{
		if (auto* b = std::get_if<0>(&from)) to.template emplace<0>(*b);
		else if (auto* i = std::get_if<1>(&from)) to.template emplace<1>(*i);
		else if (auto* f = std::get_if<2>(&from)) to.template emplace<2>(*f);
		else {
			// Kept as it is if possible: it can also hold objects that are not loaded
			CKObject* object = std::get<3>(from).get();
			if (to.index() == 3 && std::get<3>(to).bound && std::get<3>(to).get() == object)
				return;
			auto& ref = to.template emplace<3>();
			ref.ref.anyreset(object);
			ref.bound = true;
		}
	}
	bool same(const Value& a, const Value& b)
	{
		if (a.index() != b.index()) return false;
		if (a.index() == 3) return std::get<3>(a).get() == std::get<3>(b).get();
		if (auto* f = std::get_if<2>(&a)) return *f == std::get<2>(b);
		return a.index() == 0 ? std::get<0>(a) == std::get<0>(b) : std::get<1>(a) == std::get<1>(b);
	}

	// How a rule was before the first change. Weak references, so that nothing here keeps a level alive
	struct Before {
		struct Command { KWeakRef<CKObject> target; uint16_t event; Value value; };
		std::vector<Command> commands;
		std::vector<std::pair<KWeakRef<CKConditionNode>, uint32_t>> nodes;
		std::vector<std::pair<KWeakRef<CKComparedData>, Value>> constants;
		struct Event { KWeakRef<CKComparedData> data; KWeakRef<CKObject> sender; std::string slot; };
		std::vector<Event> events;
		KWeakRef<CKTrigger> rule;
	};
	std::map<CKTrigger*, Before> g_before;

	template <class F> void forEachNode(CKConditionNode* node, F&& f)
	{
		if (!node)
			return;
		f(node);
		if (CKCombiner* comb = node->dyncast<CKCombiner>())
			for (auto& child : comb->condNodeChildren)
				forEachNode(child.get(), f);
	}

	CKComparedData::CmpDataConstant* constantOf(CKComparedData* data)
	{
		return data && data->getDataType() == 1 ? std::get_if<CKComparedData::CmpDataConstant>(&data->cmpdatValue) : nullptr;
	}

	const Logic* g_logic = nullptr;	// of the map, it knows the senders of the events

	Before snapshot(CKTrigger* rule)
	{
		Before before;
		before.rule = rule;
		for (auto& act : rule->actions)
			before.commands.push_back({ KWeakRef<CKObject>(act.target.bound ? act.target.get() : nullptr), act.event, copyValue(act.value) });
		forEachNode(rule->condition.get(), [&](CKConditionNode* node) {
			before.nodes.push_back({ node, node->condNodeType });
			if (CKComparator* cmp = node->dyncast<CKComparator>()) {
				if (auto* constant = constantOf(cmp->rightCmpData.get()))
					before.constants.push_back({ cmp->rightCmpData.get(), copyValue(constant->value) });
				if (CKComparedData* left = cmp->leftCmpData.get(); g_logic && left && left->getDataType() == 2)
					if (auto* source = g_logic->sourceOf(left))
						before.events.push_back({ left, source->owner, source->slot });
			}
		});
		return before;
	}

	void remember(CKTrigger* rule)
	{
		auto it = g_before.find(rule);
		if (it == g_before.end() || it->second.rule.get() != rule)	// the address may belong to a rule of another level now
			g_before[rule] = snapshot(rule);
	}

	bool sameRule(const Before& a, const Before& b)
	{
		if (a.commands.size() != b.commands.size() || a.nodes.size() != b.nodes.size() || a.constants.size() != b.constants.size())
			return false;
		for (size_t i = 0; i < a.commands.size(); ++i)
			if (a.commands[i].target.get() != b.commands[i].target.get() || a.commands[i].event != b.commands[i].event || !same(a.commands[i].value, b.commands[i].value))
				return false;
		for (size_t i = 0; i < a.nodes.size(); ++i)
			if (a.nodes[i].first.get() != b.nodes[i].first.get() || a.nodes[i].second != b.nodes[i].second)
				return false;
		for (size_t i = 0; i < a.constants.size(); ++i)
			if (a.constants[i].first.get() != b.constants[i].first.get() || !same(a.constants[i].second, b.constants[i].second))
				return false;
		for (size_t i = 0; i < std::min(a.events.size(), b.events.size()); ++i)
			if (a.events[i].sender.get() != b.events[i].sender.get() || a.events[i].slot != b.events[i].slot)
				return false;
		return true;
	}

	// A small button that leads to a thing
	void goButton(CKObject* object, CKObject*& goTo)
	{
		if (!object || !canVisit(object))
			return;
		if (ImGui::SmallButton(">"))
			goTo = object;
		ImGui::SetItemTooltip("Go there: shows its details.");
	}

	bool combo(const char* id, int& choice, const std::vector<std::string>& texts)
	{
		float width = 0.0f;
		for (auto& t : texts) width = std::max(width, ImGui::CalcTextSize(t.c_str()).x);
		const auto& style = ImGui::GetStyle();
		ImGui::SetNextItemWidth(std::min(width + ImGui::GetFrameHeight() + style.FramePadding.x * 2.0f, std::max(80.0f, ImGui::GetContentRegionAvail().x)));
		bool changed = false;
		if (ImGui::BeginCombo(id, choice >= 0 && choice < (int)texts.size() ? texts[choice].c_str() : "?")) {
			for (int i = 0; i < (int)texts.size(); ++i)
				if (ImGui::Selectable(texts[i].c_str(), i == choice) && i != choice) {
					choice = i;
					changed = true;
				}
			ImGui::EndCombo();
		}
		return changed;
	}

	bool numberField(const char* id, uint32_t& number)
	{
		ImGui::SetNextItemWidth(70.0f);
		return ImGui::InputScalar(id, ImGuiDataType_S32, &number);
	}

	// Next thing on the same line if there is room for it, otherwise on a new line
	void nextPart(float width)
	{
		ImGui::SameLine();
		if (ImGui::GetContentRegionAvail().x < width)
			ImGui::NewLine();
	}	// NewLine keeps the indentation

	// Another thing that the rule waits for. Its first event is chosen, or the same one if it has it
	bool chooseSender(EditorInterface& ui, MapWindow& map, CKComparedData* data, CKObject* subject)
	{
		static char search[64] = "";
		static std::vector<CKObject*> senders;
		if (ImGui::SmallButton("...")) {
			search[0] = 0;
			senders.clear();
			for (auto& thing : map.logic.things)
				if (thing.object->getClassCategory() == 2 || thing.kind == Kind::Detector || thing.kind == Kind::Timer)
					if (!eventSlots(ui, thing.object).empty()) senders.push_back(thing.object);
			std::stable_sort(senders.begin(), senders.end(), [&](CKObject* a, CKObject* b) {
				const bool newA = isAdded(ui.kenv, a), newB = isAdded(ui.kenv, b);
				return newA != newB ? newA : names().of(a) < names().of(b);
			});
			ImGui::OpenPopup("sender");
		}
		ImGui::SetItemTooltip("Wait for another thing instead.");
		bool changed = false;
		ImGui::SetNextWindowSize(ImVec2(300.0f, 320.0f));
		if (ImGui::BeginPopup("sender")) {
			if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
			ImGui::SetNextItemWidth(-1.0f);
			ImGui::InputTextWithHint("##search", "Search", search, sizeof(search));
			auto lower = [](std::string s) { for (char& c : s) c = (char)std::tolower((unsigned char)c); return s; };
			const std::string wanted = lower(search);
			for (CKObject* object : senders) {
				const std::string& name = names().of(object);
				if (!wanted.empty() && lower(name).find(wanted) == std::string::npos) continue;
				ImGui::PushID(object);
				if (ImGui::Selectable(name.c_str(), object == subject) && object != subject) {
					const auto slots = eventSlots(ui, object);
					const std::string old = map.logic.sourceOf(data)->slot;
					const bool same = std::any_of(slots.begin(), slots.end(), [&](auto& s) { return s.slot == old; });
					changed = setEvent(ui, map.logic, data, object, same ? old : slots[0].slot);
					map.logic.changed();
				}
				ImGui::PopID();
				if (changed) break;
			}
			ImGui::EndPopup();
		}
		return changed;
	}

	bool editCondition(EditorInterface& ui, MapWindow& map, CKConditionNode* node, int depth, CKObject*& goTo)
	{
		static const std::vector<std::string> combiners = { "all of these", "not all of these", "at least one of these", "none of these", "exactly one of these" };
		static const std::vector<std::string> comparisons = { "is at most", "is less than", "is at least", "is more than", "is", "is not" };
		if (!node)
			return false;
		bool changed = false;
		ImGui::PushID(node);
		const float indent = 14.0f * depth + 1.0f;
		ImGui::Indent(indent);
		int op = node->condNodeType >> 1;	// the lowest bit has another, unknown meaning
		auto setOp = [&] { node->condNodeType = (op << 1) | (node->condNodeType & 1); changed = true; };
		if (CKCombiner* comb = node->dyncast<CKCombiner>()) {
			if (combo("##all", op, combiners)) setOp();
			ImGui::SetItemTooltip("How many of the lines below have to be true.");
			ImGui::Unindent(indent);
			for (auto& child : comb->condNodeChildren)
				changed |= editCondition(ui, map, child.get(), depth + 1, goTo);
			ImGui::PopID();
			return changed;
		}
		if (CKComparator* cmp = node->dyncast<CKComparator>()) {
			CKObject* subject = map.logic.subjectOf(cmp);
			const std::string what = map.logic.whatText(ui, cmp);
			ImGui::AlignTextToFramePadding();
			ImGui::Bullet();
			ImGui::TextUnformatted(subject ? nameOfAny(ui, subject).c_str() : "(unknown)");
			ImGui::SameLine(0.0f, 4.0f);
			goButton(subject, goTo);
			const bool freeEvent = canChangeEvent(ui, map.logic, cmp->leftCmpData.get());
			if (freeEvent) {
				ImGui::SameLine(0.0f, 4.0f);
				if (chooseSender(ui, map, cmp->leftCmpData.get(), subject)) {
					ImGui::Unindent(indent);
					ImGui::PopID();
					return true;
				}
			}
			auto* constant = constantOf(cmp->rightCmpData.get());
			auto* yes = constant ? std::get_if<uint8_t>(&constant->value) : nullptr;
			if (yes && (op == 4 || op == 5)) {
				// "released" or "not released"
				int choice = (*yes != 0) == (op == 4) ? 0 : 1;
				nextPart(ImGui::CalcTextSize(what.c_str()).x + 60.0f);
				if (const auto slots = freeEvent ? eventSlots(ui, subject) : std::vector<EventSlot>(); !slots.empty()) {
					// All events of this thing, and their opposites
					const std::string slot = map.logic.sourceOf(cmp->leftCmpData.get())->slot;
					std::vector<std::string> texts;
					int now = -1;
					for (size_t i = 0; i < slots.size(); ++i) {
						if (slots[i].slot == slot) now = (int)texts.size() + choice;
						texts.push_back(slots[i].word);
						texts.push_back("not " + slots[i].word);
					}
					if (combo("##yesno", now, texts)) {
						*yes = (now % 2 == 0) == (op == 4) ? 1 : 0;
						if (slots[now / 2].slot != slot) {
							setEvent(ui, map.logic, cmp->leftCmpData.get(), subject, slots[now / 2].slot);
							map.logic.changed();
						}
						changed = true;
					}
				}
				else if (combo("##yesno", choice, { what, "not " + what })) {
					*yes = (choice == 0) == (op == 4) ? 1 : 0;
					changed = true;
				}
			}
			else {
				nextPart(ImGui::CalcTextSize(what.c_str()).x);
				ImGui::AlignTextToFramePadding();
				ImGui::TextUnformatted(what.c_str());
				nextPart(110.0f);
				if (combo("##compare", op, comparisons)) setOp();
				nextPart(70.0f);
				if (yes) {
					int choice = *yes ? 0 : 1;
					if (combo("##value", choice, { "yes", "no" })) { *yes = choice == 0; changed = true; }
				}
				else if (auto* i = constant ? std::get_if<uint32_t>(&constant->value) : nullptr)
					changed |= numberField("##value", *i);
				else if (auto* f = constant ? std::get_if<float>(&constant->value) : nullptr) {
					ImGui::SetNextItemWidth(90.0f);
					changed |= ImGui::InputFloat("##value", f, 0.0f, 0.0f, "%g");
				}
				else {
					ImGui::AlignTextToFramePadding();
					ImGui::TextUnformatted(map.logic.valueText(ui, cmp).c_str());
				}
			}
		}
		ImGui::Unindent(indent);
		ImGui::PopID();
		return changed;
	}

	// The value of a command, if it means something
	bool editValue(EditorInterface& ui, CKTrigger::Action& act)
	{
		CKObject* target = act.target.bound ? act.target.get() : nullptr;
		if (!target)
			return false;
		const nlohmann::json* js = ui.g_encyclo.getEventJson(target->getClassHierarchy(), act.event);
		std::string label, name = js ? js->value<std::string>("name", "") : "";
		if (js)
			if (auto it = js->find("parameter"); it != js->end())
				label = it->is_string() ? it->get<std::string>() : it->is_object() ? it->value<std::string>("name", "") : "";
		bool changed = false;
		std::string yes, no;
		uint32_t* number = std::get_if<uint32_t>(&act.value);
		uint8_t* flag = std::get_if<uint8_t>(&act.value);
		ImGui::Indent(20.0f);
		if (onOffWords(name, yes, no) && (flag || (number && *number < 2))) {
			int choice = (flag ? *flag != 0 : *number != 0) ? 0 : 1;
			if (combo("##onoff", choice, { yes, no })) {
				if (flag) *flag = choice == 0;
				else *number = choice == 0;
				changed = true;
			}
		}
		else if (number) {
			changed = numberField("##number", *number);
			ImGui::SameLine();
			ImGui::TextUnformatted(label.empty() ? "Number" : label.c_str());
		}
		else if (auto* f = std::get_if<float>(&act.value)) {
			ImGui::SetNextItemWidth(90.0f);
			changed = ImGui::InputFloat("##float", f, 0.0f, 0.0f, "%g");
			ImGui::SameLine();
			ImGui::TextUnformatted(label.empty() ? "Number" : label.c_str());
		}
		else if (flag) {
			// Most commands come with a "no" that means nothing
			if (!label.empty() || *flag) {
				bool on = *flag != 0;
				if (ImGui::Checkbox(label.empty() ? "Yes (meaning unknown)" : label.c_str(), &on)) { *flag = on; changed = true; }
				if (label.empty()) ImGui::SetItemTooltip("The game often gives this command with a yes. If you are not sure, leave it.");
			}
		}
		else if (auto& ref = std::get<3>(act.value); ref.bound) {
			ImGui::SetNextItemWidth(-90.0f);
			changed = EditorUI::actionPickers.object(ui, label.empty() ? "Object" : label.c_str(), ref, target, act.event);
		}
		ImGui::Unindent(20.0f);
		return changed;
	}
}

bool arthuritis::onOffWords(const std::string& name, std::string& yes, std::string& no)
{
	// "Show (1) or hide (0) (probably)", "Lock (1) or free (0) the controls of Moustik"
	const size_t one = name.find(" (1) or "), zero = name.find(" (0)");
	if (one == name.npos || zero == name.npos || one > zero)
		return false;
	std::string rest = name.substr(zero + 4);
	if (const size_t p = rest.find(" (probably)"); p != rest.npos)
		rest.replace(p, 11, "?");
	yes = name.substr(0, one) + rest;
	no = name.substr(one + 8, zero - one - 8) + rest;
	// "Switch on (1) or off (0)"
	if (no == "off" + rest && yes.size() > rest.size() + 2 && name.substr(one - 2, 2) == "on")
		no = name.substr(0, one - 2) + "off" + rest;
	return true;
}

bool arthuritis::ruleChanged(const Logic& logic, CKTrigger* rule)
{
	g_logic = &logic;
	auto it = g_before.find(rule);
	return it != g_before.end() && it->second.rule.get() == rule && !sameRule(it->second, snapshot(rule));
}

void arthuritis::undoRule(EditorInterface& ui, Logic& logic, CKTrigger* rule)
{
	g_logic = &logic;
	auto it = g_before.find(rule);
	if (it == g_before.end() || it->second.rule.get() != rule)
		return;
	const Before& before = it->second;
	rule->actions.resize(before.commands.size());
	for (size_t i = 0; i < before.commands.size(); ++i) {
		auto& act = rule->actions[i];
		auto& old = before.commands[i];
		if (CKObject* target = old.target.get(); !act.target.bound || act.target.get() != target) {
			act.target.ref.anyreset(target);
			act.target.bound = true;
		}
		act.event = old.event;
		putValue(act.value, old.value);
	}
	for (auto& [node, type] : before.nodes)
		if (node.get()) node->condNodeType = type;
	for (auto& [data, value] : before.constants)
		if (auto* constant = constantOf(data.get()))
			putValue(constant->value, value);
	for (auto& event : before.events)
		if (CKComparedData* data = event.data.get())
			if (auto* now = logic.sourceOf(data); now && (now->owner != event.sender.get() || now->slot != event.slot))
				setEvent(ui, logic, data, event.sender.get(), event.slot);
	logic.changed();
}

bool arthuritis::editRule(EditorInterface& ui, MapWindow& map, CKTrigger* rule, CKObject*& goTo)
{
	g_logic = &map.logic;
	remember(rule);
	bool changed = false;
	ImGui::PushID(rule);
	ImGui::SeparatorText("WHEN");
	if (rule->condition.get())
		changed |= editCondition(ui, map, rule->condition.get(), 0, goTo);
	else
		ImGui::TextDisabled("(always)");

	ImGui::SeparatorText("DO");
	int remove = -1;
	// The list of targets looks up the sector of this rule
	if (ui.selectedTrigger.get() != rule)
		ui.selectedTrigger = rule;
	for (int i = 0; i < (int)rule->actions.size(); ++i) {
		auto& act = rule->actions[i];
		ImGui::PushID(i);
		const float buttons = 62.0f, whole = ImGui::GetContentRegionAvail().x - buttons;
		const bool oneLine = whole > 440.0f;
		const float gap = ImGui::GetStyle().ItemSpacing.x;
		ImGui::SetNextItemWidth(oneLine ? whole * 0.5f - gap : whole);
		bool targetChanged = EditorUI::actionPickers.object(ui, "##target", act.target, nullptr, 0);
		changed |= targetChanged;
		if (oneLine) {
			ImGui::SameLine();
			ImGui::SetNextItemWidth(whole * 0.5f);
			changed |= EditorUI::actionPickers.command(ui, act);
		}
		ImGui::SameLine(whole + gap);
		goButton(act.target.bound ? act.target.get() : nullptr, goTo);
		ImGui::SameLine(whole + gap + 34.0f);
		if (ImGui::SmallButton("x")) remove = i;
		ImGui::SetItemTooltip("Removes this command from the rule.");
		if (!oneLine) {
			ImGui::SetNextItemWidth(whole);
			changed |= EditorUI::actionPickers.command(ui, act);
		}
		changed |= editValue(ui, act);
		if (!act.target.bound || !act.target.get() || act.event == 0)
			ImGui::TextDisabled("Not finished: choose something, or remove it before you save.");
		ImGui::Spacing();
		ImGui::PopID();
	}
	if (rule->actions.empty())
		ImGui::TextDisabled("(nothing)");
	if (remove != -1) {
		rule->actions.erase(rule->actions.begin() + remove);
		changed = true;
	}
	if (ImGui::Button("Add command")) {
		rule->actions.emplace_back();
		changed = true;
	}
	ImGui::SetItemTooltip("First choose what it is for, then what it should do.");
	ImGui::PopID();
	return changed;
}
