#include "IGHookEditor.h"

#include "EditorInterface.h"
#include "EditorWidgets.h"
#include "ImGuiMemberListener.h"
#include "PropFlagsEditor.h"
#include "EnglishNames.h"
#include "IGTriggerEditor.h"

#include "KEnvironment.h"
#include "CoreClasses/CKHook.h"
#include "CoreClasses/CKGroup.h"
#include "CoreClasses/CKDictionary.h"
#include "CoreClasses/CKNode.h"
#include "CoreClasses/CKLogic.h"

#include "Duplicator.h"
#include "GuiUtils.h"

#include <imgui/imgui.h>

#include <algorithm>
#include <vector>

namespace
{
	// Hook or group that the tree must open and scroll to, and the groups above it
	CKObject* g_reveal = nullptr;
	std::vector<CKGroup*> g_revealParents;

	void IGEnumGroup(EditorUI::EditorInterface& ui, CKGroup* group)
	{
		using namespace EditorUI;
		auto& kenv = ui.kenv;

		if (!group)
			return;
		if (g_reveal && std::find(g_revealParents.begin(), g_revealParents.end(), group) != g_revealParents.end())
			ImGui::SetNextItemOpen(true);
		bool gopen = ImGui::TreeNodeEx(group, (ui.selectedGroup == group && ui.viewGroupInsteadOfHook) ? ImGuiTreeNodeFlags_Selected : 0, "%s", EnglishNames::label(kenv, group).c_str());
		if (g_reveal == group)
			ImGui::SetScrollHereY();
		IGObjectDragDropSource(ui, group);
		if (ImGui::IsItemClicked()) {
			ui.selectedGroup = group;
			ui.picked = group;
			ui.viewGroupInsteadOfHook = true;
		}
		if (gopen) {
			IGEnumGroup(ui, group->childGroup.get());
			for (CKHook* hook = group->childHook.get(); hook; hook = hook->next.get()) {
				bool b = ImGui::TreeNodeEx(hook, ImGuiTreeNodeFlags_Leaf | ((ui.selectedHook == hook && !ui.viewGroupInsteadOfHook) ? ImGuiTreeNodeFlags_Selected : 0), "%s", EnglishNames::label(kenv, hook).c_str());
				if (g_reveal == hook)
					ImGui::SetScrollHereY();
				IGObjectDragDropSource(ui, hook);
				if (ImGui::IsItemClicked()) {
					ui.selectedHook = hook;
					ui.picked = hook;
					ui.viewGroupInsteadOfHook = false;
				}
				if (b)
					ImGui::TreePop();
			}
			ImGui::TreePop();
		}
		IGEnumGroup(ui, group->nextGroup.get());
	}

	// Flat list of all hooks and groups that match the search text
	void IGFoundHooks(EditorUI::EditorInterface& ui, const char* searchText)
	{
		using namespace EditorUI;
		auto& kenv = ui.kenv;
		int numFound = 0;
		for (int cat : { CKHook::CATEGORY, CKGroup::CATEGORY }) {
			for (auto& cl : kenv.levelObjects.categories[cat].type) {
				for (CKObject* obj : cl.objects) {
					if (!EnglishNames::matches(kenv, obj, searchText))
						continue;
					++numFound;
					const bool isGroup = cat == CKGroup::CATEGORY;
					const bool selected = ui.viewGroupInsteadOfHook == isGroup && (isGroup ? (CKObject*)ui.selectedGroup.get() : (CKObject*)ui.selectedHook.get()) == obj;
					ImGui::PushID(obj);
					if (ImGui::Selectable(EnglishNames::label(kenv, obj).c_str(), selected)) {
						if (isGroup)
							ui.selectedGroup = obj->cast<CKGroup>();
						else
							ui.selectedHook = obj->cast<CKHook>();
						ui.viewGroupInsteadOfHook = isGroup;
						ui.picked = obj;
					}
					IGObjectDragDropSource(ui, obj);
					ImGui::PopID();
				}
			}
		}
		if (numFound == 0)
			ImGui::TextDisabled("Nothing found");
	}
}

void EditorUI::IGHookEditor(EditorInterface& ui)
{
	using namespace GuiUtils;
	auto& kenv = ui.kenv;

	ImGui::Columns(2);
	static char searchText[128] = "";
	ImGui::SetNextItemWidth(-1.0f);
	ImGui::InputTextWithHint("##HookSearch", "Search by name or type, e.g. door", searchText, sizeof(searchText));
	if (ui.jumpToHook)
		searchText[0] = 0;
	ui.jumpToHook = false;
	ImGui::BeginChild("HookTree");
	static CKObject* lastShown = nullptr; // only compared
	auto selection = [&ui]() { return ui.viewGroupInsteadOfHook ? (CKObject*)ui.selectedGroup.get() : (CKObject*)ui.selectedHook.get(); };
	if (searchText[0]) {
		lastShown = nullptr;
		IGFoundHooks(ui, searchText);
	}
	else {
		// Open the tree at an object that was selected elsewhere
		if (selection() != lastShown) {
			g_reveal = selection();
			g_revealParents.clear();
			if (g_reveal)
				for (CKGroup* group = getParentGroup(kenv, g_reveal); group; group = group->parentGroup.get())
					g_revealParents.push_back(group);
		}
		IGEnumGroup(ui, kenv.levelObjects.getFirst<CKGroupRoot>());
		g_reveal = nullptr;
		lastShown = selection();
	}
	ImGui::EndChild();
	ImGui::NextColumn();
	ImGui::BeginChild("HookInfo");
	CKHook* selectedHook = ui.selectedHook.get();
	CKGroup* selectedGroup = ui.selectedGroup.get();
	if (selectedHook && !ui.viewGroupInsteadOfHook) {
		if (const char* type = EnglishNames::typeName(kenv, selectedHook))
			ImGui::TextColored(ImVec4(0.6f, 1.0f, 0.6f, 1.0f), "%s", type);
		if (const std::string& english = EnglishNames::translate(kenv, kenv.getObjectName(selectedHook)); !english.empty())
			ImGui::TextWrapped("%s", english.c_str());
		ImGui::Text("%p %s", selectedHook, selectedHook->getClassName());
		IGObjectDragDropSource(ui, selectedHook);
		ImGui::Separator();
		IGObjectLogic(ui, selectedHook);
		IGObjectNameInput("Name", selectedHook, kenv);
		ImGui::InputScalar("Hook flags", ImGuiDataType_U32, &selectedHook->unk1, nullptr, nullptr, "%08X", ImGuiInputTextFlags_CharsHexadecimal);
		if (selectedHook->life) {
			// NOTE: Currently modifying life sector is dangerous
			// (e.g. makes PostRef decoding fail since it relies on the
			// life sectors)
			ImGui::LabelText("Life value", "%08X", selectedHook->life->unk1);
			int lifeSector = selectedHook->life->unk1 >> 2;
			int lifeFlags = selectedHook->life->unk1 & 3;
			bool lifeChanged = false;
			lifeChanged |= ImGui::InputInt("Life sector", &lifeSector);
			lifeChanged |= ImGui::InputInt("Life flags", &lifeFlags);
			if (lifeChanged) {
				selectedHook->life->unk1 = (lifeFlags & 3) | (lifeSector << 2);
			}
		}
		if (auto* node = selectedHook->node.get()) {
			ImGui::BeginGroup();
			ImGui::AlignTextToFramePadding();
			ImGui::SetNextItemWidth(ImGui::CalcItemWidth() - 2 * ImGui::GetStyle().ItemInnerSpacing.x - ImGui::GetFrameHeight());
			ImGui::LabelText("##Node", "%s %s (%p)", node->getClassName(), kenv.getObjectName(node), node);
			ImGui::SameLine();
			if (ImGui::ArrowButton("GoToNode", ImGuiDir_Right)) {
				ui.selNode = node;
				ui.camera.position = node->getGlobalMatrix().getTranslationVector() - ui.camera.direction * 5.0f;
			}
			if (ImGui::IsItemHovered()) {
				ImGui::SetTooltip("Select and show me where it is");
			}
			ImGui::SameLine();
			ImGui::Text("Node");
			ImGui::EndGroup();
			IGObjectDragDropSource(ui, node);
		}
		ImGui::Separator();
		const auto* clsInfo = ui.g_encyclo.getClassJson(selectedHook->getClassFullID());
		if (clsInfo) {
			if (auto it = clsInfo->find("hookFlags"); it != clsInfo->end()) {
				PropFlagsEditor(selectedHook->unk1, it.value());
			}
		}
		ImGuiMemberListener ml(kenv, ui);
		ml.setPropertyInfoList(ui.g_encyclo, selectedHook);
		selectedHook->virtualReflectMembers(ml, &kenv);

		if (ImGui::Button("Duplicate (UNSTABLE!)")) {
			Duplicator hmd{ kenv, &ui };
			hmd.doClone(selectedHook);
		}
		if (ImGui::Button("Export (UNSTABLE!)")) {
			auto fpath = SaveDialogBox(ui.g_window, "Hook file (*.xechook)\0*.XECHOOK\0", "xechook");
			if (!fpath.empty()) {
				Duplicator hmd{ kenv, &ui };
				hmd.doExport(selectedHook, fpath);
			}
		}

		if (ImGui::Button("Update"))
			selectedHook->update();
	}
	else if (selectedGroup && ui.viewGroupInsteadOfHook) {
		if (ImGui::Button("Import Hook/Group (UNSTABLE!)")) {
			auto fpath = OpenDialogBox(ui.g_window,
				"Either hook or group\0*.XECHOOK;*.XECGROUP\0"
				"Hook (*.xechook)\0*.XECHOOK\0"
				"Group (*.xecgroup)\0*.XECGROUP\0", "xechook");
			if (!fpath.empty()) {
				Duplicator hmd{ kenv, &ui };
				hmd.doImport(fpath, selectedGroup);
				ui.protexdict.reset(kenv.levelObjects.getFirst<CTextureDictionary>());
			}
		}
		if (ImGui::Button("Export Group")) {
			auto fpath = SaveDialogBox(ui.g_window, "Group (*.xecgroup)\0*.XECGROUP\0", "xecgroup");
			if (!fpath.empty()) {
				Duplicator hmd{ kenv, &ui };
				hmd.doExport(selectedGroup, fpath);
			}
		}
		IGObjectLogic(ui, selectedGroup);
		IGObjectNameInput("Name", selectedGroup, kenv);
		if (CKGroup* rgroup = selectedGroup->dyncast<CKGroup>()) {
			ImGuiMemberListener ml(kenv, ui);
			ml.setPropertyInfoList(ui.g_encyclo, rgroup);
			rgroup->virtualReflectMembers(ml, &kenv);
		}
		if (CKGrpLight* grpLight = selectedGroup->dyncast<CKGrpLight>()) {
			CKParticleGeometry* geo = grpLight->node->dyncast<CNode>()->geometry->dyncast<CKParticleGeometry>();
			if (ImGui::Button("Add light")) {
				CKHkLight* light = kenv.createAndInitObject<CKHkLight>();
				light->lightGrpLight = selectedGroup;
				light->activeSector = -1; // TEMP
				selectedGroup->addHook(light);
				geo->pgPoints.emplace(geo->pgPoints.begin(), ui.cursorPosition);
				geo->pgHead2 += 1; geo->pgHead3 += 1;
			}
			int index = 0;
			for (CKHook* objLight = grpLight->childHook.get(); objLight; objLight = objLight->next.get()) {
				ImGui::PushID(objLight);
				ImGui::DragFloat3("##LightPos", &geo->pgPoints[index].x, 0.1f);
				ImGui::PopID();
				++index;
			}
		}
	}
	ImGui::EndChild();
	ImGui::Columns();
}
