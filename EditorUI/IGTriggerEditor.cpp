#include "IGTriggerEditor.h"

#include "EditorInterface.h"
#include "EditorWidgets.h"
#include "EnglishNames.h"

#include "KEnvironment.h"
#include "CoreClasses/CKService.h"
#include "CoreClasses/CKLogic.h"

#include <imgui/imgui.h>

namespace
{
	using namespace EditorUI;

	std::string englishOrOriginal(const KEnvironment& kenv, CKObject* obj)
	{
		if (!obj)
			return "(nothing)";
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

	// One line per condition, indented by depth
	void describeCondition(const KEnvironment& kenv, CKConditionNode* node, int depth)
	{
		static const char* combiners[5] = { "ALL of these are true:", "NOT all of these are true:", "AT LEAST ONE of these is true:", "NONE of these is true:", "exactly ONE of these is true:" };
		static const char* comparators[6] = { "is at most", "is less than", "is at least", "is more than", "is", "is not" };
		const std::string indent(depth * 4, ' ');
		if (!node)
			ImGui::Text("%s(nothing)", indent.c_str());
		else if (CKCombiner* comb = node->dyncast<CKCombiner>()) {
			const unsigned int type = comb->condNodeType >> 1;
			ImGui::Text("%s%s", indent.c_str(), type < 5 ? combiners[type] : "(unknown rule)");
			for (auto& child : comb->condNodeChildren)
				describeCondition(kenv, child.get(), depth + 1);
		}
		else if (CKComparator* cmp = node->dyncast<CKComparator>()) {
			const unsigned int type = cmp->condNodeType >> 1;
			ImGui::TextWrapped("%s\"%s\" %s %s", indent.c_str(), operandText(kenv, cmp->leftCmpData.get()).c_str(),
				type < 6 ? comparators[type] : "?", operandText(kenv, cmp->rightCmpData.get()).c_str());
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
			ImGui::TextWrapped("    Send \"%s\"%s to %s%s%s", ui.g_encyclo.getEventName(jsEvent, act.event).c_str(), actionValueText(kenv, act, jsEvent).c_str(),
				type ? type : "", type ? ": " : "", englishOrOriginal(kenv, target).c_str());
		}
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

void EditorUI::IGTriggerEditor(EditorInterface& ui)
{
	auto& kenv = ui.kenv;
	CKSrvTrigger* srvTrigger = kenv.levelObjects.getFirst<CKSrvTrigger>();
	if (!srvTrigger) return;
	ImGui::Columns(2);
	static char searchText[128] = "";
	ImGui::SetNextItemWidth(-1.0f);
	ImGui::InputTextWithHint("##TriggerSearch", "Search by name, e.g. door", searchText, sizeof(searchText));
	ImGui::BeginChild("TriggerTree");
	auto enumDomain = [&ui, &kenv](CKTriggerDomain* domain, const auto& rec) -> void {
		if (searchText[0]) {
			if (!domainHasMatch(kenv, domain, searchText))
				return;
			ImGui::SetNextItemOpen(true);
		}
		bool open = ImGui::TreeNode(domain, "%s", EnglishNames::label(kenv, domain, false).c_str());
		if (open) {
			for (const auto& subdom : domain->subdomains)
				rec(subdom.get(), rec);
			for (const auto& trigger : domain->triggers) {
				if (searchText[0] && !EnglishNames::matches(kenv, trigger.get(), searchText))
					continue;
				bool open = ImGui::TreeNodeEx(trigger.get(), ImGuiTreeNodeFlags_Leaf | (ui.selectedTrigger.get() == trigger.get() ? ImGuiTreeNodeFlags_Selected : 0),
					"%s", EnglishNames::label(kenv, trigger.get(), false).c_str());
				if (ImGui::IsItemClicked())
					ui.selectedTrigger = trigger.get();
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
			if (IGObjectSelectorRef(ui, "##EventObj", act.target)) {
				updateParameter = true;
			}
			ImGui::SameLine();
			if (ImGui::Button("X")) {
				acttodelete = actindex;
			}
			ImGui::SetItemTooltip("Delete");

			ImGui::SetNextItemWidth(-32.0f);
			if (IGEventMessageSelector(ui, "##EventID", act.event, act.target.get())) {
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
				case 3: IGObjectSelectorRef(ui, knownParameterName, std::get<KPostponedRef<CKObject>>(act.value)); break;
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
