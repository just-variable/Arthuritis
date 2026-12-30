#include "IGSceneNodeEditor.h"

#include "EditorInterface.h"
#include "EditorWidgets.h"
#include "EnglishNames.h"
#include "ImGuiMemberListener.h"

#include "KEnvironment.h"
#include "CoreClasses/CKHook.h"
#include "CoreClasses/CKNode.h"
#include "CoreClasses/CKLogic.h"

#include "GeoUtils.h"
#include "GuiUtils.h"
#include "rw.h"

#include <imgui/imgui.h>
#include <imgui/ImGuizmo.h>
#include <fmt/format.h>

#include <algorithm>
#include <string>
#include <unordered_set>
#include <vector>

namespace {
	using namespace EditorUI;

	// Node that the tree must open and scroll to, and all nodes above it
	CKSceneNode* g_revealNode = nullptr;
	std::vector<CKSceneNode*> g_revealParents;

	void IGCopyNameMenu(EditorInterface& ui, CKSceneNode* node)
	{
		if (ImGui::BeginPopupContextItem()) {
			if (ImGui::MenuItem("Copy name", "Ctrl+C"))
				ImGui::SetClipboardText(ui.kenv.getObjectName(node));
			if (ImGui::MenuItem("Copy type"))
				ImGui::SetClipboardText(node->getClassName());
			ImGui::EndPopup();
		}
	}

	struct FoundNode {
		CKSceneNode* node;
		int sector; // 0: common sector
	};

	// Comparing the names is slow, so the matches are remembered for a moment.
	// The pointers in here are only compared, as the nodes may be gone already.
	std::unordered_set<const CKSceneNode*> g_matches;

	// searchText: nullptr to use the remembered matches
	void findNodes(EditorInterface& ui, CKSceneNode* node, int sector, const char* searchText, std::vector<FoundNode>& found)
	{
		for (; node; node = node->next.get()) {
			if (searchText && EnglishNames::matches(ui.kenv, node, searchText))
				g_matches.insert(node);
			if (g_matches.count(node))
				found.push_back({ node, sector });
			if (CSGBranch* branch = node->dyncast<CSGBranch>())
				findNodes(ui, branch->child.get(), sector, searchText, found);
			if (CAnyAnimatedNode* anyanimnode = node->dyncast<CAnyAnimatedNode>())
				findNodes(ui, anyanimnode->branchs.get(), sector, searchText, found);
		}
	}

	// Flat list of all nodes that match the search text
	void IGFoundNodes(EditorInterface& ui, const char* searchText)
	{
		auto& kenv = ui.kenv;
		static std::vector<FoundNode> found;
		found.clear();

		static std::string lastText;
		static double lastTime = 0.0;
		if (lastText != searchText || ImGui::GetTime() - lastTime > 1.0) {
			if (lastText != searchText)
				ImGui::SetScrollY(0.0f);
			lastText = searchText;
			lastTime = ImGui::GetTime();
			g_matches.clear();
		}
		else
			searchText = nullptr;

		findNodes(ui, kenv.levelObjects.getObject<CSGSectorRoot>(0), 0, searchText, found);
		for (int i = 0; i < (int)kenv.numSectors; i++)
			findNodes(ui, kenv.sectorObjects[i].getObject<CSGSectorRoot>(0), i + 1, searchText, found);

		ImGui::TextDisabled("%i found", (int)found.size());
		ImGuiListClipper clipper;
		clipper.Begin((int)found.size());
		while (clipper.Step()) {
			for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; i++) {
				const auto& [node, sector] = found[i];
				ImGui::PushID(node);
				const std::string place = sector ? fmt::format("Sector {}", sector) : std::string("Common");
				const std::string text = fmt::format("{}: {}", place, kenv.getObjectName(node));
				if (ImGui::Selectable("##FoundNode", ui.selNode == node)) {
					ui.selNode = node;
					ui.picked = node;
				}
				if (ImGui::IsItemHovered())
					ImGui::SetTooltip("%s\n%s", node->getClassName(), text.c_str());
				IGCopyNameMenu(ui, node);
				ImGui::SameLine(0.0f, 0.0f);
				ImGui::TextUnformatted(text.c_str());
				ImGui::PopID();
			}
		}
	}

	void IGEnumNode(EditorInterface& ui, CKSceneNode* node, const char* description = nullptr, bool isAnimBranch = false)
	{
		if (!node)
			return;
		bool hassub = false;
		if (CSGBranch* branch = node->dyncast<CSGBranch>())
			hassub |= (bool)branch->child;
		if (CAnyAnimatedNode* anyanimnode = node->dyncast<CAnyAnimatedNode>())
			hassub |= (bool)anyanimnode->branchs;
		if (g_revealNode && std::find(g_revealParents.begin(), g_revealParents.end(), node) != g_revealParents.end())
			ImGui::SetNextItemOpen(true);
		if (isAnimBranch) ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1, 1, 0, 1));
		bool open = ImGui::TreeNodeEx(node, (hassub ? 0 : ImGuiTreeNodeFlags_Leaf) | ((ui.selNode == node) ? ImGuiTreeNodeFlags_Selected : 0) | ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick,
			"%s %s", node->getClassName(), description ? description : ui.kenv.getObjectName(node));
		if (isAnimBranch) ImGui::PopStyleColor();
		if (ImGui::IsItemClicked()) {
			ui.selNode = node;
			ui.picked = node;
		}
		if (g_revealNode == node)
			ImGui::SetScrollHereY();
		IGCopyNameMenu(ui, node);
		if (!node->isSubclassOf<CSGRootNode>() && !node->isSubclassOf<CSGSectorRoot>()) {
			if (ImGui::BeginDragDropSource(ImGuiDragDropFlags_None)) {
				ImGui::SetDragDropPayload("SceneGraphNode", &node, sizeof(node));
				ImGui::Text("%s", node->getClassName());
				ImGui::EndDragDropSource();
			}
		}
		if (CSGBranch* branch = node->dyncast<CSGBranch>()) {
			if (ImGui::BeginDragDropTarget()) {
				if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("SceneGraphNode")) {
					CKSceneNode* sub = *(CKSceneNode**)payload->Data;
					// don't allow target nodes parented to source node
					bool parentedToSource = false;
					for (CKSceneNode* pc = node->parent.get(); pc; pc = pc->parent.get())
						parentedToSource |= pc == sub;
					if (!parentedToSource) {
						sub->parent->cast<CSGBranch>()->removeChild(sub);
						branch->insertChild(sub);
					}
				}
				ImGui::EndDragDropTarget();
			}
		}
		if (open) {
			if (hassub) {
				if (CSGBranch* branch = node->dyncast<CSGBranch>()) {
					IGEnumNode(ui, branch->child.get());
					if (CAnyAnimatedNode* anyanimnode = node->dyncast<CAnyAnimatedNode>())
						IGEnumNode(ui, anyanimnode->branchs.get(), nullptr, true);
				}
			}
			ImGui::TreePop();
		}
		IGEnumNode(ui, node->next.get(), nullptr, isAnimBranch);
	}
}

void EditorUI::IGSceneNodeEditor(EditorInterface& ui)
{
	if (ImGui::BeginTable("SceneGraphTable", 2, ImGuiTableFlags_Resizable | ImGuiTableFlags_NoHostExtendY, ImGui::GetContentRegionAvail())) {
		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		ImGui::BeginChild("SceneNodeTree");
		IGSceneGraph(ui);
		ImGui::EndChild();
		ImGui::TableNextColumn();
		ImGui::BeginChild("SceneNodeProperties");
		IGSceneNodeProperties(ui);
		ImGui::EndChild();
		ImGui::EndTable();
	}
}

void EditorUI::IGSceneGraph(EditorInterface& ui)
{
	auto& kenv = ui.kenv;

	if (ImGui::Button("Add Node")) {
		CKSceneNode* par = ui.selNode.get();
		while (par && !par->isSubclassOf<CSGSectorRoot>())
			par = par->parent.get();
		if (par) {
			int sector = kenv.getObjectSector(par);
			CNode* node = kenv.createAndInitObject<CNode>(sector);
			par->cast<CSGSectorRoot>()->insertChild(node);
			node->transform.setTranslation(ui.cursorPosition);
			kenv.setObjectName(node, "New_Node");
		}
		else {
			GuiUtils::MsgBox_Ok(ui.g_window, "Select the sector root node (or any of its children) where you want to add the node.", GuiUtils::MsgBoxIcon::Warning);
		}
	}

	static char searchText[128] = "";
	ImGui::SameLine();
	ImGui::BeginDisabled(!searchText[0]);
	if (ImGui::Button("Clear search"))
		searchText[0] = 0;
	ImGui::EndDisabled();
	ImGui::SetNextItemWidth(-1.0f);
	ImGui::InputTextWithHint("##NodeSearch", "Search by name or type, e.g. door", searchText, sizeof(searchText));

	ImGui::BeginChild("SceneNodeList");
	if (ui.selNode && ImGui::IsWindowFocused() && ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_C, false))
		ImGui::SetClipboardText(kenv.getObjectName(ui.selNode.get()));

	// The tree shows a node that was selected elsewhere, such as in the 3D view or by searching
	static CKSceneNode* lastShownNode = nullptr;
	static bool searching = false;
	if (searchText[0] && !searching)
		ImGui::SetScrollY(0.0f);
	searching = false;
	if (searchText[0]) {
		lastShownNode = nullptr;
		searching = true;
		IGFoundNodes(ui, searchText);
		ImGui::EndChild();
		return;
	}
	if (ui.selNode.get() != lastShownNode) {
		g_revealNode = ui.selNode.get();
		g_revealParents.clear();
		if (g_revealNode)
			for (CKSceneNode* par = g_revealNode->parent.get(); par; par = par->parent.get())
				g_revealParents.push_back(par);
	}

	CSGSectorRoot* lvlroot = kenv.levelObjects.getObject<CSGSectorRoot>(0);
	IGEnumNode(ui, lvlroot, "Common sector");
	for (int i = 0; i < (int)kenv.numSectors; i++) {
		CSGSectorRoot* strroot = kenv.sectorObjects[i].getObject<CSGSectorRoot>(0);
		char buf[40];
		sprintf_s(buf, "Sector %i", i + 1);
		IGEnumNode(ui, strroot, buf);
	}
	g_revealNode = nullptr;
	lastShownNode = ui.selNode.get(); // a click in the tree itself needs no scrolling
	ImGui::EndChild();
}

void EditorUI::IGSceneNodeProperties(EditorInterface& ui)
{
	using namespace GuiUtils;
	auto& kenv = ui.kenv;
	
	CKSceneNode* selNode = ui.selNode.get();
	if (!selNode) {
		ImGui::Text("No node selected!");
		return;
	}

	ImGui::Text("%p %s", selNode, selNode->getClassName());
	IGObjectDragDropSource(ui, selNode);
	if (ImGui::BeginDragDropTarget()) {
		if (const ImGuiPayload* payload = ImGui::GetDragDropPayload()) {
			if (payload->IsDataType("CKObject")) {
				CKObject* obj = *(CKObject**)payload->Data;
				if (obj->isSubclassOf<CKSceneNode>())
					if (const ImGuiPayload* acceptedPayload = ImGui::AcceptDragDropPayload("CKObject"))
						ui.selNode = *(CKSceneNode**)payload->Data;
			}
		}
		ImGui::EndDragDropTarget();
	}
	// Name as text that can be highlighted, but not changed
	{
		std::string name = kenv.getObjectName(selNode);
		if (ImGui::Button("Copy name"))
			ImGui::SetClipboardText(name.c_str());
		ImGui::SameLine();
		ImGui::SetNextItemWidth(-1.0f);
		ImGui::PushID(selNode);
		ImGui::InputText("##NodeNameText", name.data(), name.size() + 1, ImGuiInputTextFlags_ReadOnly);
		ImGui::PopID();
	}
	ImGui::Separator();

	Matrix globalMat = selNode->getGlobalMatrix();
	if (ImGui::Button("Place camera there")) {
		Matrix& m = globalMat;
		ui.camera.position = Vector3(m._41, m._42, m._43) - ui.camera.direction * 5.0f;
	}
	ImGui::SameLine();
	static const CKSceneNode* nodeWithoutHook = nullptr; // only compared
	if (ImGui::Button("Find hook"))
		nodeWithoutHook = ui.goToHookOfNode(selNode) ? nullptr : selNode;
	ImGui::SetItemTooltip("Shows the hook of this object in the Hooks window.\nIf it has none, the hook of the nearest object above it.");
	if (nodeWithoutHook == selNode)
		ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.4f, 1.0f), "This object has no hook. It is probably only scenery.");

	IGObjectNameInput("Name", selNode, kenv);

	Vector3 locTranslation, locRotation, locScale;
	bool recompose = false;
	ImGuizmo::DecomposeMatrixToComponents(selNode->transform.v, &locTranslation.x, &locRotation.x, &locScale.x);
	ImGui::BeginDisabled();
	if (ImGui::DragFloat3("Global Position", &globalMat._41, 0.1f)) {
		//selNode->transform = globalMat * (selNode->transform.getInverse4x3() * globalMat).getInverse4x3();
	}
	ImGui::EndDisabled();
	ImGui::DragFloat3("Local Position", &selNode->transform._41, 0.1f);
	recompose |= ImGui::DragFloat3("Local Rotation (deg)", &locRotation.x);
	recompose |= ImGui::DragFloat3("Local Scale", &locScale.x, 0.1f);
	if (recompose) {
		ImGuizmo::RecomposeMatrixFromComponents(&locTranslation.x, &locRotation.x, &locScale.x, selNode->transform.v);
	}
	ImGui::InputScalar("Flags1", ImGuiDataType_U32, &selNode->unk1, nullptr, nullptr, "%08X", ImGuiInputTextFlags_CharsHexadecimal);
	ImGui::InputScalar("Flags2", ImGuiDataType_U8, &selNode->unk2, nullptr, nullptr, "%02X", ImGuiInputTextFlags_CharsHexadecimal);
	if (selNode->isSubclassOf<CNode>()) {
		CNode* geonode = selNode->cast<CNode>();
		if (ImGui::Button("Import geometry from DFF")) {
			auto filepath = OpenDialogBox(ui.g_window, "Renderware Clump\0*.DFF\0\0", "dff");
			if (!filepath.empty()) {
				std::unique_ptr<RwClump> impClump = GeoUtils::LoadDFF(filepath);
				std::vector<RwGeometry*> rwgeos;
				for (RwAtomic& atom : impClump->atomics) {
					RwGeometry* rwgeotot = impClump->geoList.geometries[atom.geoIndex].get();
					rwgeos.push_back(rwgeotot);
				}
				GeoUtils::ChangeNodeGeometry(kenv, geonode, rwgeos.data(), rwgeos.size());

				ui.progeocache.clear();
			}
		}
		if (!geonode->geometry) {
			ImGui::Text("No geometry");
		}
		else {
			if (ImGui::Button("Export geometry to DFF")) {
				auto filepath = SaveDialogBox(ui.g_window, "Renderware Clump\0*.DFF\0\0", "dff");
				if (!filepath.empty()) {
					CKAnyGeometry* wgeo = geonode->geometry.get();
					CKAnyGeometry* kgeo = wgeo->duplicateGeo ? wgeo->duplicateGeo.get() : wgeo;
					auto sharedRwgeo = std::make_shared<RwGeometry>(*kgeo->clump->atomic.geometry.get());
					RwGeometry& rwgeo = *sharedRwgeo;
					rwgeo.nativeVersion.reset();

					auto flushClump = [&]()
						{
							RwExtHAnim* hanim = nullptr;
							if (geonode->isSubclassOf<CAnimatedNode>()) {
								RwFrameList* framelist = geonode->cast<CAnimatedNode>()->frameList.get();
								hanim = (RwExtHAnim*)framelist->extensions[0].find(0x11E);
								assert(hanim);
							}

							RwClump clump = GeoUtils::CreateClumpFromGeo(sharedRwgeo, hanim);

							IOFile dff(filepath.c_str(), "wb");
							clump.serialize(&dff);
						};

					int splitPartNumber = 1;
					const auto baseName = filepath.stem().u8string();
					while (wgeo = wgeo->nextGeo.get()) {
						CKAnyGeometry* kgeo = wgeo->duplicateGeo ? wgeo->duplicateGeo.get() : wgeo;
						if (rwgeo.numVerts + kgeo->clump->atomic.geometry->numVerts <= 65536) {
							rwgeo.merge(*kgeo->clump->atomic.geometry);
						}
						else {
							// too many vertices, we need to split
							filepath = filepath.parent_path() / std::filesystem::u8path(fmt::format("{}_Part{}{}", baseName, splitPartNumber, filepath.extension().u8string()));
							flushClump();
							splitPartNumber += 1;
							rwgeo = *kgeo->clump->atomic.geometry;
							filepath = filepath.parent_path() / std::filesystem::u8path(fmt::format("{}_Part{}{}", baseName, splitPartNumber, filepath.extension().u8string()));
						}
					}
					flushClump();
				}
			}
			CKAnyGeometry* kgeo = geonode->geometry.get();
			if (geonode->geometry->flags & 8192) {
				static const char* const costumeNames[4] = { "Gaul", "Roman", "Pirate", "Swimsuit" };
				geonode->geometry->costumes;
				if (ImGui::BeginListBox("Costume", ImVec2(0.0f, ImGui::GetTextLineHeightWithSpacing() * 5.0f))) {
					for (size_t i = 0; i < kgeo->costumes.size(); i++) {
						ImGui::PushID(i);
						if (ImGui::Selectable("##costumeEntry", kgeo->clump == kgeo->costumes[i])) {
							for (CKAnyGeometry* gp = kgeo; gp; gp = gp->nextGeo.get())
								gp->clump = gp->costumes[i];
						}
						ImGui::SameLine();
						if (i >= 4) ImGui::TextUnformatted("???");
						else ImGui::TextUnformatted(costumeNames[i]);
						ImGui::PopID();
					}
					ImGui::EndListBox();
				}
			}
			if (ImGui::CollapsingHeader("Materials")) {
				for (CKAnyGeometry* wgeo = geonode->geometry.get(); wgeo; wgeo = wgeo->nextGeo.get()) {
					CKAnyGeometry* geo = wgeo->duplicateGeo ? wgeo->duplicateGeo.get() : wgeo;
					if (!geo->clump) {
						ImGui::BulletText("(Geometry with no clump)");
						continue;
					}
					const char* matname = "(no texture)";
					RwGeometry* rwgeo = geo->clump->atomic.geometry.get();
					if (!rwgeo->materialList.materials.empty())
						if (rwgeo->materialList.materials[0].isTextured)
							matname = geo->clump->atomic.geometry->materialList.materials[0].texture.name.c_str();
					ImGui::PushID(geo);
					ImGui::BulletText("%s%s", matname, (geo != wgeo) ? " (duplicated geo)" : "");
					ImGui::InputScalar("Flags 1", ImGuiDataType_U32, &geo->flags, 0, 0, "%X", ImGuiInputTextFlags_CharsHexadecimal);
					ImGui::InputScalar("Flags 2", ImGuiDataType_U32, &geo->flags2, 0, 0, "%X", ImGuiInputTextFlags_CharsHexadecimal);
					if (geo->clump) {
						auto& flags = geo->clump->atomic.geometry->flags;
						ImGui::LabelText("RwGeo Flags", "%08X", flags);
						ImGui::CheckboxFlags("Rw Light", &flags, RwGeometry::RWGEOFLAG_LIGHT); ImGui::SameLine();
						ImGui::CheckboxFlags("Rw Modulate Colors", &flags, RwGeometry::RWGEOFLAG_MODULATECOLOR);
					}
					if (geo->material && kenv.hasClass<CMaterial>()) {
						ImGuiMemberListener ml{ kenv, ui };
						ml.setPropertyInfoList(ui.g_encyclo, geo->material.get());
						geo->material->reflectMembers2(ml, &kenv);
					}
					ImGui::PopID();
					ImGui::Separator();
				}
			}
		}
	}
	if (CFogBoxNodeFx* fogbox = selNode->dyncast<CFogBoxNodeFx>()) {
		if (ImGui::CollapsingHeader("Fog box")) {
			ImGuiMemberListener ml(kenv, ui);
			ml.setPropertyInfoList(ui.g_encyclo, fogbox);
			fogbox->reflectFog(ml, &kenv);
		}
	}
}
