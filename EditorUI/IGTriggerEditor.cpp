#include "IGTriggerEditor.h"

#include "EditorInterface.h"
#include "EditorWidgets.h"
#include "EnglishNames.h"

#include "KEnvironment.h"
#include "CoreClasses/CKService.h"
#include "CoreClasses/CKLogic.h"
#include "CoreClasses/CKHook.h"
#include "CoreClasses/CKGroup.h"

#include <imgui/imgui.h>

#include <algorithm>
#include <cstring>
#include <unordered_set>

EditorUI::ActionPickers EditorUI::actionPickers;

namespace
{
	using namespace EditorUI;

	std::string englishOrOriginal(const KEnvironment& kenv, CKObject* obj)
	{
		if (!obj)
			return "(nothing)";
		if (EnglishNames::shortNames)
			if (const std::string& name = EnglishNames::shortNames(obj); !name.empty())
				return name;
		const std::string& english = EnglishNames::translate(kenv, kenv.getObjectName(obj));
		if (!english.empty())
			return english;
		return EnglishNames::withoutPath(kenv.getObjectName(obj));
	}

	// The value of a constant in a condition, or nullptr if it is an event or an object property
	CKComparedData::CmpDataConstant* getConstant(CKComparedData* data)
	{
		return data ? std::get_if<CKComparedData::CmpDataConstant>(&data->cmpdatValue) : nullptr;
	}

	// Side of a comparison as readable text. Constants show their real value, as their name could be outdated
	std::string operandText(const KEnvironment& kenv, CKComparedData* data)
	{
		if (auto* constant = getConstant(data); constant && data->getDataType() == 1) {
			if (auto* b = std::get_if<uint8_t>(&constant->value))
				return *b ? "True" : "False";
			if (auto* i = std::get_if<uint32_t>(&constant->value))
				return std::to_string((int32_t)*i);
			if (auto* f = std::get_if<float>(&constant->value)) {
				char buf[32];
				snprintf(buf, sizeof(buf), "%g", *f);
				return buf;
			}
		}
		return englishOrOriginal(kenv, data);
	}

	// Edits a constant and keeps its name the same as its value. Returns false if this side cannot be edited
	bool constantEditor(KEnvironment& kenv, CKComparedData* data)
	{
		auto* constant = getConstant(data);
		if (!constant || data->getDataType() != 1 || constant->value.index() == 3)
			return false;
		bool modified = false;
		std::string newName;
		ImGui::PushID(data);
		ImGui::SetNextItemWidth(120.0f);
		if (auto* b = std::get_if<uint8_t>(&constant->value)) {
			int choice = *b ? 0 : 1;
			if (ImGui::Combo("##constant", &choice, "True\0False\0")) {
				*b = choice == 0 ? 1 : 0;
				modified = true;
			}
			newName = *b ? "Vrai" : "Faux";
		}
		else if (auto* i = std::get_if<uint32_t>(&constant->value)) {
			modified = ImGui::InputInt("##constant", (int*)i);
			newName = operandText(kenv, data);
		}
		else if (auto* f = std::get_if<float>(&constant->value)) {
			modified = ImGui::InputFloat("##constant", f);
			newName = operandText(kenv, data);
		}
		if (modified) {
			const std::string oldName = kenv.getObjectName(data);
			const size_t path = oldName.find(" (/");
			kenv.setObjectName(data, newName + (path != oldName.npos ? oldName.substr(path) : ""));
		}
		ImGui::PopID();
		return true;
	}

	const char* const g_comparators[6] = { "is at most", "is less than", "is at least", "is more than", "is", "is not" };

	// One line per condition, indented by depth
	void describeCondition(const KEnvironment& kenv, CKConditionNode* node, int depth)
	{
		static const char* combiners[5] = { "ALL of these are true:", "NOT all of these are true:", "AT LEAST ONE of these is true:", "NONE of these is true:", "exactly ONE of these is true:" };
		const std::string indent(depth * 4, ' ');
		if (!node)
			ImGui::Text("%s(nothing)", indent.c_str());
		else if (CKCombiner* comb = node->dyncast<CKCombiner>()) {
			const unsigned int type = comb->condNodeType >> 1;
			ImGui::Text("%s%s", indent.c_str(), type < 5 ? combiners[type] : "(unknown trigger)");
			for (auto& child : comb->condNodeChildren)
				describeCondition(kenv, child.get(), depth + 1);
		}
		else if (CKComparator* cmp = node->dyncast<CKComparator>()) {
			const unsigned int type = cmp->condNodeType >> 1;
			ImGui::TextWrapped("%s\"%s\" %s %s", indent.c_str(), operandText(kenv, cmp->leftCmpData.get()).c_str(),
				type < 6 ? g_comparators[type] : "?", operandText(kenv, cmp->rightCmpData.get()).c_str());
		}
	}

	// Value sent with an action, or empty if it says nothing
	std::string actionValueText(const KEnvironment& kenv, CKTrigger::Action& act, const nlohmann::json* jsEvent)
	{
		if (auto* b = std::get_if<uint8_t>(&act.value))
			return (*b || (jsEvent && jsEvent->contains("parameter"))) ? " " + std::to_string(*b) : "";
		if (auto* i = std::get_if<uint32_t>(&act.value))
			return " " + std::to_string((int32_t)*i);
		if (auto* f = std::get_if<float>(&act.value)) {
			char buf[32];
			snprintf(buf, sizeof(buf), " %g", *f);
			return buf;
		}
		auto& ref = std::get<KPostponedRef<CKObject>>(act.value);
		return (ref.bound && ref.get()) ? " (" + englishOrOriginal(kenv, ref.get()) + ")" : "";
	}

	void describeTrigger(EditorInterface& ui, CKTrigger* trigger)
	{
		auto& kenv = ui.kenv;
		ImGui::TextColored(ImVec4(0.6f, 1.0f, 0.6f, 1.0f), "WHEN");
		if (trigger->condition)
			describeCondition(kenv, trigger->condition.get(), 1);
		else
			ImGui::TextUnformatted("    (no condition)");
		ImGui::TextColored(ImVec4(0.6f, 1.0f, 0.6f, 1.0f), "DO");
		if (trigger->actions.empty())
			ImGui::TextUnformatted("    (nothing)");
		for (auto& act : trigger->actions) {
			CKObject* target = act.target.bound ? act.target.get() : nullptr;
			const nlohmann::json* jsEvent = target ? ui.g_encyclo.getEventJson(target->getClassHierarchy(), act.event) : nullptr;
			const char* type = EnglishNames::typeName(kenv, target);
			if (target && (target->isSubclassOf<CKHook>() || target->isSubclassOf<CKGroup>())) {
				ImGui::PushID(&act);
				if (ImGui::SmallButton(">")) {
					if (target->isSubclassOf<CKHook>())
						ui.goToHook(target->cast<CKHook>());
					else
						ui.goToGroup(target->cast<CKGroup>());
				}
				ImGui::SetItemTooltip("Show it in the Hooks window");
				ImGui::PopID();
				ImGui::SameLine(0.0f, 0.0f);
			}
			ImGui::TextWrapped("    Send \"%s\"%s to %s%s%s", ui.g_encyclo.getEventName(jsEvent, act.event).c_str(), actionValueText(kenv, act, jsEvent).c_str(),
				type ? type : "", type ? ": " : "", englishOrOriginal(kenv, target).c_str());
		}
	}

	std::string actionText(EditorInterface& ui, CKTrigger::Action& act, CKObject* target)
	{
		const nlohmann::json* jsEvent = ui.g_encyclo.getEventJson(target->getClassHierarchy(), act.event);
		return ui.g_encyclo.getEventName(jsEvent, act.event) + actionValueText(ui.kenv, act, jsEvent);
	}

	// Finds the events that an object can send
	struct EventCollector : MemberListener {
		std::unordered_set<const CKComparedData*> events;
		void reflect(uint8_t& ref, const char* name) override {}
		void reflect(uint16_t& ref, const char* name) override {}
		void reflect(uint32_t& ref, const char* name) override {}
		void reflect(float& ref, const char* name) override {}
		void reflectAnyRef(kanyobjref& ref, int clfid, const char* name) override {}
		void reflect(Vector3& ref, const char* name) override {}
		void reflect(MarkerIndex& ref, const char* name) override {}
		void reflect(std::string& ref, const char* name) override {}
		void reflect(EventNode& ref, const char* name, CKObject* user) override {
			for (auto& data : ref.enx2.datas)
				if (data.get())
					events.insert(data.get());
		}
	};

	std::unordered_set<const CKComparedData*> findEvents(KEnvironment& kenv, CKObject* obj)
	{
		EventCollector collector;
		if (CKHook* hook = obj->dyncast<CKHook>())
			hook->virtualReflectMembers(collector, &kenv);
		else if (CKGroup* group = obj->dyncast<CKGroup>())
			group->virtualReflectMembers(collector, &kenv);
		// Types that are not decoded yet: look for the ids of events in the raw data
		auto raw = obj->getUndecodedData();
		auto& all = kenv.levelObjects.getClassType<CKComparedData>().objects;
		for (size_t i = 0; i + 4 <= raw.size(); ++i) {
			uint32_t id;
			memcpy(&id, raw.data() + i, 4);
			if ((id & 0x1FFFF) == (uint32_t)CKComparedData::FULL_ID && (id >> 17) < all.size())
				collector.events.insert(all[id >> 17]->cast<CKComparedData>());
		}
		return std::move(collector.events);
	}

	// "Name of the object :: what happened" -> "what happened"
	std::string withoutOwner(const std::string& text)
	{
		const size_t sep = text.find(" :: ");
		return sep != text.npos ? text.substr(sep + 4) : text;
	}

	void collectReactions(const KEnvironment& kenv, CKConditionNode* node, CKObject* obj, const std::unordered_set<const CKComparedData*>& events, std::string& text)
	{
		if (!node)
			return;
		if (CKCombiner* comb = node->dyncast<CKCombiner>()) {
			for (auto& child : comb->condNodeChildren)
				collectReactions(kenv, child.get(), obj, events, text);
		}
		else if (CKComparator* cmp = node->dyncast<CKComparator>()) {
			auto isAbout = [&](CKComparedData* data) {
				if (!data)
					return false;
				if (auto* prop = std::get_if<CKComparedData::CmpDataObjectProperty>(&data->cmpdatValue))
					return prop->cmpdatT0Ref.get() == obj;
				return std::holds_alternative<CKComparedData::CmpDataEventNode>(data->cmpdatValue) && events.count(data) != 0;
			};
			CKComparedData* left = cmp->leftCmpData.get();
			CKComparedData* right = cmp->rightCmpData.get();
			if (isAbout(left) || isAbout(right)) {
				const unsigned int type = cmp->condNodeType >> 1;
				if (!text.empty())
					text += ", ";
				text += "\"" + withoutOwner(operandText(kenv, left)) + "\" " + (type < 6 ? g_comparators[type] : "?") + " " + withoutOwner(operandText(kenv, right));
			}
		}
	}

	bool findTriggerPath(CKTriggerDomain* domain, CKTrigger* trigger, std::vector<CKTriggerDomain*>& path)
	{
		path.push_back(domain);
		for (const auto& trig : domain->triggers)
			if (trig.get() == trigger)
				return true;
		for (const auto& subdom : domain->subdomains)
			if (findTriggerPath(subdom.get(), trigger, path))
				return true;
		path.pop_back();
		return false;
	}

	bool domainHasMatch(const KEnvironment& kenv, CKTriggerDomain* domain, const char* searchText)
	{
		for (const auto& trigger : domain->triggers)
			if (EnglishNames::matches(kenv, trigger.get(), searchText))
				return true;
		for (const auto& subdom : domain->subdomains)
			if (domainHasMatch(kenv, subdom.get(), searchText))
				return true;
		return false;
	}
}

EditorUI::ObjectLogic EditorUI::getObjectLogic(KEnvironment& kenv, CKObject* obj)
{
	ObjectLogic logic;
	const auto events = findEvents(kenv, obj);
	for (CKObject* trigObj : kenv.levelObjects.getClassType<CKTrigger>().objects) {
		CKTrigger* trigger = trigObj->cast<CKTrigger>();
		for (auto& act : trigger->actions)
			if (act.target.bound && act.target.get() == obj)
				logic.commands.push_back({ trigger, &act });
		std::string text;
		collectReactions(kenv, trigger->condition.get(), obj, events, text);
		if (!text.empty())
			logic.reactions.push_back({ trigger, std::move(text) });
	}
	return logic;
}

CKGroup* EditorUI::getParentGroup(KEnvironment& kenv, CKObject* hookOrGroup)
{
	if (CKGroup* group = hookOrGroup->dyncast<CKGroup>())
		return group->parentGroup.get();
	for (auto& cl : kenv.levelObjects.categories[CKGroup::CATEGORY].type)
		for (CKObject* obj : cl.objects)
			if (CKGroup* group = obj->dyncast<CKGroup>())
				for (CKHook* hook = group->childHook.get(); hook; hook = hook->next.get())
					if (hook == hookOrGroup)
						return group;
	return nullptr;
}

void EditorUI::IGObjectLogic(EditorInterface& ui, CKObject* obj)
{
	auto& kenv = ui.kenv;
	if (!kenv.hasClass<CKSrvTrigger>() || !ImGui::CollapsingHeader("In plain words", ImGuiTreeNodeFlags_DefaultOpen))
		return;
	ImGui::PushID("ObjectLogic");
	const ImVec4 green(0.6f, 1.0f, 0.6f, 1.0f);
	const ObjectLogic logic = getObjectLogic(kenv, obj);

	// Line that opens to show the whole trigger
	auto triggerLine = [&](const void* id, CKTrigger* trigger, const std::string& text) {
		const std::string name = englishOrOriginal(kenv, trigger);
		const bool open = ImGui::TreeNodeEx(id, ImGuiTreeNodeFlags_SpanAvailWidth, "%s   (%s)", text.c_str(), name.c_str());
		ImGui::SetItemTooltip("%s\nTrigger: %s", text.c_str(), name.c_str());
		if (open) {
			ImGui::TextWrapped("Trigger: %s", name.c_str());
			if (ImGui::SmallButton("Open this trigger"))
				ui.goToTrigger(trigger);
			describeTrigger(ui, trigger);
			ImGui::TreePop();
		}
	};

	if (!logic.commands.empty()) {
		ImGui::TextColored(green, "TRIGGERS TELL IT TO (%i)", (int)logic.commands.size());
		for (auto& [trigger, action] : logic.commands)
			triggerLine(action, trigger, actionText(ui, *action, obj));
	}
	if (!logic.reactions.empty()) {
		ImGui::TextColored(green, "TRIGGERS WAIT FOR (%i)", (int)logic.reactions.size());
		for (auto& [trigger, text] : logic.reactions)
			triggerLine(trigger, trigger, text);
	}
	if (logic.commands.empty() && logic.reactions.empty())
		ImGui::TextWrapped("No trigger uses it directly.");

	if (CKGroup* group = getParentGroup(kenv, obj)) {
		ImGui::TextColored(green, "PART OF GROUP");
		if (ImGui::SmallButton(EnglishNames::label(kenv, group).c_str()))
			ui.goToGroup(group);
		const ObjectLogic groupLogic = getObjectLogic(kenv, group);
		if (const size_t uses = groupLogic.commands.size() + groupLogic.reactions.size())
			ImGui::TextWrapped("Triggers use this group %i times. Click it to see how.", (int)uses);
	}
	ImGui::PopID();
	ImGui::Separator();
}

void EditorUI::IGTriggerEditor(EditorInterface& ui)
{
	auto& kenv = ui.kenv;
	CKSrvTrigger* srvTrigger = kenv.levelObjects.getFirst<CKSrvTrigger>();
	if (!srvTrigger) return;
	ImGui::Columns(2);
	static char searchText[128] = "";
	ImGui::SetNextItemWidth(-1.0f);
	ImGui::InputTextWithHint("##TriggerSearch", "Search by name, e.g. door", searchText, sizeof(searchText));
	if (ui.jumpToTrigger)
		searchText[0] = 0;
	ui.jumpToTrigger = false;
	ImGui::BeginChild("TriggerTree");

	// Open the tree at a trigger that was selected elsewhere
	static CKTrigger* lastShown = nullptr; // only compared
	CKTrigger* reveal = nullptr;
	std::vector<CKTriggerDomain*> revealPath;
	if (searchText[0])
		lastShown = nullptr;
	else if (ui.selectedTrigger.get() != lastShown) {
		reveal = ui.selectedTrigger.get();
		if (reveal)
			findTriggerPath(srvTrigger->rootDomain.get(), reveal, revealPath);
	}
	auto enumDomain = [&ui, &kenv, reveal, &revealPath](CKTriggerDomain* domain, const auto& rec) -> void {
		if (searchText[0]) {
			if (!domainHasMatch(kenv, domain, searchText))
				return;
			ImGui::SetNextItemOpen(true);
		}
		else if (std::find(revealPath.begin(), revealPath.end(), domain) != revealPath.end())
			ImGui::SetNextItemOpen(true);
		bool open = ImGui::TreeNode(domain, "%s", EnglishNames::label(kenv, domain, false).c_str());
		if (open) {
			for (const auto& subdom : domain->subdomains)
				rec(subdom.get(), rec);
			for (const auto& trigger : domain->triggers) {
				if (searchText[0] && !EnglishNames::matches(kenv, trigger.get(), searchText))
					continue;
				bool open = ImGui::TreeNodeEx(trigger.get(), ImGuiTreeNodeFlags_Leaf | (ui.selectedTrigger.get() == trigger.get() ? ImGuiTreeNodeFlags_Selected : 0),
					"%s", EnglishNames::label(kenv, trigger.get(), false).c_str());
				if (ImGui::IsItemClicked()) {
					ui.selectedTrigger = trigger.get();
					ui.picked = trigger.get();
				}
				if (reveal == trigger.get())
					ImGui::SetScrollHereY();
				if (open)
					ImGui::TreePop();
			}
			if (ImGui::SmallButton("Add")) {
				domain->triggers.emplace_back(kenv.createAndInitObject<CKTrigger>());
			}
			ImGui::TreePop();
		}
		};
	if (searchText[0] && !domainHasMatch(kenv, srvTrigger->rootDomain.get(), searchText))
		ImGui::TextDisabled("Nothing found");
	enumDomain(srvTrigger->rootDomain.get(), enumDomain);
	if (!searchText[0])
		lastShown = ui.selectedTrigger.get();
	ImGui::EndChild();
	ImGui::NextColumn();
	ImGui::BeginChild("TriggerView");
	if (ui.selectedTrigger) {
		static const char* combinerNames[5] = {
			"All (and)",
			"Not all (nand)",
			"At least one (ori)",
			"None (nori)",
			"Only one (xor)"
		};
		static const char* comparatorNames[6] = {
			"<=  Less than or equal",
			"<   Less than",
			">=  Greater than or equal",
			">   Greater than",
			"==  Equal",
			"!=  Different"
		};

		IGObjectNameInput("Name", ui.selectedTrigger.get(), kenv);
		if (ImGui::CollapsingHeader("In plain words", ImGuiTreeNodeFlags_DefaultOpen))
			describeTrigger(ui, ui.selectedTrigger.get());
		static ImDrawListSplitter splitter;
		splitter.Split(ImGui::GetWindowDrawList(), 3);
		splitter.SetCurrentChannel(ImGui::GetWindowDrawList(), 2);

		auto trimPath = [](const char* name) -> std::string {
			std::string str = name;
			size_t pathIndex = str.find("(/Domaine racine");
			if (pathIndex != str.npos) str.resize(pathIndex);
			return str;
			};
		auto addButton = [&ui, &kenv]() -> CKConditionNode* {
			if (ImGui::Button("Add")) {
				ImGui::OpenPopup("AddCondNodeMenu");
			}
			if (ImGui::BeginDragDropTarget()) {
				if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("EventNodeX2")) {
					auto& [eventNode, name] = *(const EventNodePayload*)payload->Data;
					CKComparator* cmp = kenv.createAndInitObject<CKComparator>();
					cmp->condNodeType = 8; // equal
					kenv.setObjectName(cmp, comparatorNames[4]);

					cmp->leftCmpData = kenv.createAndInitObject<CKComparedData>();
					cmp->leftCmpData->cmpdatType = 2 << 2;
					auto& cden = cmp->leftCmpData->cmpdatValue.emplace<CKComparedData::CmpDataEventNode>();
					cden.cmpdatT2Trigger = ui.selectedTrigger.get();
					kenv.setObjectName(cmp->leftCmpData.get(), name);

					cmp->rightCmpData = kenv.createAndInitObject<CKComparedData>();
					cmp->rightCmpData->cmpdatType = 1 << 2;
					auto& cdc = cmp->rightCmpData->cmpdatValue.emplace<CKComparedData::CmpDataConstant>();
					cdc.value.emplace<uint8_t>(1);
					kenv.setObjectName(cmp->rightCmpData.get(), "True");

					eventNode->datas.emplace_back(cmp->leftCmpData.get());

					ImGui::EndDragDropTarget();
					return cmp;
				}
				ImGui::EndDragDropTarget();
			}
			if (ImGui::BeginPopup("AddCondNodeMenu")) {
				int addComparator = -1, addCombiner = -1;
				for (int i = 0; i < (int)std::size(comparatorNames); ++i) {
					if (ImGui::Selectable(comparatorNames[i])) {
						addComparator = i;
					}
				}
				ImGui::Separator();
				for (int i = 0; i < (int)std::size(combinerNames); ++i) {
					if (ImGui::Selectable(combinerNames[i])) {
						addCombiner = i;
					}
				}
				ImGui::EndPopup();
				if (addComparator != -1) {
					CKComparator* cmp = kenv.createAndInitObject<CKComparator>();
					cmp->condNodeType = addComparator << 1;
					kenv.setObjectName(cmp, comparatorNames[addComparator]);
					return cmp;
				}
				else if (addCombiner != -1) {
					CKCombiner* comb = kenv.createAndInitObject<CKCombiner>();
					comb->condNodeType = addCombiner << 1;
					kenv.setObjectName(comb, combinerNames[addCombiner]);
					return comb;
				}
			}
			return nullptr;
			};
		auto walkCondNode = [&kenv, trimPath, addButton](CKConditionNode* node, auto rec) -> void {
			const char* name = "?";
			uint32_t boxColor = 0;
			int boxChannel = 2;
			if (CKCombiner* c = node->dyncast<CKCombiner>()) {
				name = combinerNames[c->condNodeType >> 1];
				boxColor = 0x40FF4020;
				boxChannel = 0;
			}
			else if (CKComparator* c = node->dyncast<CKComparator>()) {
				name = comparatorNames[c->condNodeType >> 1];
				boxColor = 0xFF008000;
				boxChannel = 1;
			}
			const ImVec2 boxStart = ImGui::GetCursorScreenPos();
			if (ImGui::TreeNodeEx(node, ImGuiTreeNodeFlags_DefaultOpen, "%s", name)) { //trimPath(kenv.getObjectName(node)).c_str()
				if (CKCombiner* comb = node->dyncast<CKCombiner>()) {
					for (auto& child : comb->condNodeChildren)
						rec(child.get(), rec);
					if (CKConditionNode* added = addButton())
						comb->condNodeChildren.emplace_back(added);
				}
				else if (CKComparator* cmp = node->dyncast<CKComparator>()) {
					auto operand = [&](CKComparedData* data) {
						ImGui::Bullet();
						if (!constantEditor(kenv, data))
							ImGui::TextUnformatted(trimPath(kenv.getObjectName(data)).c_str());
						};
					operand(cmp->leftCmpData.get());
					// How both sides are compared. The lowest bit has another, unknown meaning
					int comparison = cmp->condNodeType >> 1;
					ImGui::Bullet();
					ImGui::SetNextItemWidth(220.0f);
					if (ImGui::Combo("##comparison", &comparison, comparatorNames, (int)std::size(comparatorNames)))
						cmp->condNodeType = (comparison << 1) | (cmp->condNodeType & 1);
					operand(cmp->rightCmpData.get());
				}
				ImGui::TreePop();
			}
			const ImVec2 boxEnd = ImVec2(ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x, ImGui::GetCursorScreenPos().y - 2.0f);
			splitter.SetCurrentChannel(ImGui::GetWindowDrawList(), boxChannel);
			ImGui::GetWindowDrawList()->AddRectFilled(boxStart, boxEnd, boxColor, 4.0f);
			splitter.SetCurrentChannel(ImGui::GetWindowDrawList(), 2);
			};
		auto removeCondNode = [&kenv](CKConditionNode* node, const auto& rec) -> void {
			if (CKCombiner* comb = node->dyncast<CKCombiner>()) {
				for (auto& ref : comb->condNodeChildren) {
					CKConditionNode* sub = ref.get();
					ref = nullptr;
					rec(sub, rec);
				}
			}
			else if (CKComparator* cmp = node->dyncast<CKComparator>()) {
				CKComparedData* left = cmp->leftCmpData.get();
				CKComparedData* right = cmp->rightCmpData.get();
				cmp->leftCmpData = nullptr;
				cmp->rightCmpData = nullptr;
				kenv.removeObject(left);
				kenv.removeObject(right);
			}
			kenv.removeObject(node);
			};
		if (ImGui::Button("Clear condition")) {
			if (CKConditionNode* cnd = ui.selectedTrigger->condition.get()) {
				ui.selectedTrigger->condition = nullptr;
				removeCondNode(cnd, removeCondNode);
			}
		}
		if (ui.selectedTrigger->condition) {
			walkCondNode(ui.selectedTrigger->condition.get(), walkCondNode);
		}
		else {
			if (CKConditionNode* added = addButton()) {
				ui.selectedTrigger->condition = added;
			}
		}
		splitter.Merge(ImGui::GetWindowDrawList());

		int acttodelete = -1;
		for (size_t actindex = 0; actindex < ui.selectedTrigger->actions.size(); actindex++) {
			auto& act = ui.selectedTrigger->actions[actindex];
			ImGui::Spacing();
			ImGui::Separator();
			ImGui::Spacing();
			ImGui::PushID(&act);

			bool updateParameter = false;
			
			ImGui::SetNextItemWidth(-32.0f);
			if (actionPickers.object && act.target.bound ? actionPickers.object(ui, "##EventObj", act.target, nullptr, 0) : IGObjectSelectorRef(ui, "##EventObj", act.target)) {
				updateParameter = true;
			}
			ImGui::SameLine();
			if (ImGui::Button("X")) {
				acttodelete = actindex;
			}
			ImGui::SetItemTooltip("Delete");

			ImGui::SetNextItemWidth(-32.0f);
			if (actionPickers.command ? actionPickers.command(ui, act) : IGEventMessageSelector(ui, "##EventID", act.event, act.target.get())) {
				updateParameter = true;
			}

			static const char* typeNames[4] = { "bool", "int", "float", "ref" };

			const char* knownParameterName = "Parameter";
			std::string eventKnownDataTypeName;
			int eventKnownDataTypeIndex = -1;

			if (act.target.bound && act.target.get()) {
				auto* jsEvent = ui.g_encyclo.getEventJson(act.target->getClassHierarchy(), act.event);
				if (jsEvent) {
					if (auto itParameter = jsEvent->find("parameter"); itParameter != jsEvent->end()) {
						if (itParameter->is_string()) {
							knownParameterName = itParameter->get_ref<const std::string&>().c_str();
						}
						else if (itParameter->is_object()) {
							if (auto itName = itParameter->find("name"); itName != itParameter->end()) {
								knownParameterName = itName->get_ref<const std::string&>().c_str();
							}
						}
					}

					eventKnownDataTypeName = jsEvent->value<std::string>("dataType", {});
					if (auto itName = std::ranges::find(typeNames, eventKnownDataTypeName); itName != std::end(typeNames)) {
						eventKnownDataTypeIndex = int(itName - std::begin(typeNames));
					}
				}
			}

			bool showParameter = eventKnownDataTypeName != "none";
			bool showDatatypeCombobox = eventKnownDataTypeIndex == -1;

			if (updateParameter) {
				if (!showParameter) {
					act.value.emplace<0>(0);
				}
				else if (eventKnownDataTypeIndex != -1) {
					changeVariantType(act.value, eventKnownDataTypeIndex);
				}
			}

			if (showParameter) {
				if (showDatatypeCombobox) {
					int valType = (int)act.value.index();
					ImGui::SetNextItemWidth(64.0f);
					if (ImGui::Combo("##ValueType", &valType, typeNames, 4))
						changeVariantType(act.value, (size_t)valType);
					ImGui::SameLine();
				}

				ImGui::SetNextItemWidth(-32.0f - 80.0f);
				switch (act.value.index()) {
				case 0: {
					bool b = std::get<uint8_t>(act.value) != 0;
					if (ImGui::Checkbox(knownParameterName, &b))
						act.value = b ? uint8_t(1) : uint8_t(0);
					break;
				}
				case 1: ImGui::InputScalar(knownParameterName, ImGuiDataType_U32, &std::get<uint32_t>(act.value)); break;
				case 2: ImGui::InputScalar(knownParameterName, ImGuiDataType_Float, &std::get<float>(act.value)); break;
				case 3: {
					auto& ref = std::get<KPostponedRef<CKObject>>(act.value);
					if (actionPickers.object && ref.bound && act.target.bound && act.target.get())
						actionPickers.object(ui, knownParameterName, ref, act.target.get(), act.event);
					else
						IGObjectSelectorRef(ui, knownParameterName, ref);
					break;
				}
				}
			}
			ImGui::PopID();
		}
		if (acttodelete != -1)
			ui.selectedTrigger->actions.erase(ui.selectedTrigger->actions.begin() + acttodelete);
		if (ImGui::Button("New action")) {
			ui.selectedTrigger->actions.emplace_back();
		}
	}
	ImGui::EndChild();
	ImGui::Columns();
}
