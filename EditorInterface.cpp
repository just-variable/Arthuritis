#include "EditorInterface.h"
#include "EditorUI/EnglishNames.h"
#include "KEnvironment.h"
#include "imguiimpl.h"
#include "rwrenderer.h"
#include "rwext.h"
#include "GameLauncher.h"
#include "Shape.h"
#include "rw.h"
#include "Image.h"
#include "GuiUtils.h"
#include "LocaleEditor.h"
#include "Encyclopedia.h"

#include "CoreClasses/CKService.h"
#include "CoreClasses/CKDictionary.h"
#include "CoreClasses/CKNode.h"
#include "CoreClasses/CKLogic.h"
#include "CoreClasses/CKGraphical.h"
#include "CoreClasses/CKGroup.h"
#include "CoreClasses/CKHook.h"
#include "GameClasses/CKGameX1.h"
#include "GameClasses/CKGameX2.h"
#include "GameClasses/CKGameOG.h"

#include "EditorUI/IGSceneNodeEditor.h"
#include "EditorUI/IGCloneEditor.h"
#include "EditorUI/IGTextureEditor.h"
#include "EditorUI/IGSoundEditor.h"
#include "EditorUI/IGBeaconEditor.h"
#include "EditorUI/IGGroundEditor.h"
#include "EditorUI/IGEventEditor.h"
#include "EditorUI/IGTriggerEditor.h"
#include "EditorUI/IGHookEditor.h"
#include "EditorUI/IGSquadEditor.h"
#include "EditorUI/IGEventEditor.h"
#include "EditorUI/IGPathfindingEditor.h"
#include "EditorUI/IGMarkerEditor.h"
#include "EditorUI/IGDetectorEditor.h"
#include "EditorUI/IGCinematicEditor.h"
#include "EditorUI/IGCollisionEditor.h"
#include "EditorUI/IGLineEditor.h"
#include "EditorUI/IGCameraEditor.h"
#include "EditorUI/IGCounterEditor.h"
#include "EditorUI/IGMusicEditor.h"
#include "EditorUI/IGSekensEditor.h"
#include "EditorUI/IGAnimationViewer.h"
#include "EditorUI/IGLevelInfoEditor.h"
#include "EditorUI/IGObjectInspector.h"
#include "EditorUI/IGObjectList.h"
#include "EditorUI/IGMisc.h"
#include "EditorUI/IGAbout.h"
#include "EditorUI/EditorWidgets.h"
#include "EditorUI/DictionaryEditors.h"
#include "EditorUI/EditorUtils.h"
#include "EditorUI/ImGuiMemberListener.h"
#include "EditorUI/PropFlagsEditor.h"
#include "EditorUI/GeoUtils.h"

#include <filesystem>
#include <ctime>
#include <sys/stat.h>
#include <tuple>
#include <numbers>
#include <optional>

#include "imgui/imgui.h"
#include "imgui/ImGuizmo.h"
#include "EditorShell.h"
#include <SDL2/SDL.h>
#include <nlohmann/json.hpp>
#include <fmt/format.h>

using namespace GuiUtils;

namespace EditorUI {

namespace {
	bool IsNodeInvisible(CKSceneNode *node, bool isXXL2) {
		return isXXL2 ? ((node->unk1 & 4) && !(node->unk1 & 0x10)) : (node->unk1 & 2);
	}

	// Light effects of Arthur are drawn at the end, over everything else
	struct Glow { RwGeometry* model; Matrix place; ProTexDict* textures; };
	std::vector<Glow>* g_glows = nullptr;
	std::vector<Glow>* g_soft = nullptr;	// floors of Arthur fade into each other: drawn after what lies below them
	const uint32_t GLOWS = 0x208;	// flags of a model. See facts/light-puzzles-how.md

	void DrawSceneNode(CKSceneNode *node, const Matrix &transform, Renderer *gfx, ProGeoCache &geocache, ProTexDict *texdict, CCloneManager *clm, bool showTextures, bool showInvisibles, bool showClones, bool showBackgrounds, std::map<CSGBranch*, int> &nodeCloneIndexMap, bool isXXL2)
	{
		for (; node; node = node->next.get()) {
			// Far away scenery, which the game draws behind the level
			if (!showBackgrounds && node->isSubclassOf<CSGBkgRootNode>())
				continue;
			Matrix nodeTransform = node->transform;
			nodeTransform.m[0][3] = nodeTransform.m[1][3] = nodeTransform.m[2][3] = 0.0f;
			nodeTransform.m[3][3] = 1.0f;
			Matrix globalTransform = nodeTransform * transform;
			if (showInvisibles || !IsNodeInvisible(node, isXXL2)) {
				if (node->isSubclassOf<CClone>() || node->isSubclassOf<CAnimatedClone>()) {
					if (showClones) {
						//auto it = std::find_if(clm->_clones.begin(), clm->_clones.end(), [node](const kobjref<CSGBranch> &ref) {return ref.get() == node; });
						//assert(it != clm->_clones.end());
						//size_t clindex = it - clm->_clones.begin();
						int clindex = nodeCloneIndexMap.at((CSGBranch*)node);
						gfx->setTransformMatrix(globalTransform);
						for (uint32_t part : clm->_team.dongs[clindex].bongs)
							if (part != 0xFFFFFFFF) {
								RwGeometry *rwgeo = clm->_teamDict._bings[part]._clump.atomic.geometry.get();
								geocache.getPro(rwgeo, texdict)->draw(showTextures);
							}
					}
				}
				else if (node->isSubclassOf<CNode>()) {
					gfx->setTransformMatrix(globalTransform);
					for (CKAnyGeometry *kgeo = node->cast<CNode>()->geometry.get(); kgeo; kgeo = kgeo->nextGeo.get()) {
						CKAnyGeometry *rgeo = kgeo->duplicateGeo ? kgeo->duplicateGeo.get() : kgeo;
						if (auto& rwminiclp = rgeo->clump)
							if (RwGeometry *rwgeo = rwminiclp->atomic.geometry.get())
								if((rwgeo->flags & RwGeometry::RWGEOFLAG_NATIVE) == 0) {
									if (g_glows && showTextures && (kgeo->flags & GLOWS) == GLOWS) g_glows->push_back({ rwgeo, globalTransform, texdict });
									else if (ProGeometry* pro = geocache.getPro(rwgeo, texdict); g_soft && showTextures && pro->soft) g_soft->push_back({ rwgeo, globalTransform, texdict });
									else pro->draw(showTextures);
								}
					}
				}
				if (node->isSubclassOf<CSGBranch>())
					DrawSceneNode(node->cast<CSGBranch>()->child.get(), globalTransform, gfx, geocache, texdict, clm, showTextures, showInvisibles, showClones, showBackgrounds, nodeCloneIndexMap, isXXL2);
				if (CAnyAnimatedNode *anyanimnode = node->dyncast<CAnyAnimatedNode>())
					DrawSceneNode(anyanimnode->branchs.get(), globalTransform, gfx, geocache, texdict, clm, showTextures, showInvisibles, showClones, showBackgrounds, nodeCloneIndexMap, isXXL2);
			}
		}
	}

	Vector3 getRay(const Camera &cam, Window *window) {
		const float zNear = 0.1f;
		Vector3 xvec = cam.direction.normal().cross(Vector3(0, 1, 0)).normal();
		Vector3 yvec = cam.direction.normal().cross(xvec).normal();
		float ys = tan(0.45f) * zNear;
		yvec *= ys;
		xvec *= ys * window->getWidth() / window->getHeight();
		yvec *= (1 - window->getMouseY() * 2.0f / window->getHeight());
		xvec *= (1 - window->getMouseX() * 2.0f / window->getWidth());
		return cam.direction.normal() * zNear - xvec - yvec;
	}

	bool rayIntersectsSphere(const Vector3 &rayStart, const Vector3 &_rayDir, const Vector3 &spherePos, float sphereRadius) {
		Vector3 rayDir = _rayDir.normal();
		Vector3 rs2sp = spherePos - rayStart;
		float sphereRadiusSq = sphereRadius * sphereRadius;
		if (rs2sp.sqlen3() <= sphereRadiusSq)
			return true;
		float dot = rayDir.dot(rs2sp);
		if (dot < 0.0f)
			return false;
		Vector3 shortPoint = rayStart + rayDir * dot;
		float shortDistSq = (spherePos - shortPoint).sqlen3();
		return shortDistSq <= sphereRadiusSq;
	}

	std::optional<Vector3> getRaySphereIntersection(const Vector3 &rayStart, const Vector3 &_rayDir, const Vector3 &spherePos, float sphereRadius) {
		Vector3 rayDir = _rayDir.normal();
		Vector3 rs2sp = spherePos - rayStart;
		float sphereRadiusSq = sphereRadius * sphereRadius;
		if (rs2sp.sqlen3() <= sphereRadiusSq)
			return rayStart;
		float dot = rayDir.dot(rs2sp);
		if (dot < 0.0f)
			return std::nullopt;
		Vector3 shortPoint = rayStart + rayDir * dot;
		float shortDistSq = (spherePos - shortPoint).sqlen3();
		if (shortDistSq > sphereRadiusSq)
			return std::nullopt;
		Vector3 ix = shortPoint - rayDir * sqrt(sphereRadiusSq - shortDistSq);
		return ix;
	}

	std::optional<Vector3> getRayTriangleIntersection(const Vector3 &rayStart, const Vector3 &_rayDir, const Vector3 &p1, const Vector3 &p2, const Vector3 &p3) {
		Vector3 rayDir = _rayDir.normal();
		Vector3 v2 = p2 - p1, v3 = p3 - p1;
		Vector3 trinorm = v2.cross(v3).normal(); // order?
		if (trinorm == Vector3(0, 0, 0))
			return std::nullopt;
		float rayDir_dot_trinorm = rayDir.dot(trinorm);
		if (rayDir_dot_trinorm < 0.0f)
			return std::nullopt;
		float p = p1.dot(trinorm);
		float alpha = (p - rayStart.dot(trinorm)) / rayDir_dot_trinorm;
		if (alpha < 0.0f)
			return std::nullopt;
		Vector3 sex = rayStart + rayDir * alpha;

		Vector3 c = sex - p1;
		float d = v2.sqlen3() * v3.sqlen3() - v2.dot(v3) * v2.dot(v3);
		if (d == 0.0f)
			return std::nullopt;
		float a = (c.dot(v2) * v3.sqlen3() - c.dot(v3) * v2.dot(v3)) / d;
		float b = (c.dot(v3) * v2.sqlen3() - c.dot(v2) * v3.dot(v2)) / d;
		// Rounding errors must leave no gap where triangles meet
		const float tolerance = 0.001f;
		if (a >= -tolerance && b >= -tolerance && (a + b) <= 1.0f + tolerance)
			return sex;
		else
			return std::nullopt;
	}

	bool isPointInAABB(const Vector3 &point, const Vector3 &highCorner, const Vector3 &lowCorner) {
		for (int i = 0; i < 3; i++)
			if (point.coord[i] < lowCorner.coord[i] || point.coord[i] > highCorner.coord[i])
				return false;
		return true;
	}

	std::optional<Vector3> getRayAABBIntersection(const Vector3 &rayStart, const Vector3 &_rayDir, const Vector3 &highCorner, const Vector3 &lowCorner) {
		if (isPointInAABB(rayStart, highCorner, lowCorner))
			return rayStart;
		Vector3 rayDir = _rayDir.normal();
		for (int i = 0; i < 3; i++) {
			if (rayDir.coord[i] != 0.0f) {
				int j = (i + 1) % 3, k = (i + 2) % 3;
				for (const std::pair<const Vector3 &, float>& pe : { std::make_pair(highCorner,1.0f), std::make_pair(lowCorner,-1.0f) }) {
					if (rayDir.coord[i] * pe.second > 0)
						continue;
					float t = (pe.first.coord[i] - rayStart.coord[i]) / rayDir.coord[i];
					Vector3 candidate = rayStart + rayDir * t;
					if (candidate.coord[j] >= lowCorner.coord[j]  && candidate.coord[k] >= lowCorner.coord[k] &&
						candidate.coord[j] <= highCorner.coord[j] && candidate.coord[k] <= highCorner.coord[k])
						return candidate;
				}
			}
		}
		return std::nullopt;
	}
}

// Selection classes

struct NodeSelection : UISelection {
	static const int ID = 1;

	KWeakRef<CKSceneNode> node;
	KWeakRef<CKSceneNode> hitNode;	// the clicked part of it

	NodeSelection(EditorInterface &ui, Vector3 &hitpos, CKSceneNode *node, CKSceneNode *hitNode = nullptr) : UISelection(ui, hitpos), node(node), hitNode(hitNode ? hitNode : node) {}

	int getTypeID() override { return ID; }
	bool hasTransform() override { return node.get() != nullptr; }
	// The gizmo needs the place in the level, but a node that is part of a bigger object only knows its place inside of that
	Matrix getTransform() override { return node->getGlobalMatrix(); }
	void setTransform(const Matrix &mat) override {
		const CKSceneNode* parent = node->parent.get();
		const Matrix parentMat = parent ? parent->getGlobalMatrix() : Matrix::getIdentity();
		const Matrix before = node->getGlobalMatrix();
		Matrix place = mat;
		if (ui.shell && ui.carry.active && !ui.g_window->isAltPressed())
			ui.shell->adjustCarried(ui, node.get(), place);
		node->transform = (parentMat == Matrix::getIdentity()) ? place : place * parentMat.getInverse4x3();
		if (CKHook* hook = ui.hookOfNode(node.get()); hook && hook->node.bound && hook->node.get() == node.get())
			ui.moveGroundsOfHook(hook, before);
		else if (ui.shell && !hook)
			ui.shell->sceneryMoved(ui, node.get());
	}
	bool remove() override {
		if (CKHook* hook = ui.shell && node ? ui.hookOfNode(node.get()) : nullptr)
			ui.shell->removeAsked(ui, hook);
		else if (ui.shell && node)
			ui.shell->removeSceneryAsked(ui, node.get());
		return false;	// the shell asks first
	}
	float getRadius() override {
		float radius = 0.0f;
		const Vector3 middle = node->getGlobalMatrix().getTranslationVector();
		auto visit = [&](CKSceneNode* part, const Matrix& parentMat, auto& rec) -> void {
			Matrix local = part->transform;
			for (int i = 0; i < 4; i++)
				local.m[i][3] = (i == 3) ? 1.0f : 0.0f;
			const Matrix global = local * parentMat;
			if (CNode* geonode = part->dyncast<CNode>(); geonode && !part->isSubclassOf<CClone>() && !part->isSubclassOf<CAnimatedClone>())
				for (CKAnyGeometry* geo = geonode->geometry.get(); geo; geo = geo->nextGeo.get())
					if (geo->clump && geo->clump->atomic.geometry) {
						const RwGeometry& rwgeo = *geo->clump->atomic.geometry;
						const Vector3 scale = global.getScalingVector();
						radius = std::max(radius, (rwgeo.spherePos.transform(global) - middle).len3() + rwgeo.sphereRadius * std::max({ scale.x, scale.y, scale.z }));
					}
			if (CSGBranch* branch = part->dyncast<CSGBranch>())
				for (CKSceneNode* child = branch->child.get(); child; child = child->next.get())
					rec(child, global, rec);
			if (CAnyAnimatedNode* anim = part->dyncast<CAnyAnimatedNode>())
				for (CKSceneNode* child = anim->branchs.get(); child; child = child->next.get())
					rec(child, global, rec);
		};
		visit(node.get(), node->parent ? node->parent->getGlobalMatrix() : Matrix::getIdentity(), visit);
		return radius;
	}
	void onSelected() override {
		CKSceneNode* node = this->node.get();
		ui.selNode = node;
		ui.picked = hitNode.get();
		// Find hook attached to node
		for (auto& hkclass : ui.kenv.levelObjects.categories[CKHook::CATEGORY].type) {
			for (CKObject* obj : hkclass.objects) {
				CKHook* hook = obj->dyncast<CKHook>();
				if (hook && hook->node.bound) {
					if (hook->node.get() == node) {
						ui.selectedHook = hook;
						ui.viewGroupInsteadOfHook = false;
					}
				}
			}
		}
	}
	std::string getInfo() override {
		if (node)
			return fmt::format("Node {} ({})", ui.kenv.getObjectName(node.get()), node->getClassName());
		else
			return "Node removed";
	}
	void onDetails() override {
		ui.selNode = node;
		ui.wndShowSceneGraph = true;
	}
};

struct BeaconSelection : UISelection {
	static const int ID = 2;

	int sectorIndex, klusterIndex, bingIndex, beaconIndex;

	BeaconSelection(EditorInterface& ui, Vector3& hitpos, int sectorIndex, int klusterIndex, int bingIndex, int beaconIndex) :
		UISelection(ui, hitpos), sectorIndex(sectorIndex), klusterIndex(klusterIndex), bingIndex(bingIndex), beaconIndex(beaconIndex) {}

	CKBeaconKluster* getKluster() const {
		CKSrvBeacon* srvBeacon = ui.kenv.levelObjects.getFirst<CKSrvBeacon>();
		if (sectorIndex >= 0 && sectorIndex <= (int)srvBeacon->beaconSectors.size())
			if (klusterIndex >= 0 && klusterIndex < (int)srvBeacon->beaconSectors[sectorIndex].beaconKlusters.size())
				return srvBeacon->beaconSectors[sectorIndex].beaconKlusters[klusterIndex].get();
		return nullptr;
	}

	SBeacon* getBeaconPtr() const {
		if (CKBeaconKluster* kluster = getKluster())
			if (bingIndex >= 0 && bingIndex < (int)kluster->bings.size())
				if (beaconIndex >= 0 && beaconIndex < (int)kluster->bings[bingIndex].beacons.size())
					return &kluster->bings[bingIndex].beacons[beaconIndex];
		return nullptr;
	}

	int getTypeID() override { return ID; }
	bool hasTransform() override { return getBeaconPtr() != nullptr; }
	Matrix getTransform() override {
		Matrix mat = Matrix::getTranslationMatrix(getBeaconPtr()->getPosition());
		CKSrvBeacon* srvBeacon = ui.kenv.levelObjects.getFirst<CKSrvBeacon>();
		if (auto* beaconInfo = ui.g_encyclo.getBeaconJson(srvBeacon->handlers[bingIndex].handlerId)) {
			if (beaconInfo->is_object() && beaconInfo->value<bool>("orientable", false)) {
				mat = Matrix::getRotationYMatrix(decode8bitAngle(getBeaconPtr()->params & 255)) * mat;
			}
		}
		return mat;
	}
	void setTransform(const Matrix &mat) override {
		CKSrvBeacon* srvBeacon = ui.kenv.levelObjects.getFirst<CKSrvBeacon>();
		if (ui.kenv.version <= maxGameSupportingAdvancedBeaconEditing) {
			SBeacon beacon = *getBeaconPtr();
			srvBeacon->removeBeacon(sectorIndex, klusterIndex, bingIndex, beaconIndex);
			srvBeacon->updateKlusterBounds(srvBeacon->beaconSectors[sectorIndex].beaconKlusters[klusterIndex].get());
			srvBeacon->cleanEmptyKlusters(ui.kenv, sectorIndex);
			beacon.setPosition(mat.getTranslationVector());
			if (auto* beaconInfo = ui.g_encyclo.getBeaconJson(srvBeacon->handlers[bingIndex].handlerId)) {
				if (beaconInfo->is_object() && beaconInfo->value<bool>("orientable", false)) {
					const float angle = std::atan2(mat._31, mat._11);
					beacon.params = (beacon.params & 0xFF00) | (uint8_t)std::round(angle * 128.0f / std::numbers::pi);
				}
			}
			std::tie(klusterIndex, beaconIndex) = srvBeacon->addBeaconToNearestKluster(ui.kenv, sectorIndex, bingIndex, beacon);
			std::tie(ui.selBeaconKluster, ui.selBeaconIndex) = std::tie(klusterIndex, beaconIndex); // bad
			srvBeacon->updateKlusterBounds(srvBeacon->beaconSectors[sectorIndex].beaconKlusters[klusterIndex].get());
		}
		else {
			auto* beacon = getBeaconPtr();
			Matrix place = mat;
			if (ui.shell && ui.carry.active && !ui.g_window->isAltPressed())
				ui.shell->adjustCarriedBeacon(ui, getKluster(), srvBeacon->handlers[bingIndex].handlerId, place);
			beacon->setPosition(place.getTranslationVector());
			if (auto* beaconInfo = ui.g_encyclo.getBeaconJson(srvBeacon->handlers[bingIndex].handlerId)) {
				if (beaconInfo->is_object() && beaconInfo->value<bool>("orientable", false)) {
					const float angle = std::atan2(mat._31, mat._11);
					beacon->params = (beacon->params & 0xFF00) | (uint8_t)(int)std::round(angle * 128.0f / std::numbers::pi);
				}
			}
			ui.kenv.levelObjects.getFirst<CKSrvBeacon>()->updateKlusterBounds(getKluster());
		}
	}

	void duplicate() override {
		if (!hasTransform()) return;
		CKSrvBeacon* srvBeacon = ui.kenv.levelObjects.getFirst<CKSrvBeacon>();
		const SBeacon* originalBeacon = getBeaconPtr();
		int dupKlusterIndex = klusterIndex;
		if (ui.kenv.version > maxGameSupportingAdvancedBeaconEditing) {
			dupKlusterIndex = srvBeacon->addKluster(ui.kenv, sectorIndex);
		}
		const SBeacon copy = *originalBeacon;
		const int copyIndex = srvBeacon->addBeacon(sectorIndex, dupKlusterIndex, bingIndex, copy);
		srvBeacon->copyStartState(ui.kenv, sectorIndex, dupKlusterIndex, bingIndex, copyIndex);
		if (ui.shell)
			ui.shell->beaconCopied(ui, srvBeacon->beaconSectors[sectorIndex].beaconKlusters[dupKlusterIndex].get(), bingIndex);
		srvBeacon->updateKlusterBounds(srvBeacon->beaconSectors[sectorIndex].beaconKlusters[dupKlusterIndex].get());
	}
	bool remove() override {
		if (!hasTransform()) return false;
		if (ui.shell) {
			ui.shell->removeBeaconAsked(ui, getKluster());
			return false;	// the shell asks first
		}
		CKSrvBeacon* srvBeacon = ui.kenv.levelObjects.getFirst<CKSrvBeacon>();
		srvBeacon->removeBeacon(sectorIndex, klusterIndex, bingIndex, beaconIndex);
		if (ui.kenv.version <= maxGameSupportingAdvancedBeaconEditing) {
			srvBeacon->updateKlusterBounds(srvBeacon->beaconSectors[sectorIndex].beaconKlusters[klusterIndex].get());
			srvBeacon->cleanEmptyKlusters(ui.kenv, sectorIndex);
		}
		ui.selBeaconSector = -1;
		return true;
	}

	void onSelected() override {
		ui.selBeaconSector = sectorIndex;
		ui.selBeaconKluster = klusterIndex;
		ui.selBeaconBing = bingIndex;
		ui.selBeaconIndex = beaconIndex;
	}

	std::string getInfo() override {
		CKSrvBeacon* srvBeacon = ui.kenv.levelObjects.getFirst<CKSrvBeacon>();
		return fmt::format("Beacon {}", ui.g_encyclo.getBeaconName(srvBeacon->handlers[bingIndex].handlerId));
	}
	void onDetails() override {
		onSelected();
		ui.wndShowBeacons = true;
	}
};

struct GroundSelection : UISelection {
	static const int ID = 3;

	KWeakRef<CGround> ground;

	GroundSelection(EditorInterface &ui, Vector3 &hitpos, CGround *gnd) : UISelection(ui, hitpos), ground(gnd) {}
	
	int getTypeID() override { return ID; }
	void onSelected() override { ui.selGround = ground; }
	std::string getInfo() override {
		return fmt::format("{} {}",
			(ground && ground->isSubclassOf<CDynamicGround>()) ? "Dynamic Ground" : "Ground",
			ground ? ui.kenv.getObjectName(ground.get()) : "removed");
	}
	void onDetails() override { onSelected(); ui.wndShowGrounds = true; }

	bool hasTransform() override { return ground && ground->editing; }
	Matrix getTransform() override { return ground->editing->transform; }
	void setTransform(const Matrix& mat) override { ground->setTransform(mat); }
};

struct SquadSelection : UISelection {
	static const int ID = 4;

	KWeakRef<CKGrpSquadEnemy> squad;

	SquadSelection(EditorInterface &ui, Vector3 &hitpos, CKGrpSquadEnemy *squad) : UISelection(ui, hitpos), squad(squad) {}

	int getTypeID() override { return ID; }
	bool hasTransform() override { return squad.get(); }
	Matrix getTransform() override { return squad->mat1; }
	void setTransform(const Matrix &mat) override { squad->mat1 = mat; }
	void onSelected() override { ui.selectedSquad = squad; }
	std::string getInfo() override { return fmt::format("Squad {}", squad ? ui.kenv.getObjectName(squad.get()) : "Removed"); }
	void onDetails() override { onSelected(); ui.wndShowSquads = true; }
};

struct X2SquadSelection : UISelection {
	static const int ID = 204;

	KWeakRef<CKGrpSquadX2> squad;

	X2SquadSelection(EditorInterface& ui, Vector3& hitpos, CKGrpSquadX2* squad) : UISelection(ui, hitpos), squad(squad) {}

	int getTypeID() override { return ID; }
	bool hasTransform() override { return squad.get() && ui.showingChoreography < squad->phases.size(); }
	Matrix getTransform() override {
		Matrix mmm = squad->phases[ui.showingChoreography].mat;
		mmm._14 = 0.0f;
		mmm._24 = 0.0f;
		mmm._34 = 0.0f;
		mmm._44 = 1.0f;
		return mmm;
	}
	void setTransform(const Matrix& mat) override {
		if (!ui.shell || !ui.shell->squadMoved(ui, squad.get(), mat)) squad->phases[ui.showingChoreography].mat = mat;
	}
	void onSelected() override {
		ui.selectedX2Squad = squad;
		if (ui.shell && squad) ui.picked = squad->parentGroup.get();	// the fight
	}
	bool remove() override {
		if (ui.shell && squad) ui.shell->removeSquadAsked(ui, squad.get());
		return false;	// the shell asks first
	}
	std::string getInfo() override { return fmt::format("Squad {}", squad ? ui.kenv.getObjectName(squad.get()) : "Removed"); }
	void onDetails() override { onSelected(); ui.wndShowSquads = true; }
};

// A red sphere of the shell
struct SpotSelection : UISelection {
	static const int ID = 210;

	KWeakRef<CKObject> owner;
	int number;

	SpotSelection(EditorInterface& ui, const Vector3& hitpos, CKObject* owner, int number) : UISelection(ui, hitpos), owner(owner), number(number) {}

	std::optional<ShellSpot> spot() {
		if (ui.shell && owner)
			for (auto& one : ui.shell->spots(ui))
				if (one.owner == owner.get() && one.number == number) return one;
		return std::nullopt;
	}
	static Vector3 middle(const ShellSpot& spot) { return spot.position + Vector3(0.0f, 0.5f, 0.0f); }

	int getTypeID() override { return ID; }
	bool hasTransform() override { return spot().has_value(); }
	Matrix getTransform() override { return Matrix::getTranslationMatrix(middle(*spot())); }
	void setTransform(const Matrix& mat) override {
		if (auto one = spot()) ui.shell->moveSpot(ui, *one, mat.getTranslationVector() - Vector3(0.0f, 0.5f, 0.0f));
	}
	void onSelected() override { ui.picked = owner.get(); }
	void duplicate() override {
		if (auto one = spot())
			if (const int copy = ui.shell->copySpot(ui, *one); copy != -1) number = copy;
	}
	bool remove() override {
		auto one = spot();
		return one && ui.shell->removeSpot(ui, *one);
	}
	std::string getInfo() override { return fmt::format("Spawn place {}", number + 1); }
	void onDetails() override { onSelected(); if (ui.shell) ui.shell->showDetails(ui); }
};

struct BaseChoreoSpotSelection : UISelection {
	static const int ID = 5;

	int spotIndex;

	BaseChoreoSpotSelection(EditorInterface& ui, Vector3& hitpos, int spotIndex)
		: UISelection(ui, hitpos), spotIndex(spotIndex) {}

	virtual CKGroup* squadGroup() = 0;
	virtual CKChoreoKey* choreoKey() = 0;
	virtual Matrix squadMatrix() = 0;

	Matrix getTransform() override {
		auto& spot = choreoKey()->slots[spotIndex];
		Matrix mRot = Matrix::getIdentity();
		Vector3 v1 = spot.direction.normal();
		Vector3 v3 = v1.cross(Vector3(0.0f, 1.0f, 0.0f));
		const Vector3& v4 = spot.position;
		std::tie(mRot._11, mRot._12, mRot._13) = std::tie(v1.x, v1.y, v1.z);
		std::tie(mRot._31, mRot._32, mRot._33) = std::tie(v3.x, v3.y, v3.z);
		std::tie(mRot._41, mRot._42, mRot._43) = std::tie(v4.x, v4.y, v4.z);
		return mRot * squadMatrix();
	}
	void setTransform(const Matrix &mat) override {
		Matrix inv = squadMatrix().getInverse4x4();
		Matrix spotMat = mat * inv;
		auto& spot = choreoKey()->slots[spotIndex];
		spot.position = spotMat.getTranslationVector();
		spot.direction = Vector3(spotMat._11, spotMat._12, spotMat._13);
	}

	void duplicate() override {
		if (!hasTransform()) return;
		auto& slots = choreoKey()->slots;
		slots.push_back(slots[spotIndex]);
	}
	bool remove() override {
		if (!hasTransform()) return false;
		auto& slots = choreoKey()->slots;
		slots.erase(slots.begin() + spotIndex);
		return true;
	}
	std::string getInfo() override {
		auto* squad = squadGroup();
		return fmt::format("Choreo spot {} from Squad {}", spotIndex, squad ? ui.kenv.getObjectName(squad) : "removed");
	}
	void onDetails() override { onSelected(); ui.wndShowSquads = true; }
};

struct X1ChoreoSpotSelection : BaseChoreoSpotSelection {
	static const int ID = 5;

	KWeakRef<CKGrpSquadEnemy> squad;

	X1ChoreoSpotSelection(EditorInterface& ui, Vector3& hitpos, CKGrpSquadEnemy* squad, int spotIndex)
		: BaseChoreoSpotSelection(ui, hitpos, spotIndex), squad(squad) {}

	CKGroup* squadGroup() override { return squad.get(); }
	CKChoreoKey* choreoKey() override { return squad->choreoKeys[ui.showingChoreoKey].get(); }
	Matrix squadMatrix() override { return squad->mat1; }

	int getTypeID() override { return ID; }
	bool hasTransform() override {
		if (!squad) return false;
		if (ui.showingChoreoKey < 0 || ui.showingChoreoKey >= (int)squad->choreoKeys.size()) return false;
		if (spotIndex < 0 || spotIndex >= (int)squad->choreoKeys[ui.showingChoreoKey]->slots.size()) return false;
		return true;
	}
	void onSelected() override { ui.selectedSquad = squad; }
};

struct X2ChoreoSpotSelection : BaseChoreoSpotSelection {
	static const int ID = 205;

	KWeakRef<CKGrpSquadX2> squad;

	X2ChoreoSpotSelection(EditorInterface& ui, Vector3& hitpos, CKGrpSquadX2* squad, int spotIndex)
		: BaseChoreoSpotSelection(ui, hitpos, spotIndex), squad(squad) {}

	CKGroup* squadGroup() override { return squad.get(); }
	CKChoreoKey* choreoKey() override { return squad->phases[ui.showingChoreography].choreography->keys[ui.showingChoreoKey].get(); }
	Matrix squadMatrix() override {
		Matrix mat = squad->phases[ui.showingChoreography].mat;
		mat._14 = mat._24 = mat._34 = 0.0f;
		mat._44 = 1.0f;
		return mat;
	}

	int getTypeID() override { return ID; }
	bool hasTransform() override {
		if (!squad) return false;
		if (ui.showingChoreography < 0 || ui.showingChoreography >= (int)squad->phases.size()) return false;
		auto& phase = squad->phases[ui.showingChoreography];
		if (ui.showingChoreoKey < 0 || ui.showingChoreoKey >= (int)phase.choreography->keys.size()) return false;
		if (spotIndex < 0 || spotIndex >= (int)phase.choreography->keys[ui.showingChoreoKey]->slots.size()) return false;
		return true;
	}
	void onSelected() override {
		ui.selectedX2Squad = squad;
		if (ui.shell && squad) ui.picked = squad->parentGroup.get();
	}
};

struct MarkerSelection : UISelection {
	static const int ID = 6;

	int markerIndex;

	MarkerSelection(EditorInterface &ui, Vector3 &hitpos, int markerIndex) : UISelection(ui, hitpos), markerIndex(markerIndex) {}

	CKSrvMarker::Marker* getMarker() const {
		auto* srvMarker = ui.kenv.levelObjects.getFirst<CKSrvMarker>();
		if (!srvMarker || srvMarker->lists.empty()) return nullptr;
		auto& list = srvMarker->lists[0];
		if (markerIndex >= 0 && markerIndex < list.size())
			return &list[markerIndex];
		return nullptr;
	}

	int getTypeID() override { return ID; }
	bool hasTransform() override { return getMarker() != nullptr; }
	Matrix getTransform() override {
		auto* marker = getMarker();
		return Matrix::getRotationYMatrix(decode8bitAngle(marker->orientation1)) * Matrix::getTranslationMatrix(marker->position);
	}
	void setTransform(const Matrix &mat) override {
		auto* marker = getMarker();
		marker->position = mat.getTranslationVector();
		const float angle = std::atan2(mat._31, mat._11);
		marker->orientation1 = (uint8_t)std::round(angle * 128.0f / std::numbers::pi);
		marker->orientation2 = 0;
	}
	void onSelected() override { ui.selectedMarkerIndex = markerIndex; }
	std::string getInfo() override {
		auto* marker = getMarker();
		return fmt::format("Marker {}: {}", markerIndex, marker ? marker->name : "OOB");
	}
	void onDetails() override { onSelected(); ui.wndShowMarkers = true; }
};

struct HkLightSelection : UISelection {
	static const int ID = 7;

	CKGrpLight* grpLight;
	int lightIndex;

	HkLightSelection(EditorInterface& ui, Vector3& hitpos, CKGrpLight* grpLight, int lightIndex) : UISelection(ui, hitpos), grpLight(grpLight), lightIndex(lightIndex) {}

	Vector3& position() { return grpLight->node->cast<CNode>()->geometry->cast<CKParticleGeometry>()->pgPoints[lightIndex]; }
	CKHook* getHook() {
		int i = 0;
		for (CKHook* hook = grpLight->childHook.get(); hook; hook = hook->next.get()) {
			if (i++ == lightIndex) {
				return hook;
			}
		}
		return nullptr;
	}

	int getTypeID() override { return ID; }
	bool hasTransform() override { return true; }
	Matrix getTransform() override { return Matrix::getTranslationMatrix(position()); }
	void setTransform(const Matrix& mat) override { position() = mat.getTranslationVector(); }
	void onSelected() override {
		if (CKHook* hook = getHook()) {
			ui.selectedHook = hook;
			ui.picked = hook;
			ui.viewGroupInsteadOfHook = false;
		}
	}
	std::string getInfo() override {
		if (CKHook* hook = getHook()) {
			return fmt::format("Light Hook {} ({})", ui.kenv.getObjectName(hook), lightIndex);
		}
		return "Light Hook ???";
	}
	void onDetails() override { onSelected(); ui.wndShowHooks = true; }
};

struct X1DetectorSelection : UISelection {
	static const int ID = 8;
	enum ShapeType {
		BOUNDINGBOX = 0,
		SPHERE = 1,
		RECTANGLE = 2,
	};
	ShapeType type;
	size_t index;
	Vector3 bbCenter, bbHalf;
	X1DetectorSelection(EditorInterface& ui, Vector3& hitpos, ShapeType type, size_t index) : UISelection(ui, hitpos), type(type), index(index) {}
	CKSrvDetector* getSrvDetector() { return ui.kenv.levelObjects.getFirst<CKSrvDetector>(); }
	Vector3& position() {
		CKSrvDetector* srvDetector = getSrvDetector();
		if (type == BOUNDINGBOX)
			return bbCenter;
		else if (type == SPHERE)
			return srvDetector->spheres[index].center;
		else if (type == RECTANGLE)
			return srvDetector->rectangles[index].center;
		return bbCenter;
	}

	int getTypeID() override { return ID; }
	bool hasTransform() override {
		CKSrvDetector* srvDetector = getSrvDetector();
		size_t counts[3] = { srvDetector->aaBoundingBoxes.size(), srvDetector->spheres.size(), srvDetector->rectangles.size() };
		return index >= 0 && index < counts[type];
	}
	Matrix getTransform() override {
		if (type == BOUNDINGBOX) {
			auto& bb = getSrvDetector()->aaBoundingBoxes[index];
			bbCenter = (bb.highCorner + bb.lowCorner) * 0.5f;
			bbHalf = (bb.highCorner - bb.lowCorner) * 0.5f;
		}
		return Matrix::getTranslationMatrix(position());
	}
	void setTransform(const Matrix& mat) override {
		position() = mat.getTranslationVector();
		if (type == BOUNDINGBOX) {
			auto& bb = getSrvDetector()->aaBoundingBoxes[index];
			bb.highCorner = bbCenter + bbHalf;
			bb.lowCorner = bbCenter - bbHalf;
		}
	}
	void onSelected() override {
		ui.selectedShapeType = type;
		ui.selectedShapeIndex = index;
	}
	std::string getInfo() override {
		CKSrvDetector* srvDetector = getSrvDetector();
		if (type == BOUNDINGBOX)
			return "Box Detector " + srvDetector->aabbNames[index];
		else if (type == SPHERE)
			return "Sphere Detector " + srvDetector->sphNames[index];
		else if (type == RECTANGLE)
			return "Rectangle Detector " + srvDetector->rectNames[index];
		return "Unknown Detector";
	}
	void onDetails() override { onSelected(); ui.wndShowDetectors = true; }
};

struct X2DetectorSelection : UISelection {
	static const int ID = 9;

	KWeakRef<CMultiGeometryBasic> geometry;
	KWeakRef<CKDetectorBase> detector;
	Vector3 bbCenter, bbHalf;

	X2DetectorSelection(EditorInterface& ui, Vector3& hitpos, CMultiGeometryBasic* geometry, CKDetectorBase* detector) :
		UISelection(ui, hitpos), geometry(geometry), detector(detector) {}
	Vector3& position() {
		if (std::holds_alternative<AABoundingBox>(geometry->mgShape))
			return bbCenter;
		else if (auto* sphere = std::get_if<BoundingSphere>(&geometry->mgShape))
			return sphere->center;
		else if (auto* rect = std::get_if<AARectangle>(&geometry->mgShape))
			return rect->center;
		return bbCenter;
	}

	int getTypeID() override { return ID; }
	bool hasTransform() override {
		return geometry.get() != nullptr;
	}
	Matrix getTransform() override {
		if (auto* bb = std::get_if<AABoundingBox>(&geometry->mgShape)) {
			bbCenter = (bb->highCorner + bb->lowCorner) * 0.5f;
			bbHalf = (bb->highCorner - bb->lowCorner) * 0.5f;
		}
		return Matrix::getTranslationMatrix(position());
	}
	void setTransform(const Matrix& mat) override {
		position() = mat.getTranslationVector();
		if (auto* bb = std::get_if<AABoundingBox>(&geometry->mgShape)) {
			bb->highCorner = bbCenter + bbHalf;
			bb->lowCorner = bbCenter - bbHalf;
		}
	}
	void onSelected() override {
		ui.selectedX2Detector = detector;
		if (ui.shell) ui.picked = detector.get();
	}
	std::string getInfo() override {
		std::string name = ui.kenv.getObjectName(geometry.get());
		if (geometry->mgShape.index() == 0)
			return "Box Detector " + name;
		else if (geometry->mgShape.index() == 1)
			return "Sphere Detector " + name;
		else if (geometry->mgShape.index() == 2)
			return "Rectangle Detector " + name;
		return "Unknown Detector " + name;
	}
	void onDetails() override { onSelected(); ui.wndShowDetectors = true; }
	bool remove() override {
		if (ui.shell && detector) ui.shell->removeDetectorAsked(ui, detector.get());
		return false;	// the shell asks first
	}
};

EditorInterface::EditorInterface(KEnvironment & kenv, Window * window, Renderer * gfx, const std::string & gameModule)
	: kenv(kenv), g_window(window), gfx(gfx), protexdict(gfx), progeocache(gfx), gndmdlcache(gfx),
	launcher(gameModule, kenv.outGamePath, kenv.version)
{
	lastFpsTime = SDL_GetTicks() / 1000;

	auto loadModel = [](const char *fn) {
		auto clp = std::make_unique<RwClump>();
		File *dff = GetResourceFile(fn);
		rwCheckHeader(dff, 0x10);
		clp->deserialize(dff);
		delete dff;
		return clp;
	};

	auto origRwVer = HeaderWriter::rwver; // backup Renderware vesion
	sphereModel = loadModel("sphere.dff");
	swordModel = loadModel("sword.dff");
	spawnStarModel = loadModel("SpawnStar.dff");

	HeaderWriter::rwver = origRwVer;

	g_encyclo.setKVersion(kenv.version);
	g_encyclo.window = g_window;
}

EditorInterface::~EditorInterface() = default;

void EditorInterface::prepareLevelGfx()
{
	picked = nullptr;
	++levelLoads;
	resetShownSectors();
	if (kenv.hasClass<CTextureDictionary>()) {
		protexdict.reset(kenv.levelObjects.getObject<CTextureDictionary>(0));
		str_protexdicts.clear();
		str_protexdicts.reserve((size_t)kenv.numSectors);
		for (int i = 0; i < (int)kenv.numSectors; i++) {
			ProTexDict strptd(gfx, kenv.sectorObjects[i].getObject<CTextureDictionary>(0));
			strptd._next = &protexdict;
			str_protexdicts.push_back(std::move(strptd));
			//printf("should be zero: %i\n", strptd.dict.size());
		}
	}
	nodeCloneIndexMap.clear();
	cloneSet.clear();
	if (kenv.hasClass<CCloneManager>()) {
		if (CCloneManager* cloneMgr = kenv.levelObjects.getFirst<CCloneManager>()) {
			if (cloneMgr->_numClones > 0) {
				for (int i = 0; i < (int)cloneMgr->_clones.size(); i++)
					nodeCloneIndexMap.insert({ cloneMgr->_clones[i].get(), i });
				for (auto& dong : cloneMgr->_team.dongs)
					cloneSet.insert(dong.bongs);
			}
		}
	}
}

// Directions of the camera: right, up, forward
static std::array<Vector3, 3> cameraAxes(const Camera& camera)
{
	const Vector3 forward = camera.direction.normal();
	const Vector3 right = Vector3(-std::cos(camera.orientation.y), 0.0f, -std::sin(camera.orientation.y));
	return { right, right.cross(forward), forward };
}

bool EditorInterface::isInCrosshair(const Vector3& point) const
{
	const Matrix& m = camera.sceneMatrix;
	const float w = point.x * m._14 + point.y * m._24 + point.z * m._34 + m._44;
	if (w <= 0.0f)
		return false;
	const float x = (point.x * m._11 + point.y * m._21 + point.z * m._31 + m._41) / w * 0.5f * g_window->getWidth();
	const float y = (point.x * m._12 + point.y * m._22 + point.z * m._32 + m._42) / w * 0.5f * g_window->getHeight();
	return std::abs(x) <= 12.0f && std::abs(y) <= 12.0f;
}

// Holding an object: it stays in front of the camera, close enough to place it, but far enough to see it.
// A click alone moves nothing, only flying or turning takes it along
void EditorInterface::startCarrying(UISelection* selection)
{
	const auto axes = cameraAxes(camera);
	const Vector3 way = selection->getTransform().getTranslationVector() - camera.position;
	carry.active = true;
	carry.moving = false;
	carry.selection = selection;
	carry.startPosition = camera.position;
	carry.startOrientation = camera.orientation;
	carry.offset = Vector3(way.dot(axes[0]), way.dot(axes[1]), way.dot(axes[2]));
	const float radius = selection->getRadius();
	carry.distance = std::min(std::max(radius * 2.5f + 1.0f, 4.0f), std::max(carry.offset.z, 1.0f));
	carry.lastTicks = SDL_GetTicks();
}

void EditorInterface::carrySelection()
{
	const uint32_t now = SDL_GetTicks();
	const float seconds = std::min((now - carry.lastTicks) / 1000.0f, 0.1f);
	carry.lastTicks = now;
	const int wheel = g_window->getMouseWheel();
	if (wheel != 0)
		carry.distance = std::clamp(carry.distance * std::pow(1.15f, (float)wheel), 1.0f, 500.0f);
	if (!carry.moving && wheel == 0 && (camera.position - carry.startPosition).len3() < 0.05f && (camera.orientation - carry.startOrientation).len3() < 0.01f)
		return;
	carry.moving = true;
	// It comes closer within half a second, and otherwise sticks to the camera, no matter how fast that is
	carry.offset += (Vector3(0.0f, 0.0f, carry.distance) - carry.offset) * (1.0f - std::exp(-9.0f * seconds));
	const auto axes = cameraAxes(camera);
	const Vector3 place = camera.position + axes[0] * carry.offset.x + axes[1] * carry.offset.y + axes[2] * carry.offset.z;
	Matrix mat = carry.selection->getTransform();
	mat._41 = place.x;
	mat._42 = place.y;
	mat._43 = place.z;
	carry.selection->setTransform(mat);
}

void EditorInterface::iter()
{
	// FPS Counter
	framesInSecond++;
	uint32_t sec = SDL_GetTicks() / 1000;
	if (sec != lastFpsTime) {
		lastFps = framesInSecond;
		framesInSecond = 0;
		lastFpsTime = sec;
	}

	// Camera update and movement
	static auto lastTicks = SDL_GetTicks();
	const auto nowTicks = SDL_GetTicks();
	camera.aspect = (float)g_window->getWidth() / g_window->getHeight();
	camera.updateMatrix();
	float camspeed = _camspeed * (nowTicks - lastTicks) / 1000.0f;

	// Middle mouse button: camera mode (mouse turns the camera) <-> cursor mode
	if (g_window->getMiddleClicked())
		g_window->setMouseLook(!g_window->isMouseLook());
	else if (g_window->isMouseLook() && g_window->getKeyPressed(SDL_SCANCODE_ESCAPE))
		g_window->setMouseLook(false);

	// Flying as in Minecraft: WASD stay level, Space up, Shift down, double tap forward to go fast
	static constexpr float FAST_FACTOR = 4.0f / 0.7f;	// 120 units per second
	static constexpr uint32_t DOUBLE_TAP_TIME = 300;
	static uint32_t lastForwardTap = 0;
	static bool flyingFast = false;
	const bool forwardDown = g_window->getKeyDown(SDL_SCANCODE_UP) || g_window->getKeyDown(SDL_SCANCODE_W);
	if (g_window->getKeyPressed(SDL_SCANCODE_UP) || g_window->getKeyPressed(SDL_SCANCODE_W)) {
		if (lastForwardTap != 0 && nowTicks - lastForwardTap <= DOUBLE_TAP_TIME)
			flyingFast = true;
		lastForwardTap = nowTicks;
	}
	if (!forwardDown)
		flyingFast = false;
	if (flyingFast)
		camspeed *= FAST_FACTOR;

	const Vector3 camforward(-sin(camera.orientation.y), 0.0f, cos(camera.orientation.y));
	const Vector3 camside = camforward.cross(Vector3(0, 1, 0)).normal();
	CameraKeys keys;
	keys.way = Vector3(0.0f, 0.0f, 0.0f);
	if (forwardDown)
		keys.way += camforward;
	if (g_window->getKeyDown(SDL_SCANCODE_DOWN) || g_window->getKeyDown(SDL_SCANCODE_S))
		keys.way -= camforward;
	if (g_window->getKeyDown(SDL_SCANCODE_RIGHT) || g_window->getKeyDown(SDL_SCANCODE_D))
		keys.way += camside;
	if (g_window->getKeyDown(SDL_SCANCODE_LEFT) || g_window->getKeyDown(SDL_SCANCODE_A))
		keys.way -= camside;
	keys.fast = flyingFast;
	keys.spacePressed = g_window->getKeyPressed(SDL_SCANCODE_SPACE);
	walking = shell && shell->moveCamera(*this, keys, (nowTicks - lastTicks) / 1000.0f);
	if (!walking) {
		camera.position += keys.way * camspeed;
		if (g_window->getKeyDown(SDL_SCANCODE_SPACE))
			camera.position.y += camspeed;
		if (g_window->getKeyDown(SDL_SCANCODE_LSHIFT) || g_window->getKeyDown(SDL_SCANCODE_RSHIFT))
			camera.position.y -= camspeed;
	}
	lastTicks = nowTicks;

	// Camera rotation
	static bool rotating = false;
	static int rotStartX, rotStartY;
	static Vector3 rotOrigOri;
	if (g_window->isMouseLook()) {
		static constexpr float LOOK_SPEED = 0.003f;
		static constexpr float MAX_PITCH = 1.55f;
		camera.orientation.y += g_window->getMouseDeltaX() * LOOK_SPEED;
		camera.orientation.x = std::clamp(camera.orientation.x - g_window->getMouseDeltaY() * LOOK_SPEED, -MAX_PITCH, MAX_PITCH);
		rotating = false;
	}
	else if (g_window->getKeyDown(SDL_SCANCODE_KP_0) || g_window->getMouseDown(SDL_BUTTON_RIGHT)) {
		if (!rotating) {
			rotStartX = g_window->getMouseX();
			rotStartY = g_window->getMouseY();
			rotOrigOri = camera.orientation;
			rotating = true;
			SDL_CaptureMouse(SDL_TRUE);
		}
		int dx = g_window->getMouseX() - rotStartX;
		int dy = g_window->getMouseY() - rotStartY;
		camera.orientation = rotOrigOri + Vector3(-dy * 0.01f, dx*0.01f, 0);
	}
	else {
		rotating = false;
		SDL_CaptureMouse(SDL_FALSE);
	}

	camera.updateMatrix();

	// Mouse ray selection. Letting go of a dragged object must not select another one
	const char* shellTool = shell ? shell->mouseTool() : nullptr;
	const bool resizing = guizmoOperation == 3 && shell && !shellTool && shell->canResize(*this);
	const bool atHandle = resizing && shell->resizeTool(*this);
	if (!shellTool && !atHandle && g_window->getMousePressed(SDL_BUTTON_LEFT) && !(g_window->isMouseLook() && ImGuizmo::IsUsing()) && !carry.active) {
		checkMouseRay();
		if (nearestRayHit) {
			nearestRayHit->onSelected();
		}
		pickedNothing = !picked;
	}

	// Selection operation keys
	if (nearestRayHit) {
		if (g_window->isAltPressed() && g_window->getKeyPressed(SDL_SCANCODE_C)) {
			nearestRayHit->duplicate();
		}
		if (g_window->getKeyPressed(SDL_SCANCODE_DELETE)) {
			bool removed = nearestRayHit->remove();
			if (removed) {
				rayHits.clear();
				nearestRayHit = nullptr;
			}
		}
	}

	// ImGuizmo
	static int gzoperation = ImGuizmo::TRANSLATE;
	if (g_window->getKeyPressed(SDL_SCANCODE_E)) guizmoOperation = 0;
	if (g_window->getKeyPressed(SDL_SCANCODE_R)) guizmoOperation = 1;
	if (g_window->getKeyPressed(SDL_SCANCODE_T)) guizmoOperation = 2;
	if (!ImGuizmo::IsUsing())
		gzoperation = (g_window->isCtrlPressed() || guizmoOperation == 1) ? ImGuizmo::ROTATE : ((guizmoOperation == 2) ? ImGuizmo::SCALE : ImGuizmo::TRANSLATE);

	// In camera mode the crosshair takes the place of the mouse, but only for the gizmo
	static bool crosshairWasDown = false;
	auto& io = ImGui::GetIO();
	const ImVec2 oldMousePos = io.MousePos;
	const bool oldMouseDown = io.MouseDown[0];
	const float oldMouseDuration = io.MouseDownDuration[0];
	const bool crosshairActive = g_window->isMouseLook();
	const bool crosshairPressed = crosshairActive && !crosshairWasDown && g_window->getMouseDown(SDL_BUTTON_LEFT);
	if (crosshairActive) {
		const bool down = g_window->getMouseDown(SDL_BUTTON_LEFT);
		io.MousePos = ImVec2(g_window->getWidth() * 0.5f, g_window->getHeight() * 0.5f);
		io.MouseDown[0] = down;
		io.MouseDownDuration[0] = !down ? -1.0f : (crosshairWasDown ? 1.0f : 0.0f);
		crosshairWasDown = down;
	}
	else
		crosshairWasDown = false;
	ImGuizmo::BeginFrame();
	ImGuizmo::SetRect(0.0f, 0.0f, (float)g_window->getWidth(), (float)g_window->getHeight());

	auto* selection = shellTool || resizing ? nullptr : nearestRayHit;
	const bool canCarry = crosshairActive && io.MouseDown[0] && selection && selection->hasTransform();
	if (carry.active && !(canCarry && carry.selection == selection))
		carry.active = false;
	else if (!carry.active && canCarry && crosshairPressed && gzoperation == ImGuizmo::TRANSLATE && isInCrosshair(selection->getTransform().getTranslationVector()))
		startCarrying(selection);
	if (carry.active) {
		carrySelection();
		// The gizmo is only drawn meanwhile
		io.MousePos = ImVec2(-10000.0f, -10000.0f);
		io.MouseDown[0] = false;
		io.MouseDownDuration[0] = -1.0f;
	}
	if (selection && selection->hasTransform()) {
		static Matrix gzmat = Matrix::getIdentity();
		if (!ImGuizmo::IsUsing() || gzoperation == ImGuizmo::TRANSLATE) {
			gzmat = selection->getTransform();
		}

		Matrix originalMat = gzmat;
		const float snapAngle = 15.0f;
		const float* snap = (gzoperation == ImGuizmo::ROTATE && g_window->isAltPressed()) ? &snapAngle : nullptr;
		ImGuizmo::Manipulate(camera.viewMatrix.v, camera.projMatrix.v, (ImGuizmo::OPERATION)gzoperation, ImGuizmo::WORLD, gzmat.v, nullptr, snap);
		if (gzmat != originalMat)
			selection->setTransform(gzmat);
	}

	if (crosshairActive) {
		io.MousePos = oldMousePos;
		io.MouseDown[0] = oldMouseDown;
		io.MouseDownDuration[0] = oldMouseDuration;

		ImDrawList* draw = ImGui::GetForegroundDrawList(ImGui::GetMainViewport());
		const float cx = std::floor(g_window->getWidth() * 0.5f), cy = std::floor(g_window->getHeight() * 0.5f);
		for (const auto& [size, thickness, color] : { std::tuple(11.0f, 2.0f, IM_COL32(0, 0, 0, 160)), std::tuple(10.0f, 1.0f, IM_COL32(255, 255, 255, 230)) }) {
			draw->AddRectFilled(ImVec2(cx - size, cy - thickness), ImVec2(cx + size, cy + thickness), color);
			draw->AddRectFilled(ImVec2(cx - thickness, cy - size), ImVec2(cx + thickness, cy + size), color);
		}
	}
	{
		const char* help = shellTool ? shellTool : carry.active
			? "HOLDING   Move or turn: take it with you   Mouse wheel: closer or further   Let go of the button: drop it here"
			: walking
			? "WALKING   WASD: walk   2x W: run   Space: jump   2x Space: fly   Middle mouse: cursor or camera"
			: crosshairActive
			? "CAMERA MODE   Middle mouse: cursor   WASD: fly   2x W: fast   Space/Shift: up/down   2x Space: walk   Left click: select   Hold the white dot: carry"
			: "CURSOR MODE   Middle mouse: camera   WASD: fly   2x W: fast   Space/Shift: up/down   2x Space: walk   Right mouse: look around";
		const ImVec2 size = ImGui::CalcTextSize(help);
		const ImVec2 pos((g_window->getWidth() - size.x) * 0.5f, g_window->getHeight() - size.y - 6.0f);
		ImDrawList* draw = ImGui::GetBackgroundDrawList(ImGui::GetMainViewport());
		draw->AddRectFilled(ImVec2(pos.x - 6.0f, pos.y - 3.0f), ImVec2(pos.x + size.x + 6.0f, pos.y + size.y + 3.0f), IM_COL32(0, 0, 0, 140), 3.0f);
		draw->AddText(pos, IM_COL32(255, 255, 255, 220), help);
	}

	// Menu bar

	static bool tbIconsLoaded = false;
	static texture_t tbTexture = nullptr;
	static texture_t helpTexture = nullptr;
	if (!tbIconsLoaded) {
		auto [ptr, siz] = GetResourceContent("ToolbarIcons.png");
		Image img = Image::loadFromMemory(ptr, siz);
		tbTexture = gfx->createTexture(img);
		std::tie(ptr, siz) = GetResourceContent("HelpMarker.png");
		img = Image::loadFromMemory(ptr, siz);
		helpTexture = gfx->createTexture(img);
		tbIconsLoaded = true;
	}

	ImGui::BeginMainMenuBar();
	static bool toolbarCollapsed = false;
	static float toolbarIconSize = 48.0f;
	if (ImGui::ArrowButton("ToolbarCollapse", toolbarCollapsed ? ImGuiDir_Right : ImGuiDir_Down))
		toolbarCollapsed = !toolbarCollapsed;
	if (ImGui::IsItemHovered())
		ImGui::SetTooltip("%s toolbar", toolbarCollapsed ? "Show" : "Hide");
	ImVec2 respos = ImGui::GetCursorScreenPos();
	float reslen = ImGui::GetFrameHeight();
	if (ImGui::Button("##ToolbarResizeIcons", ImVec2(reslen, reslen)))
		toolbarIconSize = (toolbarIconSize >= 48.0f) ? 32.0f : 48.0f;
	if (ImGui::IsItemHovered())
		ImGui::SetTooltip("Resize toolbar icons");
	ImGui::GetWindowDrawList()->AddCircleFilled(ImVec2(respos.x + reslen * 0.5f, respos.y + reslen * 0.5f), reslen * ((toolbarIconSize >= 48.0f) ? 0.35f : 0.2f), -1);
	ImGui::Spacing();
	if (shell)
		ImGui::Text("%s, FPS: %i", shell->title(), lastFps);
	else
#ifdef XEC_APPVEYOR
	ImGui::Text("XXL Editor v" XEC_APPVEYOR " (" __DATE__ ") by AdrienTD, FPS %i", lastFps);
#else
	ImGui::Text("XXL Editor Development version, by AdrienTD, FPS: %i", lastFps);
#endif
	const char* needhelp = "Need help?";
	ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - 13 - ImGui::CalcTextSize(needhelp).x - ImGui::GetStyle().ItemSpacing.x);
	ImGui::SetCursorPosY(ImGui::GetCursorPosY() + ImGui::GetStyle().ItemInnerSpacing.y);
	ImGui::Image(helpTexture, ImVec2(13, 13));
	ImGui::SetCursorPosY(ImGui::GetCursorPosY() + ImGui::GetStyle().ItemInnerSpacing.y);
	ImGui::TextLinkOpenURL(needhelp, "https://github.com/AdrienTD/XXL-Editor/wiki");
	ImGui::EndMainMenuBar();

	// Toolbar

	static int windowOpenCounter = -1;

	float BUTTON_SIZE = toolbarIconSize;
	static constexpr float CATEGORY_SEPARATION = 3.0f;
	static constexpr int TEX_ICONS_PER_ROW = 5;

	auto toolbarButton = [&](const char* title, bool* wndShowBoolean, int tid, const char* description = nullptr) {
		ImGui::PushID(title);
		bool pushed = *wndShowBoolean;
		if (pushed)
			ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
		float tx = (float)(tid % TEX_ICONS_PER_ROW) / (float)TEX_ICONS_PER_ROW;
		float ty = (float)(tid / TEX_ICONS_PER_ROW) / (float)TEX_ICONS_PER_ROW;
		constexpr float delta = 1.0f / (float)TEX_ICONS_PER_ROW;
		if (ImGui::ImageButton("button", tbTexture, ImVec2(BUTTON_SIZE, BUTTON_SIZE), ImVec2(tx, ty), ImVec2(tx + delta, ty + delta))) {
			*wndShowBoolean = !*wndShowBoolean;
			if(*wndShowBoolean)
				windowOpenCounter = (windowOpenCounter + 1) & 3;
			else
				windowOpenCounter = (windowOpenCounter - 1) & 3;
		}
		if (ImGui::IsItemHovered()) {
			ImGui::BeginTooltip();
			float x = ImGui::GetCursorPosX();
			ImGui::TextUnformatted(title);
			ImGui::SameLine(x + 1.0f);
			ImGui::TextUnformatted(title);
			ImGui::TextUnformatted(description);
			ImGui::EndTooltip();
		}
		if (pushed)
			ImGui::PopStyleColor();
		ImGui::PopID();
		ImGui::SameLine(0.0f, 2.0f);
	};
	auto toolbarSeparator = [&]() {
		ImVec2 pos = ImGui::GetCursorScreenPos();
		ImGui::Dummy(ImVec2(CATEGORY_SEPARATION, 1.0f));
		ImGui::SameLine(0.0f, 2.0f);
		const float x = std::floor(pos.x + CATEGORY_SEPARATION / 2.0f);
		ImGui::GetWindowDrawList()->AddLine(ImVec2(x, pos.y), ImVec2(x, pos.y + BUTTON_SIZE + 4.0f + ImGui::GetTextLineHeightWithSpacing()), 0xFFFFFFFF);
	};
	const char* groupTitle = nullptr;
	float groupStartX = 0.0f;
	auto toolbarGroupStart = [&](const char* title) {
		ImGui::BeginGroup();
		groupTitle = title;
		groupStartX = ImGui::GetCursorPosX();
	};
	auto toolbarGroupEnd = [&]() {
		float groupEndX = ImGui::GetCursorPosX() - ImGui::GetStyle().ItemSpacing.x;
		float len = ImGui::CalcTextSize(groupTitle).x;
		ImGui::NewLine();
		ImGui::SetCursorPosX(groupStartX + std::round((groupEndX - groupStartX) * 0.5f - len * 0.5f));
		ImGui::TextUnformatted(groupTitle);
		ImGui::EndGroup();
		ImGui::SameLine(0.0f, 0.0f);
	};
	if (!toolbarCollapsed) {
		ImVec2 minCorner = ImVec2(0.0f, ImGui::GetTextLineHeightWithSpacing() + 2.0f);
		ImVec2 tbSize = ImVec2((float)g_window->getWidth(), BUTTON_SIZE + 16.0f + ImGui::GetTextLineHeightWithSpacing());
		ImVec2 maxCorner = ImVec2(minCorner.x + tbSize.x, minCorner.y + tbSize.y);
		ImGui::SetNextWindowViewport(ImGui::GetMainViewport()->ID);
		ImGui::SetNextWindowPos(minCorner, ImGuiCond_Always);
		ImGui::SetNextWindowSize(tbSize, ImGuiCond_Always);
		ImVec4 bgndcolor = ImGui::GetStyleColorVec4(ImGuiCol_MenuBarBg);
		bgndcolor.x *= 0.7f; bgndcolor.y *= 0.7f; bgndcolor.z *= 0.7f; bgndcolor.w = 240.0f / 255.0f;
		ImGui::PushStyleColor(ImGuiCol_WindowBg, bgndcolor);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
		ImGui::Begin("Toolbar", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoScrollWithMouse /* | ImGuiWindowFlags_NoBackground*/);
		ImGui::PopStyleVar(1);
		ImGui::PopStyleColor(1);
		ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(2.0f, 2.0f));
		if (shell)
			shell->toolbar(*this, ToolbarTools{ toolbarButton, toolbarGroupStart, toolbarGroupEnd, toolbarSeparator });
		else {
		toolbarGroupStart("General");
		toolbarButton("Main", &wndShowMain, 0, "Load and save level, manage the camera and view");
		toolbarButton("Scene graph", &wndShowSceneGraph, 1, "View the Scene Graph and manipulate the Scene Nodes\n - Add new scene nodes\n - Import/export of rendered geometry");
		toolbarButton("Beacons", &wndShowBeacons, 2, "Manage beacons\nBeacons are 3D points used to position objects such as:\nbonuses, crates, respawn points, merchant, ...");
		toolbarButton("Grounds", &wndShowGrounds, 3, "Manage the Grounds in the sectors\nGrounds are 3D collision models that indicate where entities\nsuch as heroes and enemies can stand and walk on.\nThey also include walls that prevent heroes to pass through.");
		toolbarButton("Pathfinding", &wndShowPathfinding, 4, "Manipulate the pathfinding grids and cells.\nPathfinding is used to guide AI-controlled heroes and enemies through the world\nwhile preventing them to access undesired areas such as walls\nusing some form of A* algorithm.");
		if (kenv.version <= kenv.KVERSION_XXL2)
			toolbarButton("Level properties", &wndShowLevel, 17, "Edit the properties of the current level, such as:\n - Set Asterix spawning position\n - Add new sector\n - Sky color\n - ...");
		toolbarGroupEnd();
		toolbarSeparator();
		toolbarGroupStart("Scripting");
		if (kenv.hasClass<CKGroupRoot>())
			toolbarButton("Hooks", &wndShowHooks, 5, "Manipulate the hooks\nHooks are attached to Scene Nodes and handle their behaviours\n(similar to adding a Component to a GameObject/Actor in Unity/Unreal)");
		if (kenv.hasClass<CKGrpSquadEnemy>() || kenv.hasClass<CKGrpSquadX2>())
			toolbarButton("Squads", &wndShowSquads, 6, "Manipulate the squads and its enemies.\nSquads are groups of enemies, represented by giant swords.");
		//toolbarSeparator();
		if (kenv.version <= kenv.KVERSION_XXL1) {
			toolbarButton("Events", &wndShowEvents, 7, "Manipulate the scripting events.");
		}
		else {
			toolbarButton("Triggers", &wndShowTriggers, 7, "Manipulate the scripting triggers.");
			toolbarButton("Counters", &wndShowCounters, 21, "Manipulate the integer counters and the timers used in scripting.\nInteger counters are variables that can store numbers,\nand on which triggers can be set when reaching a value.\nTimers can be used to trigger events after a time period.");
		}
		toolbarButton("Detectors", &wndShowDetectors, 8, "Manipulate the detectors.\nDetectors are shapes that trigger events when entered.");
		if (kenv.version <= kenv.KVERSION_XXL1)
			toolbarButton("Markers", &wndShowMarkers, 9, "Manipulate the markers.\nMarkers are points in the level that can be used in scripting.");
		toolbarButton("Lines", &wndShowLines, 10, "Manipulate lines used in scripting and mechanisms.");
		toolbarGroupEnd();
		//toolbarSeparator();
		//toolbarButton("Collision", &wndShowCollision, "Show the collisions registered between bounding shape nodes\n(for debugging purposes)");
		toolbarSeparator();
		toolbarGroupStart("Assets");
		toolbarButton("Textures", &wndShowTextures, 11, "Manage the textures used by the models as well as the interface\nin this level and its sectors.");
		toolbarButton("Clones", &wndShowClones, 12, "Show the geometries that are clones,\nreused by multiple clone nodes (bonuses, enemies, etc.).");
		toolbarButton("Animation viewer", &wndShowAnimViewer, 24, "View animations on a model.");
		toolbarButton("Sounds", &wndShowSounds, 13, "Manage the sounds used in this level and its sectors.");
		toolbarButton("Music", &wndShowMusic, 22, "Manage the music streams and the playlists.");
		toolbarGroupEnd();
		toolbarSeparator();
		toolbarGroupStart("Cutscenes");
		toolbarButton("Cameras", &wndShowCamera, 20, "Manage the cameras used in-game and in cutscenes.");
		toolbarButton("Cinematics", &wndShowCinematic, 19, "Manage the cutscenes.");
		toolbarButton("Sekens", &wndShowSekens, 23, "Manage the sequences which are mainly used for speech dialogues.");
		toolbarGroupEnd();
		toolbarSeparator();
		toolbarGroupStart("Misc");
		toolbarButton("Localization", &wndShowLocale, 14, "Add/Modify language text and fonts in the game.");
		toolbarButton("Objects", &wndShowObjects, 15, "Show a list of all objects (Kal class instances) in the level and sectors.");
		bool openMisc = false;
		toolbarButton("Misc", &openMisc, 16, "Access to debugging and incomplete features that are not recommended to be used.");
		toolbarButton("Information", &wndShowAbout, 18, "Display information about the editor\nand links to documentation and updates.");
		if (openMisc)
			ImGui::OpenPopup("MiscWindowsMenu");
		if (ImGui::BeginPopup("MiscWindowsMenu")) {
			ImGui::MenuItem("Collision", nullptr, &wndShowCollision);
			ImGui::MenuItem("Object inspector", nullptr, &wndShowObjInspector);
			ImGui::MenuItem("Misc", nullptr, &wndShowMisc);
			ImGui::EndPopup();
		}
		toolbarGroupEnd();
		}
		ImGui::PopStyleVar();
		ImGui::End();
	}

	//ImGui::DockSpaceOverViewport(nullptr, ImGuiDockNodeFlags_PassthruCentralNode);

	auto igwindow = [this](const char *name, bool *flag, void(*func)(EditorInterface *ui), ImVec2 initPos = ImVec2(360.0f, 105.0f), ImVec2 initSize = ImVec2(500.0f, 500.0f)) {
		if (*flag) {
			float counter = (float)std::max(0, windowOpenCounter);
			ImVec2 demoPos = { initPos.x + counter * 20.0f, initPos.y + counter * 20.0f };
			ImGui::SetNextWindowPos(demoPos, ImGuiCond_FirstUseEver);
			ImGui::SetNextWindowSize(initSize, ImGuiCond_FirstUseEver);
			if (ImGui::Begin(name, flag))
				func(this);
			ImGui::End();
		}
	};
	igwindow("Main", &wndShowMain, [](EditorInterface *ui) { ui->IGMain(); }, ImVec2(7.0f, 105.0f), ImVec2(340.0f, 570.0f));
	if (kenv.hasClass<CTextureDictionary>())
		igwindow("Textures", &wndShowTextures, [](EditorInterface *ui) { IGTextureEditor(*ui); });
	if (kenv.hasClass<CCloneManager>())
		igwindow("Clones", &wndShowClones, [](EditorInterface *ui) { IGCloneEditor(*ui); });
	if (kenv.hasClass<CSGSectorRoot>())
		igwindow("Scene graph", &wndShowSceneGraph, [](EditorInterface* ui) { IGSceneNodeEditor(*ui); });
	if (kenv.hasClass<CKBeaconKluster>())
		igwindow("Beacons", &wndShowBeacons, [](EditorInterface *ui) { IGBeaconEditor(*ui); });
	if (kenv.hasClass<CKMeshKluster>())
		igwindow("Grounds", &wndShowGrounds, [](EditorInterface *ui) { IGGroundEditor(*ui); });
	if (kenv.hasClass<CKSrvEvent>())
		igwindow("Events", &wndShowEvents, [](EditorInterface *ui) { IGEventEditor(*ui); });
	if (kenv.hasClass<CKSrvTrigger>())
		igwindow("Triggers", &wndShowTriggers, [](EditorInterface *ui) { IGTriggerEditor(*ui); });
	if (kenv.hasClass<CKSoundDictionary>())
		igwindow("Sounds", &wndShowSounds, [](EditorInterface *ui) { IGSoundEditor(*ui); });
	if (kenv.hasClass<CKGrpEnemy>() || (kenv.version >= kenv.KVERSION_XXL2 && kenv.hasClass<CKGrpSquadX2>()))
		igwindow("Squads", &wndShowSquads, [](EditorInterface* ui) { if (ui->kenv.version >= KEnvironment::KVERSION_XXL2) IGSquadEditorXXL2Plus(*ui); else IGSquadEditorXXL1(*ui); });
	if (kenv.hasClass<CKGroupRoot>())
		igwindow("Hooks", &wndShowHooks, [](EditorInterface *ui) { IGHookEditor(*ui); });
	if (kenv.hasClass<CKSrvPathFinding>())
		igwindow("Pathfinding", &wndShowPathfinding, [](EditorInterface *ui) { IGPathfindingEditor(*ui); });
	if (kenv.hasClass<CKSrvMarker>())
		igwindow("Markers", &wndShowMarkers, [](EditorInterface *ui) { IGMarkerEditor(*ui); });
	if (kenv.hasClass<CKSrvDetector>())
		igwindow("Detectors", &wndShowDetectors, [](EditorInterface *ui) { IGDetectorEditorXXL1(*ui); });
	if (kenv.hasClass<CKSectorDetector>())
		igwindow("X2 Detectors", &wndShowDetectors, [](EditorInterface* ui) { IGDetectorEditorXXL2Plus(*ui); });
	if (kenv.hasClass<CKSrvCinematic>())
		igwindow("Cinematic", &wndShowCinematic, [](EditorInterface *ui) { IGCinematicEditor(*ui); });
	if (kenv.hasClass<CKSrvCollision>())
		igwindow("Collision", &wndShowCollision, [](EditorInterface *ui) { IGCollisionEditor(*ui); });
	if (kenv.hasClass<CKLine>())
		igwindow("Lines", &wndShowLines, [](EditorInterface* ui) { IGLineEditor(*ui); });
	igwindow("Localization", &wndShowLocale, [](EditorInterface *ui) { ui->IGLocaleEditor(); });
	igwindow("Objects", &wndShowObjects, [](EditorInterface *ui) { IGObjectList(*ui); });
	igwindow("Level", &wndShowLevel, [](EditorInterface* ui) { IGLevelInfoEditor(*ui); });
	igwindow("Misc", &wndShowMisc, [](EditorInterface *ui) { IGMisc(*ui); });
	igwindow("About", &wndShowAbout, [](EditorInterface* ui) { IGAbout(*ui); });
	if (kenv.hasClass<CKSrvCamera>())
		igwindow("Camera", &wndShowCamera, [](EditorInterface* ui) { IGCameraEditor(*ui); });
	if (kenv.hasClass<CKSrvCounter>())
		igwindow("Counters", &wndShowCounters, [](EditorInterface* ui) { IGCounterEditor(*ui); });
	igwindow("Music", &wndShowMusic, [](EditorInterface* ui) {IGMusicEditor(*ui); });
	if (kenv.hasClass<CKSrvSekensor>() && kenv.hasClass<CKSekens>())
		igwindow("Sekens (dialogue)", &wndShowSekens, [](EditorInterface* ui) { IGSekensEditor(*ui); });
	igwindow("Object inspector", &wndShowObjInspector, [](EditorInterface* ui) { IGObjectInspector(*ui); });
	igwindow("Animation viewer", &wndShowAnimViewer, [](EditorInterface* ui) { IGAnimationViewer(*ui); });
	if (shell)
		shell->windows(*this);

#ifndef XEC_RELEASE
	if (showImGuiDemo)
		ImGui::ShowDemoWindow(&showImGuiDemo);
#endif
}

static void showWindow(const char* name, bool& flag)
{
	flag = true;
	ImGui::SetWindowCollapsed(name, false);
	ImGui::SetWindowFocus(name);
}

void EditorInterface::goToHook(CKHook* hook)
{
	selectedHook = hook;
	picked = hook;
	viewGroupInsteadOfHook = false;
	jumpToHook = true;
	showWindow("Hooks", wndShowHooks);
}

void EditorInterface::goToGroup(CKGroup* group)
{
	selectedGroup = group;
	picked = group;
	viewGroupInsteadOfHook = true;
	jumpToHook = true;
	showWindow("Hooks", wndShowHooks);
}

void EditorInterface::goToTrigger(CKTrigger* trigger)
{
	selectedTrigger = trigger;
	picked = trigger;
	jumpToTrigger = true;
	showWindow("Triggers", wndShowTriggers);
}

int EditorInterface::sectorOfNode(CKSceneNode* node)
{
	while (node && !node->isSubclassOf<CSGSectorRoot>())
		node = node->parent.get();
	for (int s = 0; node && s < (int)kenv.numSectors; ++s)
		if (kenv.sectorObjects[s].getFirst<CSGSectorRoot>() == node)
			return s + 1;
	return 0;
}

void EditorInterface::showOnlySector(int sector)
{
	shownSectors.assign(kenv.numSectors + 1, false);
	if (sector >= 0 && sector < (int)shownSectors.size())
		shownSectors[sector] = true;
}

// After loading: loading the same level again keeps the choice
void EditorInterface::resetShownSectors()
{
	if (shownSectorsLevel == levelNum && shownSectors.size() == kenv.numSectors + 1)
		return;
	shownSectorsLevel = levelNum;
	if (kenv.version == KEnvironment::KVERSION_ARTHUR)
		showOnlySector(1);
	else
		shownSectors.assign(kenv.numSectors + 1, true);
}

void EditorInterface::moveHook(CKHook* hook, const Matrix& place)
{
	CKSceneNode* node = hook->node.get();
	const Matrix before = node->getGlobalMatrix();
	const Matrix local = node->parent ? place * node->parent->getGlobalMatrix().getInverse4x3() : place;
	for (int i = 0; i < 4; ++i)
		for (int j = 0; j < 3; ++j)
			node->transform.m[i][j] = local.m[i][j];
	moveGroundsOfHook(hook, before);
}

void EditorInterface::selectDetector(CKDetectorBase* detector)
{
	rayHits.clear();
	Vector3 position(0.0f, 0.0f, 0.0f);
	rayHits.push_back(std::make_unique<X2DetectorSelection>(*this, position, detector->dbGeometry.get(), detector));
	nearestRayHit = rayHits.back().get();
	nearestRayHit->hitPosition = nearestRayHit->getTransform().getTranslationVector();
	nearestRayHit->onSelected();
}

void EditorInterface::selectBeacon(int sectorIndex, int klusterIndex, int handlerIndex, int beaconIndex)
{
	rayHits.clear();
	Vector3 position(0.0f, 0.0f, 0.0f);
	rayHits.push_back(std::make_unique<BeaconSelection>(*this, position, sectorIndex, klusterIndex, handlerIndex, beaconIndex));
	nearestRayHit = rayHits.back().get();
	if (nearestRayHit->hasTransform())
		nearestRayHit->hitPosition = nearestRayHit->getTransform().getTranslationVector();
	nearestRayHit->onSelected();
}

// A platform knows its place, its turn and its way by itself: the game puts the model there
static void movePlatform(GameX2::CKHkPlatform* platform, const Matrix& before)
{
	CKSceneNode* node = platform->node.get();
	auto turnOf = [](Matrix matrix) {
		for (int i = 0; i < 3; ++i) {
			const float size = Vector3(matrix.m[i][0], matrix.m[i][1], matrix.m[i][2]).len3();
			for (int j = 0; j < 3; ++j) matrix.m[i][j] = size > 1e-6f ? matrix.m[i][j] / size : (i == j ? 1.0f : 0.0f);
			matrix.m[i][3] = 0.0f;
		}
		matrix._41 = matrix._42 = matrix._43 = 0.0f; matrix._44 = 1.0f;
		return matrix;
	};
	// It cannot have another size
	const Matrix local = node->transform, straight = turnOf(local);
	for (int i = 0; i < 3; ++i)
		for (int j = 0; j < 3; ++j) node->transform.m[i][j] = straight.m[i][j];
	const Matrix above = node->parent ? node->parent->getGlobalMatrix().getInverse4x3() : Matrix::getIdentity();
	const Matrix old = before * above, turn = turnOf(old).getInverse4x3() * straight;
	auto& numbers = platform->ckhpUnk4;	// 0 to 2: added to every place, 3 to 5: where it starts, 6 to 8: how far it goes
	const Vector3 oldPlace(old._41, old._42, old._43), newPlace(node->transform._41, node->transform._42, node->transform._43);
	auto turned = [&](const Vector3& v) { return v.transform(turn); };
	if (platform->x2UnkA & 0x100) {	// it follows a path, which stays as it is
		const Vector3 way = newPlace - oldPlace;
		numbers[0] += way.x; numbers[1] += way.y; numbers[2] += way.z;
	}
	else {
		const Vector3 start = newPlace + turned(Vector3(numbers[3], numbers[4], numbers[5]) - oldPlace);
		numbers[3] = start.x; numbers[4] = start.y; numbers[5] = start.z;
		const Vector3 way = turned(Vector3(numbers[6], numbers[7], numbers[8]));
		numbers[6] = way.x; numbers[7] = way.y; numbers[8] = way.z;
	}
	bool same = true;
	for (int i = 0; i < 3; ++i)
		for (int j = 0; j < 3; ++j) same &= std::abs(turn.m[i][j] - (i == j ? 1.0f : 0.0f)) < 1e-5f;
	if (same && (platform->x2UnkA & 0x100)) return;
	// The turn as a quaternion
	auto& m = straight.m;
	float q[4];
	const float trace = m[0][0] + m[1][1] + m[2][2];
	if (trace > 0.0f) {
		const float s = std::sqrt(trace + 1.0f) * 2.0f;
		q[3] = s / 4.0f; q[0] = (m[1][2] - m[2][1]) / s; q[1] = (m[2][0] - m[0][2]) / s; q[2] = (m[0][1] - m[1][0]) / s;
	}
	else {
		const int i = m[0][0] > m[1][1] && m[0][0] > m[2][2] ? 0 : m[1][1] > m[2][2] ? 1 : 2, j = (i + 1) % 3, k = (i + 2) % 3;
		const float s = std::sqrt(std::max(0.0f, 1.0f + m[i][i] - m[j][j] - m[k][k])) * 2.0f;
		q[i] = s / 4.0f; q[j] = (m[i][j] + m[j][i]) / s; q[k] = (m[i][k] + m[k][i]) / s; q[3] = (m[j][k] - m[k][j]) / s;
	}
	for (int i = 0; i < 4; ++i) platform->ckhpUnk5[i] = q[i];
}

void EditorInterface::moveGroundsOfHook(CKHook* hook, const Matrix& before)
{
	if (kenv.version != KEnvironment::KVERSION_ARTHUR)
		return;
	std::vector<CGround*> grounds;
	auto add = [&](auto& ref) { if (ref.bound && ref.get()) grounds.push_back(ref.get()); };
	if (auto* plate = hook->dyncast<GameX2::CKHkPressionStone>()) { add(plate->ckhpsUnk7); add(plate->ckhpsUnk8); }
	else if (auto* door = hook->dyncast<GameX2::CKHkDoor>()) add(door->ckhdGround);
	else if (auto* ledge = hook->dyncast<GameOG::CKHkArLedge>()) add(ledge->ledgeGround);
	else if (auto* block = hook->dyncast<GameOG::CKHkArPushStack>()) {
		add(block->blockGround);
		// It also knows where it begins, and the place where the puzzle wants it: that one cannot follow
		const Matrix place = hook->node->getGlobalMatrix();
		const bool same = (block->blockEnd - block->blockStart).len3() < 0.01f;
		if (!(place == before)) {
			block->blockStart = place.getTranslationVector();
			if (same) block->blockEnd = block->blockStart;
			block->blockDirection = Vector3(place._31, place._32, place._33).normal();
		}
	}
	else if (auto* bar = hook->dyncast<GameOG::CKHkArBar>())
		for (auto& ground : bar->barGrounds) add(ground);
	else if (auto* bridge = hook->dyncast<GameOG::CKHkArBridge>()) {
		for (auto& drawer : bridge->bridgeDrawers) { add(drawer.groundA); add(drawer.groundB); }
		for (auto& part : bridge->bridgeParts) add(part.ground);
		add(bridge->bridgeWall);
	}
	else if (auto* gate = hook->dyncast<GameOG::CKHkArFightDoor>())
		for (auto& ground : gate->gateWalls) add(ground);
	else if (auto* cage = hook->dyncast<GameOG::CKHkArHeroCage>())
		for (auto& ground : cage->cageGrounds) add(ground);
	else if (auto* platform = hook->dyncast<GameX2::CKHkPlatform>()) {
		for (auto& ground : platform->ckhpGrounds) add(ground);
		movePlatform(platform, before);
	}
	else if (auto* breakable = hook->dyncast<GameX2::CKHkCrumblyZone>()) {
		add(breakable->ckhczUnk1);
		add(breakable->ckhczUnk20);
		for (auto& ground : breakable->ckhczGroundList1) add(ground);
		for (auto& ground : breakable->ckhczGroundList2) add(ground);
	}
	else if (auto* moving = hook->dyncast<GameX2::CKHkDynamicObject>()) {
		if (moving->arUnkRef.bound && moving->arUnkRef.get())
			if (CGround* ground = moving->arUnkRef->dyncast<CGround>()) grounds.push_back(ground);
		// The game puts it back to this place every frame
		for (int i = 0; i < 4; ++i)
			for (int j = 0; j < 3; ++j) moving->ckhdoMatrix.m[i][j] = hook->node->transform.m[i][j];
	}
	else if (auto* character = hook->dyncast<GameX2::CKHkMovableCharacter>(); character && character->ogUnk1 != 2 && !character->ogObj1) {
		// Where it begins, and the box it moves in
		const Matrix now = hook->node->getGlobalMatrix();
		const Vector3 way = now.getTranslationVector() - before.getTranslationVector();
		if (!(now == before)) {
			character->ckhmcUnk3 = { now._41, now._42, now._43 };
			character->ogFloats[0] = std::atan2(-now._31, now._33);
			if (character->ogUnk1 == 0 || character->ogUnk1 == 1) {
				character->ogVec1 += way;
				character->ogVec2 += way;
			}
		}
	}
	std::vector<CKSceneNode*> looseNodes;	// parts that are nodes of their own
	if (auto* bar = hook->dyncast<GameOG::CKHkArBar>()) looseNodes = bar->looseNodes();
	else if (auto* ray = hook->dyncast<GameOG::CKHkArLightRay>()) looseNodes = ray->looseNodes();
	else if (auto* mirror = hook->dyncast<GameOG::CKHkArFixedMirror>())
		for (auto& ray : mirror->mirrorRays)
			if (ray)
				for (CKSceneNode* loose : ray->looseNodes()) looseNodes.push_back(loose);
	if (auto* mirror = hook->dyncast<GameOG::CKHkArTurningMirror>(); mirror && mirror->turnRay) looseNodes = mirror->turnRay->looseNodes();
	if (auto* gate = hook->dyncast<GameOG::CKHkArFightDoor>(); gate && gate->key()) looseNodes.push_back(gate->key());
	if (auto* cage = hook->dyncast<GameOG::CKHkArHeroCage>()) looseNodes = cage->looseNodes();
	if (auto* breakable = hook->dyncast<GameX2::CKHkCrumblyZone>(); breakable && breakable->ckhczUnk3.bound && breakable->ckhczUnk3.get()) {
		bool inside = false;	// the broken model
		for (CKSceneNode* node = breakable->ckhczUnk3.get(); node; node = node->parent.get()) inside |= node == hook->node.get();
		if (!inside) looseNodes.push_back(breakable->ckhczUnk3.get());
	}
	const Matrix after = hook->node->getGlobalMatrix();
	if ((grounds.empty() && looseNodes.empty()) || after == before)
		return;
	// The things can be resized, so the simple inverse for moved and turned things is not enough
	auto affine = [](Matrix matrix) {
		for (int i = 0; i < 4; ++i) matrix.m[i][3] = i == 3 ? 1.0f : 0.0f;
		return matrix;
	};
	const Matrix move = affine(before).getInverse4x4() * affine(after);
	for (float number : move.v)
		if (!std::isfinite(number)) return;	// it was squeezed flat, nothing can be calculated from that
	const float taller = Vector3(move._21, move._22, move._23).len3();
	for (CKSceneNode* loose : looseNodes) {
		const Matrix above = loose->parent ? affine(loose->parent->getGlobalMatrix()) : Matrix::getIdentity();
		const Matrix local = affine(loose->getGlobalMatrix()) * move * above.getInverse4x4();
		for (int i = 0; i < 4; ++i)
			for (int j = 0; j < 3; ++j) loose->transform.m[i][j] = local.m[i][j];
	}
	// The places the camera looks at
	if (auto* gate = hook->dyncast<GameOG::CKHkArFightDoor>())
		for (auto& look : gate->gateLooks)
			if (look.camera && look.camera->node.bound && look.camera->node.get()) look.camera->beaconPlace = look.camera->node->getGlobalMatrix().getTranslationVector();
	if (auto* cage = hook->dyncast<GameOG::CKHkArHeroCage>(); cage && cage->cageCamera && cage->cageCamera->node.bound && cage->cageCamera->node.get())
		cage->cageCamera->beaconPlace = cage->cageCamera->node->getGlobalMatrix().getTranslationVector();
	for (CGround* ground : grounds) {
		ground->editing = std::nullopt;
		ground->aabb = AABoundingBox();
		if (auto* moving = ground->dyncast<CDynamicGround>()) {
			// Its points belong to the node, and it stores the opposite of the place of the node
			const Matrix global = moving->getTransform(), inverse = affine(global).getInverse4x4();
			for (int i = 0; i < 4; ++i)
				for (int j = 0; j < 3; ++j)
					moving->transform.m[i][j] = inverse.m[i][j];
			for (auto& vertex : ground->vertices) ground->aabb.mergePoint(vertex.transform(global));
		}
		else
			for (auto& vertex : ground->vertices) {
				vertex = vertex.transform(move);
				ground->aabb.mergePoint(vertex);
			}
		// Walls have a height of their own, which grows with the thing
		if (std::abs(taller - 1.0f) > 1e-4f && !ground->isSubclassOf<CDynamicGround>())
			for (auto& wall : ground->finiteWalls)
				for (float& height : wall.heights) height *= taller;
	}
	gndmdlcache.clear();
	if (shell)
		shell->hookMoved(*this, hook);
}

void EditorInterface::flyToNode(CKSceneNode* node)
{
	camera.position = node->getGlobalMatrix().getTranslationVector() - camera.direction * 8.0f;
	if (const int sector = sectorOfNode(node); !isSectorShown(sector))
		showOnlySector(sector);
}

// To the object that is closest to the middle of the sector
void EditorInterface::flyToSector(int sector)
{
	std::vector<std::pair<CKSceneNode*, Vector3>> nodes;
	Vector3 middle(0.0f, 0.0f, 0.0f);
	for (auto& hkclass : kenv.levelObjects.categories[CKHook::CATEGORY].type)
		for (CKObject* obj : hkclass.objects)
			if (CKHook* hook = obj->dyncast<CKHook>(); hook && hook->node.bound && hook->node.get() && sectorOfNode(hook->node.get()) == sector) {
				nodes.push_back({ hook->node.get(), hook->node->getGlobalMatrix().getTranslationVector() });
				middle += nodes.back().second;
			}
	if (!nodes.empty()) {
		middle = middle * (1.0f / nodes.size());
		flyToNode(std::min_element(nodes.begin(), nodes.end(), [&](auto& a, auto& b) { return (a.second - middle).sqlen3() < (b.second - middle).sqlen3(); })->first);
	}
	else if (sector >= 1 && sector <= (int)kenv.numSectors)
		if (CKMeshKluster* kluster = kenv.sectorObjects[sector - 1].getFirst<CKMeshKluster>())
			for (auto& ground : kluster->grounds)
				if (!ground->vertices.empty()) {
					camera.position = ground->vertices[0] - camera.direction * 8.0f;
					break;
				}
}

void EditorInterface::IGSectorSelector()
{
	const int count = (int)shownSectors.size() - 1;
	if (count < 1)
		return;
	ImGui::PushID("SectorSelector");
	const float right = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;
	const ImVec2 size(26.0f, 22.0f);
	for (int sector = 1; sector <= count; ++sector) {
		ImGui::PushID(sector);
		if (sector > 1 && ImGui::GetItemRectMax().x + ImGui::GetStyle().ItemSpacing.x + size.x < right)
			ImGui::SameLine();
		const bool on = shownSectors[sector];
		ImGui::PushStyleColor(ImGuiCol_Button, on ? 0xFF3C9C3C : 0xFF403830);
		ImGui::PushStyleColor(ImGuiCol_ButtonHovered, on ? 0xFF50B850 : 0xFF605850);
		ImGui::PushStyleColor(ImGuiCol_Text, on ? 0xFFFFFFFF : 0xFFA0A0A0);
		if (ImGui::Button(std::to_string(sector).c_str(), size))
			shownSectors[sector] = !on;
		ImGui::PopStyleColor(3);
		if (ImGui::IsItemHovered()) {
			// The level designers described the sectors in the names of their trigger groups: "S02_Secteur_02 - arthur apprend le moustik"
			std::string description;
			if (kenv.hasClass<CKTriggerDomain>())
				for (CKObject* domain : kenv.levelObjects.getClassType<CKTriggerDomain>().objects) {
					const std::string name = kenv.getObjectName(domain);
					if (name.starts_with(fmt::format("S{:02}_", sector)) && (name.find("ecteur") != name.npos))
						if (const size_t dash = name.find(" - "); dash != name.npos) {
							const std::string& english = EditorUI::EnglishNames::translate(kenv, name.c_str());
							const size_t englishDash = english.find(" - ");
							description = "\n" + (englishDash != english.npos ? english.substr(englishDash + 3) : name.substr(dash + 3, name.find(" (") - dash - 3));
							break;
						}
				}
			ImGui::SetTooltip("Sector %i%s\n\nClick: show or hide it\nRight-click: more", sector, description.c_str());
		}
		if (ImGui::BeginPopupContextItem("menu")) {
			if (ImGui::MenuItem(fmt::format("Show only sector {}", sector).c_str()))
				showOnlySector(sector);
			if (ImGui::MenuItem(fmt::format("Show only sector {} and fly there", sector).c_str())) {
				showOnlySector(sector);
				flyToSector(sector);
			}
			ImGui::EndPopup();
		}
		ImGui::PopID();
	}
	if (ImGui::GetItemRectMax().x + 60.0f < right)
		ImGui::SameLine();
	const bool all = std::find(shownSectors.begin() + 1, shownSectors.end(), false) == shownSectors.end();
	ImGui::BeginDisabled(all);
	if (ImGui::Button("All", ImVec2(36.0f, size.y)))
		shownSectors.assign(count + 1, true);
	ImGui::EndDisabled();
	ImGui::SetItemTooltip("Show the whole level. Sectors contain rough copies of each other, which can cover the real places.");
	ImGui::PopID();
}

// Some things have parts that are nodes of their own: the thing itself instead of these
CKSceneNode* EditorInterface::mainNode(CKSceneNode* node)
{
	if (node && kenv.version == KEnvironment::KVERSION_ARTHUR) {
		for (CKObject* obj : kenv.levelObjects.getClassType<GameOG::CKHkArBar>().objects)
			for (CKSceneNode* loose : obj->cast<GameOG::CKHkArBar>()->looseNodes())
				if (loose == node) return obj->cast<GameOG::CKHkArBar>()->node.get();
		// The rays of a mirror belong to the mirror
		for (CKObject* obj : kenv.levelObjects.getClassType<GameOG::CKHkArLightRay>().objects) {
			auto* ray = obj->cast<GameOG::CKHkArLightRay>();
			if (!ray->node.bound || (ray->node.get() != node && (!ray->raySecond.bound || ray->raySecond.get() != node))) continue;
			CKHook* owner = ray->lightOwner.get();
			if (owner && owner->node.bound && owner->node.get()) return owner->node.get();
			return ray->node.get();
		}
		// The broken model of something that breaks
		for (CKObject* obj : kenv.levelObjects.getClassType<GameX2::CKHkCrumblyZone>().objects) {
			auto* breakable = obj->cast<GameX2::CKHkCrumblyZone>();
			if (breakable->ckhczUnk3.bound && breakable->ckhczUnk3.get() == node && breakable->node.bound && breakable->node.get()) return breakable->node.get();
		}
	}
	return node;
}

CKHook* EditorInterface::hookOfNode(CKSceneNode* node)
{
	for (CKSceneNode* part = node; part; part = part->parent.get())
		if (CKSceneNode* main = mainNode(part); main != part) {
			node = main;
			break;
		}
	for (; node && !node->isSubclassOf<CSGSectorRoot>() && !node->isSubclassOf<CSGRootNode>(); node = node->parent.get())
		for (auto& hkclass : kenv.levelObjects.categories[CKHook::CATEGORY].type)
			for (CKObject* obj : hkclass.objects)
				if (CKHook* hook = obj->dyncast<CKHook>(); hook && hook->node.bound && hook->node.get() == node)
					return hook;
	return nullptr;
}

bool EditorInterface::goToHookOfNode(CKSceneNode* node)
{
	CKHook* hook = hookOfNode(node);
	if (hook)
		goToHook(hook);
	return hook != nullptr;
}

void EditorInterface::selectSpot(CKObject* owner, int number)
{
	rayHits.clear();
	nearestRayHit = nullptr;
	if (number < 0) return;
	rayHits.push_back(std::make_unique<SpotSelection>(*this, Vector3(), owner, number));
	nearestRayHit = rayHits.back().get();
}

int EditorInterface::selectedSpot(CKObject* owner)
{
	auto* now = nearestRayHit ? nearestRayHit->cast<SpotSelection>() : nullptr;
	return now && now->owner.get() == owner ? now->number : -1;
}

void EditorInterface::selectEverywhere(CKObject* object)
{
	CKHook* hook = object ? object->dyncast<CKHook>() : nullptr;
	CKSceneNode* node = hook && hook->node.bound ? hook->node.get() : object ? object->dyncast<CKSceneNode>() : nullptr;	// or scenery
	if (hook) {
		selectedHook = hook;
		viewGroupInsteadOfHook = false;
		// The user may have clicked a part of the object: keep that
		if (node && !(selNode && hookOfNode(selNode.get()) == hook))
			selNode = node;
	}
	else if (object && object->isSubclassOf<CKGroup>()) {
		selectedGroup = object->cast<CKGroup>();
		viewGroupInsteadOfHook = true;
		// The sword is the handle of a fight
		if (auto* fight = object->dyncast<GameX2::CKGrpFightZone>()) {
			CKGrpSquadX2* squad = nullptr;
			for (CKGroup* child = fight->childGroup.get(); child && !squad; child = child->nextGroup.get()) squad = child->dyncast<CKGrpSquadX2>();
			auto inFight = [&](CKGrpSquadX2* one) { return one && one->parentGroup.get() == fight; };
			if (auto* now = nearestRayHit ? nearestRayHit->cast<X2SquadSelection>() : nullptr; now && inFight(now->squad.get())) return;
			if (auto* now = nearestRayHit ? nearestRayHit->cast<SpotSelection>() : nullptr; now && now->owner.get() == fight) return;
			if (auto* now = nearestRayHit ? nearestRayHit->cast<X2ChoreoSpotSelection>() : nullptr; now && inFight(now->squad.get())) return;
			int sector = -1;
			if (auto* enemies = getX2PlusEnemyGroup())
				for (int i = 0; i < (int)enemies->fightZoneGroups.size(); ++i)
					if (enemies->fightZoneGroups[i].get() == fight->parentGroup.get()) sector = i;
			if (squad && showSquadChoreos && (size_t)showingChoreography < squad->phases.size() && sector != -1 && isSectorShown(sector)) {
				rayHits.clear();
				Vector3 position = squad->phases[showingChoreography].mat.getTranslationVector();
				rayHits.push_back(std::make_unique<X2SquadSelection>(*this, position, squad));
				nearestRayHit = rayHits.back().get();
				selectedX2Squad = squad;
				return;
			}
		}
	}
	else if (object && object->isSubclassOf<CKTrigger>())
		selectedTrigger = object->cast<CKTrigger>();
	else if (CKDetectorBase* detector = object ? object->dyncast<CKDetectorBase>() : nullptr) {
		X2DetectorSelection* now = nearestRayHit ? nearestRayHit->cast<X2DetectorSelection>() : nullptr;
		if (detector->dbGeometry && !(now && now->detector.get() == detector)) selectDetector(detector);
		picked = nullptr;
		return;
	}

	// The 3D view. Other things, such as beacons, stay selected there
	NodeSelection* old = nearestRayHit ? nearestRayHit->cast<NodeSelection>() : nullptr;
	if (nearestRayHit && !old && !node)
		return;
	if (!object && old && old->node && !hookOfNode(old->node.get()))	// scenery
		return;
	if (old && old->node && (hook ? hookOfNode(old->node.get()) == hook : node && old->node.get() == node))
		return;
	rayHits.clear();
	nearestRayHit = nullptr;
	if (node && isSectorShown(sectorOfNode(node))) {
		Vector3 position = node->getGlobalMatrix().getTranslationVector();
		rayHits.push_back(std::make_unique<NodeSelection>(*this, position, node));
		nearestRayHit = rayHits.back().get();
	}
}

void EditorInterface::render()
{
	gfx->initModelDrawing();
	if (enableAlphaClip)
		gfx->enableAlphaClip();
	else
		gfx->disableAlphaClip();
	if (selGeometry) {
		gfx->setTransformMatrix(Matrix::getTranslationMatrix(selgeoPos) * camera.sceneMatrix);
		progeocache.getPro(selGeometry, &protexdict)->draw();
	}

	CCloneManager *clm = kenv.levelObjects.getFirst<CCloneManager>();

	if (clm && !selClones.empty()) {
		gfx->setTransformMatrix(Matrix::getTranslationMatrix(selgeoPos) * camera.sceneMatrix);
		for (uint32_t ci : selClones)
			if(ci != 0xFFFFFFFF)
				progeocache.getPro(clm->_teamDict._bings[ci]._clump.atomic.geometry.get(), &protexdict)->draw();
	}

	if (showNodes && kenv.hasClass<CSGSectorRoot>() && kenv.hasClass<CKGeometry>()) {
		CSGSectorRoot *rootNode = kenv.levelObjects.getObject<CSGSectorRoot>(0);
		bool isXXL2 = kenv.version >= 2;
		std::vector<Glow> glows, soft;
		if (kenv.version == KEnvironment::KVERSION_ARTHUR) g_glows = &glows, g_soft = &soft;
		DrawSceneNode(rootNode, camera.sceneMatrix, gfx, progeocache, &protexdict, clm, showTextures, showInvisibleNodes, showClones, showBackgrounds, nodeCloneIndexMap, isXXL2);
		{
			for (int str = 0; str < (int)kenv.numSectors; str++) {
				if (!isSectorShown(str + 1))
					continue;
				CSGSectorRoot * strRoot = kenv.sectorObjects[str].getObject<CSGSectorRoot>(0);
				DrawSceneNode(strRoot, camera.sceneMatrix, gfx, progeocache, &str_protexdicts[str], clm, showTextures, showInvisibleNodes, showClones, showBackgrounds, nodeCloneIndexMap, isXXL2);
			}
		}
		g_glows = g_soft = nullptr;
		if (!soft.empty()) {
			gfx->setSoftDrawing(true);
			for (auto& one : soft) {
				gfx->setTransformMatrix(one.place);
				progeocache.getPro(one.model, one.textures)->draw(showTextures);
			}
			gfx->setSoftDrawing(false);
			if (!enableAlphaClip) gfx->disableAlphaClip();
		}
		if (!glows.empty()) {
			gfx->disableAlphaClip();
			gfx->setGlowDrawing(true);
			for (auto& glow : glows) {
				gfx->setTransformMatrix(glow.place);
				progeocache.getPro(glow.model, glow.textures)->draw(showTextures);
			}
			gfx->setGlowDrawing(false);
			if (enableAlphaClip) gfx->enableAlphaClip();
		}
	}

	auto drawBox = [this](const Vector3 &a, const Vector3 &b, uint32_t cl = 0xFFFFFFFF) {
		Vector3 _b1(a.x, a.y, a.z);
		Vector3 _b2(a.x, a.y, b.z);
		Vector3 _b3(b.x, a.y, b.z);
		Vector3 _b4(b.x, a.y, a.z);
		Vector3 _t1(a.x, b.y, a.z);
		Vector3 _t2(a.x, b.y, b.z);
		Vector3 _t3(b.x, b.y, b.z);
		Vector3 _t4(b.x, b.y, a.z);
		gfx->drawLine3D(_b1, _b2, cl);
		gfx->drawLine3D(_b2, _b3, cl);
		gfx->drawLine3D(_b3, _b4, cl);
		gfx->drawLine3D(_b4, _b1, cl);
		gfx->drawLine3D(_t1, _t2, cl);
		gfx->drawLine3D(_t2, _t3, cl);
		gfx->drawLine3D(_t3, _t4, cl);
		gfx->drawLine3D(_t4, _t1, cl);
		gfx->drawLine3D(_b1, _t1, cl);
		gfx->drawLine3D(_b2, _t2, cl);
		gfx->drawLine3D(_b3, _t3, cl);
		gfx->drawLine3D(_b4, _t4, cl);
	};

	auto getCloneIndex = [this, clm](CSGBranch *node) {
		//auto it = std::find_if(clm->_clones.begin(), clm->_clones.end(), [node](const kobjref<CSGBranch> &ref) {return ref.get() == node; });
		//assert(it != clm->_clones.end());
		//size_t clindex = it - clm->_clones.begin();
		//return clindex;
		return nodeCloneIndexMap.at(node);
	};
	auto drawClone = [this, clm](size_t clindex) {
		for (uint32_t part : clm->_team.dongs[clindex].bongs)
			if (part != 0xFFFFFFFF) {
				RwGeometry *rwgeo = clm->_teamDict._bings[part]._clump.atomic.geometry.get();
				progeocache.getPro(rwgeo, &protexdict)->draw();
			}
	};

	// beacon rotation
	const Matrix rotmat = Matrix::getRotationYMatrix(SDL_GetTicks() * 3.1415f / 1000.0f);

	auto drawBeaconKluster = [this, clm, &getCloneIndex, &drawClone, &drawBox, &rotmat](CKBeaconKluster* bk) {
		if (showBeaconKlusterBounds) {
			gfx->setTransformMatrix(camera.sceneMatrix);
			gfx->unbindTexture(0);
			float rd = bk->bounds.radius;
			drawBox(bk->bounds.center + Vector3(rd, rd, rd), bk->bounds.center - Vector3(rd, rd, rd));
		}
		if (showBeacons) {
			uint32_t fallbackSphereColor = 255 - (SDL_GetTicks() % 1000) * 128 / 1000;
			for (auto &bing : bk->bings) {
				if (!bing.active || bing.beacons.empty())
					continue;
				uint32_t handlerFID = bing.handler->getClassFullID();
				for (auto &beacon : bing.beacons) {
					Vector3 pos = beacon.getPosition();
					pos.y += 0.5f;
					if (handlerFID == CKCrateCpnt::FULL_ID && kenv.hasClass<CSGRootNode>()) {
						const int numCrates = beacon.params & 7;
						const int transformPackIndex = (beacon.params >> 6) & 7;

						CKCrateCpnt *cratecpnt = bing.handler->cast<CKCrateCpnt>();
						if (!cratecpnt->crateNode) // happens in Romaster
							goto drawFallbackSphere;
						const size_t clindex = getCloneIndex(cratecpnt->crateNode->cast<CClone>());

						for (int c = 0; c < numCrates; c++) {
							const int transformIndex = transformPackIndex * 7 + c;
							const Matrix rotation = Matrix::getRotationYMatrix(cratecpnt->pack2[transformIndex]);
							const Matrix translation = Matrix::getTranslationMatrix(pos + Vector3(cratecpnt->pack1[transformIndex * 2], (float)c, cratecpnt->pack1[transformIndex * 2 + 1]));
							gfx->setTransformMatrix(rotation * translation * camera.sceneMatrix);
							drawClone(clindex);
						}
					}
					else if (bing.handler->isSubclassOf<CKGrpBonusPool>() && kenv.hasClass<CSGRootNode>()) {
						CKGrpBonusPool *pool = bing.handler->cast<CKGrpBonusPool>();
						CKHook *hook = pool->childHook.get();

						Matrix beaconTransform;
						if (bing.handler->isSubclassOf<CKGrpWildBoarPool>()) {
							const float angle = decode8bitAngle(beacon.params & 255);
							beaconTransform = Matrix::getRotationYMatrix(angle) * Matrix::getTranslationMatrix(beacon.getPosition()) * camera.sceneMatrix;
						}
						else {
							beaconTransform = rotmat * Matrix::getTranslationMatrix(pos) * camera.sceneMatrix;
						}
						gfx->setTransformMatrix(beaconTransform);

						if (hook->node->isSubclassOf<CClone>() || hook->node->isSubclassOf<CAnimatedClone>()) {
							size_t clindex = getCloneIndex(hook->node->cast<CSGBranch>());
							drawClone(clindex);
						}
						else if (hook->node->isSubclassOf<CNode>() && hook->node->cast<CNode>()->geometry->clump->atomic.geometry->numTris) {
							for (CKAnyGeometry* geo = hook->node->cast<CNode>()->geometry.get(); geo; geo = geo->nextGeo.get()) {
								RwGeometry* rwgeo = geo->clump->atomic.geometry.get();
								progeocache.getPro(rwgeo, &protexdict)->draw();
							}
						}
						else
							goto drawFallbackSphere;
					}
					else if (bing.handlerId == 5 || bing.handlerId == 0x16) {
						gfx->setTransformMatrix(Matrix::getTranslationMatrix(pos)* camera.sceneMatrix);
						progeocache.getPro(spawnStarModel->geoList.geometries[0], &protexdict)->draw();
					}
					else {
					drawFallbackSphere:
						bool isOrientable = false;
						if (auto* jsBeaconInfo = g_encyclo.getBeaconJson(bing.handlerId)) {
							isOrientable = jsBeaconInfo->is_object() && jsBeaconInfo->value<bool>("orientable", false);
						}
						// The object itself, if the shell knows its model
						if (CSGBranch* model = shell ? shell->beaconModel(*this, bing.handler.get()) : nullptr) {
							if (auto clone = nodeCloneIndexMap.find(model); clone != nodeCloneIndexMap.end()) {
								Matrix place = Matrix::getTranslationMatrix(beacon.getPosition()) * camera.sceneMatrix;
								if (isOrientable)
									place = Matrix::getRotationYMatrix(decode8bitAngle(beacon.params & 255)) * place;
								gfx->setTransformMatrix(place);
								drawClone(clone->second);
								continue;
							}
						}
						Matrix transform = Matrix::getTranslationMatrix(pos) * camera.sceneMatrix;
						if (isOrientable) {
							const float angle = decode8bitAngle(beacon.params & 255);
							transform = Matrix::getRotationYMatrix(angle) * transform;
						}
						gfx->setTransformMatrix(transform);
						gfx->setBlendColor(0xFF000000 | fallbackSphereColor);
						progeocache.getPro(sphereModel->geoList.geometries[0], &protexdict)->draw();
						if (isOrientable) {
							gfx->drawLine3D(Vector3(0.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 2.0f));
							gfx->drawLine3D(Vector3(0.0f, 0.0f, 2.0f), Vector3(0.5f, 0.0f, 1.5f));
							gfx->drawLine3D(Vector3(0.0f, 0.0f, 2.0f), Vector3(-0.5f, 0.0f, 1.5f));
						}
						gfx->setBlendColor(0xFFFFFFFF);
					}
				}
			}
		}
	};
	if (kenv.hasClass<CKBeaconKluster>()) {
		for (CKBeaconKluster *bk = kenv.levelObjects.getFirst<CKBeaconKluster>(); bk; bk = bk->nextKluster.get())
			drawBeaconKluster(bk);
		for (int str = 0; str < (int)kenv.numSectors; str++)
			if (isSectorShown(str + 1))
				for (CKBeaconKluster *bk = kenv.sectorObjects[str].getFirst<CKBeaconKluster>(); bk; bk = bk->nextKluster.get())
					drawBeaconKluster(bk);
	}

	if (showSasBounds && kenv.hasClass<CKSas>()) {
		gfx->setTransformMatrix(camera.sceneMatrix);
		gfx->unbindTexture(0);
		for (CKObject *obj : kenv.levelObjects.getClassType<CKSas>().objects) {
			CKSas *sas = (CKSas*)obj;
			for (auto &box : sas->boxes) {
				drawBox(box.highCorner, box.lowCorner);
			}
		}
	}

	gfx->setTransformMatrix(camera.sceneMatrix);
	gfx->unbindTexture(0);

	// Cursor box
	const Vector3 rad = Vector3(1, 1, 1) * 0.1f;
	drawBox(cursorPosition + rad, cursorPosition - rad);

	if (showGroundBounds && kenv.hasClass<CGround>()) {
		gfx->setTransformMatrix(camera.sceneMatrix);
		gfx->unbindTexture(0);
		auto drawGroundBounds = [this,&drawBox](CGround* gnd) {
			auto &b = gnd->aabb;
			drawBox(b.highCorner, b.lowCorner, (selGround == gnd) ? 0xFF00FF00 : 0xFFFFFFFF);
		};
		for (CKObject* obj : kenv.levelObjects.getClassType<CGround>().objects)
			drawGroundBounds(obj->cast<CGround>());
		for (int str = 0; str < (int)kenv.numSectors; str++)
			if (isSectorShown(str + 1))
				for (CKObject *obj : kenv.sectorObjects[str].getClassType<CGround>().objects)
					drawGroundBounds(obj->cast<CGround>());
	}

	if (showGrounds && kenv.hasClass<CGround>()) {
		gfx->setTransformMatrix(camera.sceneMatrix);
		gfx->unbindTexture(0);
		auto drawGround = [this](CGround* gnd) {
			if (selGround == gnd) gfx->setBlendColor(0xFF00FF00);
			gndmdlcache.getModel(gnd)->draw(showInfiniteWalls);
			if (selGround == gnd) gfx->setBlendColor(0xFFFFFFFF);
		};

		for (int sectorIndex = 0; sectorIndex <= kenv.numSectors; ++sectorIndex) {
			if (isSectorShown(sectorIndex)) {
				auto& objlist = (sectorIndex == 0) ? kenv.levelObjects : kenv.sectorObjects[sectorIndex - 1];
				for (const auto& gnd : objlist.getClassType<CGround>().objects) {
					drawGround(gnd->cast<CGround>());
				}
				if (showDynamicGrounds) {
					for (const auto& gnd : objlist.getClassType<CDynamicGround>().objects) {
						drawGround(gnd->cast<CDynamicGround>());
					}
				}
			}
		}

		// CWalls
		if (kenv.hasClass<CWall>()) {
			gfx->setTransformMatrix(camera.sceneMatrix);
			gfx->unbindTexture(0);
			gfx->setBlendColor(0xFFFFFFFF);
			auto tf = [](const Vector3& vec, CWall* wall) {
				return vec.transform(wall->wallTransform);
				};
			auto drawWall = [this, &tf](CWall* wall) {
				for (const auto& tri : wall->triangles) {
					for (int i = 0; i < 3; ++i) {
						gfx->drawLine3D(tf(wall->vertices[tri.indices[i]], wall), tf(wall->vertices[tri.indices[(i + 1) % 3]], wall), 0xFFFF0080);
					}
				}
				};
			for (int sectorIndex = 0; sectorIndex <= kenv.numSectors; ++sectorIndex) {
				if (isSectorShown(sectorIndex)) {
					for (const auto& wall : kenv.levelObjects.getFirst<CKLevel>()->sectors[sectorIndex]->meshKluster->walls) {
						drawWall(wall.get());
					}
				}
			}
		}
	}

	if (shell) {
		gfx->setTransformMatrix(camera.sceneMatrix);
		gfx->unbindTexture(0);
		gfx->setBlendColor(0xFFFFFFFF);
		shell->draw3D(*this);
		if (showSquadChoreos) {
			ProGeometry* sphere = progeocache.getPro(sphereModel->geoList.geometries[0], &protexdict);
			auto* now = nearestRayHit ? nearestRayHit->cast<SpotSelection>() : nullptr;
			for (auto& spot : shell->spots(*this)) {
				const bool chosen = now && now->owner.get() == spot.owner && now->number == spot.number;
				gfx->setBlendColor(chosen ? 0xFF6060FF : 0xFF0000FF);	// red
				gfx->setTransformMatrix(Matrix::getTranslationMatrix(SpotSelection::middle(spot)) * camera.sceneMatrix);
				sphere->draw();
			}
			gfx->setBlendColor(0xFFFFFFFF);
			gfx->setTransformMatrix(camera.sceneMatrix);
		}
	}

	// CKLine
	if (showLines && kenv.hasClass<CKLine>()) {
		auto drawKLine = [this](CKLine* kl) {
			for (size_t i = 0; i < kl->numSegments; i++)
				gfx->drawLine3D(kl->points[i], kl->points[i + 1]);
		};
		gfx->setTransformMatrix(camera.sceneMatrix);
		gfx->unbindTexture(0);
		for (CKObject* obj : kenv.levelObjects.getClassType<CKLine>().objects)
			drawKLine(obj->cast<CKLine>());
		for (auto &str : kenv.sectorObjects)
			for (CKObject *obj : str.getClassType<CKLine>().objects)
				drawKLine(obj->cast<CKLine>());
	}

	// CKSpline4L
	if (showLines && kenv.hasClass<CKSpline4L>()) {
		auto drawSpline = [this](CKSpline4L* kl) {
			for (size_t i = 0; i < kl->cksPrecomputedPoints.size()-1; i++)
				gfx->drawLine3D(kl->cksPrecomputedPoints[i], kl->cksPrecomputedPoints[i + 1]);
		};
		gfx->setTransformMatrix(camera.sceneMatrix);
		gfx->unbindTexture(0);
		for (CKObject* obj : kenv.levelObjects.getClassType<CKSpline4L>().objects)
			drawSpline(obj->cast<CKSpline4L>());
		for (auto &str : kenv.sectorObjects)
			for (CKObject *obj : str.getClassType<CKSpline4L>().objects)
				drawSpline(obj->cast<CKSpline4L>());
	}

	// CKSpline4
	if (showLines && kenv.hasClass<CKSpline4>()) {
		auto drawSpline = [this](CKSpline4* kl) {
			for (size_t i = 0; i < kl->cksPoints.size() - 1; i++)
				gfx->drawLine3D(kl->cksPoints[i], kl->cksPoints[i + 1]);
		};
		gfx->setTransformMatrix(camera.sceneMatrix);
		gfx->unbindTexture(0);
		for (CKObject* obj : kenv.levelObjects.getClassType<CKSpline4>().objects)
			drawSpline(obj->cast<CKSpline4>());
		for (auto& str : kenv.sectorObjects)
			for (CKObject* obj : str.getClassType<CKSpline4>().objects)
				drawSpline(obj->cast<CKSpline4>());
	}

	CKGroup *grpEnemy = kenv.hasClass<CKGrpEnemy>() ? kenv.levelObjects.getFirst<CKGrpEnemy>() : nullptr;

	if (kenv.version == KEnvironment::KVERSION_XXL1 && grpEnemy && (showSquadBoxes || showMsgActionBoxes)) {
		gfx->setTransformMatrix(camera.sceneMatrix);
		gfx->unbindTexture(0);
		//for (CKObject *osquad : kenv.levelObjects.getClassType<CKGrpSquadEnemy>().objects) {
		for (CKGroup* osquad = grpEnemy->childGroup.get(); osquad; osquad = osquad->nextGroup.get()) {
			if (!osquad->isSubclassOf<CKGrpSquadEnemy>()) continue;
			CKGrpSquadEnemy* squad = osquad->cast<CKGrpSquadEnemy>();
			if (showSquadBoxes) {
				for (const auto& bb : { squad->sqUnk3, squad->sqUnk4 }) {
					const Vector3& v1 = bb[0];
					const Vector3& v2 = bb[1];
					drawBox(v1 - v2 * 0.5f, v1 + v2 * 0.5f);
				}
			}
			if (showMsgActionBoxes) {
				// CKMsgAction Triggers
				for (const auto& size : { squad->seUnk1 }) {
					Vector3 translation = squad->mat1.getTranslationVector();
					gfx->setBlendColor(0xFF0000FF); // red
					drawBox(translation - size, translation + size);
					gfx->setBlendColor(0xFFFFFFFF); // white
				}
			}
		}
	}
	
	if (kenv.version >= KEnvironment::KVERSION_XXL2 && showSquadBoxes) {
		if (auto* grpEnemy = getX2PlusEnemyGroup()) {
			for (int str = 0; str <= kenv.numSectors; ++str) {
				if (isSectorShown(str)) {
					for (CKGroup* fightZoneBp = grpEnemy->fightZoneGroups[str]->childGroup.get(); fightZoneBp; fightZoneBp = fightZoneBp->nextGroup.get()) {
						auto* fightZone = fightZoneBp->cast<GameX2::CKGrpFightZone>();
						drawBox(fightZone->zonePos1 - fightZone->zoneSize1 * 0.5f, fightZone->zonePos1 + fightZone->zoneSize1 * 0.5f, 0xFFFF4080);
						drawBox(fightZone->zonePos2 - fightZone->zoneSize2 * 0.5f, fightZone->zonePos2 + fightZone->zoneSize2 * 0.5f, 0xFF80C0FF);
					}
				}
			}
		}
	}

	if (showSquadChoreos && grpEnemy) {
		auto prosword = progeocache.getPro(swordModel->geoList.geometries[0], &protexdict);
		for (CKGroup *osquad = grpEnemy->childGroup.get(); osquad; osquad = osquad->nextGroup.get()) {
			if (!osquad->isSubclassOf<CKGrpSquadEnemy>()) continue;
			CKGrpSquadEnemy *squad = osquad->cast<CKGrpSquadEnemy>();
			gfx->setTransformMatrix(squad->mat1 * camera.sceneMatrix);
			prosword->draw();
		}

		gfx->setTransformMatrix(camera.sceneMatrix);
		for (CKGroup *osquad = grpEnemy->childGroup.get(); osquad; osquad = osquad->nextGroup.get()) {
			if (!osquad->isSubclassOf<CKGrpSquadEnemy>()) continue;
			CKGrpSquadEnemy *squad = osquad->cast<CKGrpSquadEnemy>();

			if (0 <= showingChoreoKey && showingChoreoKey < (int)squad->choreoKeys.size()) {
				CKChoreoKey *ckey = squad->choreoKeys[showingChoreoKey].get();
				const Matrix &gmat = squad->mat1;
				for (auto& slot : ckey->slots) {
					Vector3 spos = slot.position.transform(gmat);

					gfx->setBlendColor((slot.enemyGroup == -1) ? 0xFF0000FF : 0xFFFFFFFF);
					gfx->setTransformMatrix(camera.sceneMatrix);
					gfx->unbindTexture(0);
					drawBox(spos + Vector3(-1, 0, -1), spos + Vector3(1, 2, 1));
					gfx->setBlendColor(0xFFFFFFFF);

					if (kenv.hasClass<CCloneManager>()) {
						uint8_t poolindex = (slot.enemyGroup != -1) ? slot.enemyGroup : 0;
						if (poolindex < squad->pools.size()) {
							auto hook = squad->pools[poolindex].pool->childHook;
							auto nodegeo = hook->node->cast<CAnimatedClone>();
							size_t clindex = getCloneIndex(nodegeo);
							float angle = std::atan2(slot.direction.x, slot.direction.z);
							gfx->setTransformMatrix(Matrix::getRotationYMatrix(angle) * Matrix::getTranslationMatrix(slot.position) * squad->mat1 * camera.sceneMatrix);

							drawClone(clindex);
							for (CKSceneNode* subnode = nodegeo->child.get(); subnode; subnode = subnode->next.get()) {
								if (subnode->isSubclassOf<CAnimatedClone>()) {
									int ci = getCloneIndex((CSGBranch*)subnode);
									drawClone(ci);
								}
							}
						}
					}
				}
			}
		}
	}

	if (showSquadChoreos && kenv.version >= kenv.KVERSION_XXL2 && kenv.hasClass<CKGrpSquadX2>()) {
		auto prosword = progeocache.getPro(swordModel->geoList.geometries[0], &protexdict);
		for (CKObject *osquad : kenv.levelObjects.getClassType<CKGrpSquadX2>().objects) {
			CKGrpSquadX2* squad = osquad->cast<CKGrpSquadX2>();
			if ((size_t)showingChoreography < squad->phases.size()) {
				Matrix mat = squad->phases[showingChoreography].mat;
				std::tie(mat._14, mat._24, mat._34, mat._44) = std::make_tuple(0.0f, 0.0f, 0.0f, 1.0f);
				gfx->setTransformMatrix(mat * camera.sceneMatrix);
				prosword->draw();
			}
		}

		gfx->setTransformMatrix(camera.sceneMatrix);
		for (CKObject* osquad : kenv.levelObjects.getClassType<CKGrpSquadX2>().objects) {
			CKGrpSquadX2* squad = osquad->cast<CKGrpSquadX2>();
			if ((size_t)showingChoreography < squad->phases.size()) {
				auto& phase = squad->phases[showingChoreography];
				CKChoreography* choreo = phase.choreography.get();
				if (0 <= showingChoreoKey && showingChoreoKey < (int)choreo->keys.size()) {
					CKChoreoKey* ckey = choreo->keys[showingChoreoKey].get();
					Matrix gmat = phase.mat;
					std::tie(gmat._14, gmat._24, gmat._34, gmat._44) = std::make_tuple(0.0f, 0.0f, 0.0f, 1.0f);
					for (auto& slot : ckey->slots) {
						Vector3 spos = slot.position.transform(gmat);

						gfx->setBlendColor((slot.enemyGroup == -1) ? 0xFF0000FF : 0xFFFFFFFF);
						gfx->setTransformMatrix(camera.sceneMatrix);
						gfx->unbindTexture(0);
						drawBox(spos + Vector3(-1, 0, -1), spos + Vector3(1, 2, 1));
						gfx->setBlendColor(0xFFFFFFFF);

						if (kenv.hasClass<CCloneManager>() && (kenv.version == KEnvironment::KVERSION_XXL2 || kenv.version == KEnvironment::KVERSION_OLYMPIC)) {
							uint8_t poolindex = (slot.enemyGroup != -1) ? slot.enemyGroup : 0;
							GameX2::CKGrpFightZone* zone = squad->parentGroup->cast<GameX2::CKGrpFightZone>();
							const X2FightData& fightData = (kenv.version >= KEnvironment::KVERSION_ARTHUR) ?
								zone->fightData : squad->fightData;
							if (poolindex < fightData.pools.size() && fightData.pools[poolindex].pool) {
								CKHook* hook = fightData.pools[poolindex].pool->childHook.get();
								float angle = std::atan2(slot.direction.x, slot.direction.z);
								gfx->setTransformMatrix(Matrix::getRotationYMatrix(angle) * Matrix::getTranslationMatrix(slot.position) * gmat * camera.sceneMatrix);
								if (kenv.version == KEnvironment::KVERSION_XXL2) {
									auto* nodegeo = hook->node->cast<CAnimatedClone>();
									size_t clindex = getCloneIndex(nodegeo);

									drawClone(clindex);
									for (CKSceneNode* subnode = nodegeo->child.get(); subnode; subnode = subnode->next.get()) {
										if (subnode->isSubclassOf<CAnimatedClone>()) {
											int ci = getCloneIndex((CSGBranch*)subnode);
											drawClone(ci);
										}
									}
								}
								else if (kenv.version == KEnvironment::KVERSION_OLYMPIC) {
									GameOG::CKHkA3Enemy* a3enemy = hook->cast<GameOG::CKHkA3Enemy>();
									auto it = std::find_if(a3enemy->ckhaeEnemySectorCpnts.begin(), a3enemy->ckhaeEnemySectorCpnts.end(), [](auto& ref) -> bool {return (bool)ref; });
									if (it != a3enemy->ckhaeEnemySectorCpnts.end()) {
										GameOG::CKEnemySectorCpnt* cpnt = it->get();
										for (auto& node : cpnt->ckescSceneNodes) {
											auto* nodegeo = node->cast<CAnimatedClone>();
											size_t clindex = getCloneIndex(nodegeo);
											drawClone(clindex);
										}
									}
								}
							}
						}
					}
				}
			}
		}
	}

	if (showPFGraph && kenv.hasClass<CKSrvPathFinding>()) {
		if (CKSrvPathFinding *srvpf = kenv.levelObjects.getFirst<CKSrvPathFinding>()) {
			gfx->setTransformMatrix(camera.sceneMatrix);
			gfx->unbindTexture(0);
			for (auto &pfnode : srvpf->nodes) {
				const auto& lowBBCorner = pfnode->boundingBox.lowCorner;
				const auto& highBBCorner = pfnode->boundingBox.highCorner;
				drawBox(lowBBCorner, highBBCorner);

				float h = highBBCorner.y - lowBBCorner.y;
				float cw = pfnode->getCellWidth();
				float ch = pfnode->getCellHeight();
				for (float y : {h}) {
					for (int z = 1; z < pfnode->numCellsZ; z++) {
						gfx->drawLine3D(lowBBCorner + Vector3(0, y, z*ch), lowBBCorner + Vector3(pfnode->numCellsX*cw, y, z*ch), 0xFF00FFFF);
					}
					for (int x = 1; x < pfnode->numCellsX; x++) {
						gfx->drawLine3D(lowBBCorner + Vector3(x*cw, y, 0), lowBBCorner + Vector3(x*cw, y, pfnode->numCellsZ*ch), 0xFF00FFFF);
					}
				}

				for (int z = 0; z < pfnode->numCellsZ; z++) {
					for (int x = 0; x < pfnode->numCellsX; x++) {
						uint8_t val = pfnode->cells[z*pfnode->numCellsX + x];
						if (val != 1) {
							Vector3 cellsize(pfnode->getCellWidth(), 1, pfnode->getCellHeight());
							ImVec4 igcolor = getPFCellColor(val);
							uint32_t ddcolor = ((int)(igcolor.x * 255.0f) << 16) | ((int)(igcolor.y * 255.0f) << 8) | ((int)(igcolor.z * 255.0f)) | ((int)(igcolor.w * 255.0f) << 24);
							float fx = (float)x, fz = (float)z;
							gfx->drawLine3D(lowBBCorner + Vector3(fx, h, fz)*cellsize, lowBBCorner + Vector3(fx + 1, h, fz + 1)*cellsize, ddcolor);
							gfx->drawLine3D(lowBBCorner + Vector3(fx + 1, h, fz)*cellsize, lowBBCorner + Vector3(fx, h, fz + 1)*cellsize, ddcolor);
						}
					}
				}

				for (auto &pftrans : pfnode->transitions) {
					for (auto &door : pftrans->doors) {
						drawBox(door.sourceBox.lowCorner, door.sourceBox.highCorner, 0xFF00FF00);
						drawBox(door.destinationBox.lowCorner, door.destinationBox.highCorner, 0xFF00FFFF);
					}
				}
			}
		}
	}

	if (showMarkers && kenv.hasClass<CKSrvMarker>()) {
		if (CKSrvMarker *srvMarker = kenv.levelObjects.getFirst<CKSrvMarker>()) {
			gfx->unbindTexture(0);
			gfx->setBlendColor(0xFFFFFF00);
			for (auto &list : srvMarker->lists) {
				for (auto &marker : list) {
					const float angle = decode8bitAngle(marker.orientation1);
					gfx->setTransformMatrix(
						Matrix::getRotationYMatrix(angle)
						* Matrix::getTranslationMatrix(marker.position)
						* camera.sceneMatrix);
					progeocache.getPro(sphereModel->geoList.geometries[0], &protexdict)->draw();
					gfx->drawLine3D(Vector3(0.0f, 0.0f, 0.0f), Vector3(2.0f, 0.0f, 0.0f));
					gfx->drawLine3D(Vector3(2.0f, 0.0f, 0.0f), Vector3(1.5f, 0.0f, 0.5f));
					gfx->drawLine3D(Vector3(2.0f, 0.0f, 0.0f), Vector3(1.5f, 0.0f, -0.5f));
				}
			}
		}
	}
	if (showDetectors) {
		auto drawRectDetector = [this, &drawBox](AARectangle& h) {
			Vector3 dir, side1, side2;
			switch (h.direction | 1) {
			case 1: dir = Vector3(1, 0, 0); side1 = Vector3(0, 1, 0); side2 = Vector3(0, 0, 1); break;
			case 3: dir = Vector3(0, 1, 0); side1 = Vector3(1, 0, 0); side2 = Vector3(0, 0, 1); break;
			case 5: dir = Vector3(0, 0, 1); side1 = Vector3(1, 0, 0); side2 = Vector3(0, 1, 0); break;
			}
			if (h.direction & 1)
				dir *= -1.0f;
			gfx->drawLine3D(h.center, h.center + dir * 4.0f);
			Vector3 corner = side1 * h.length1 + side2 * h.length2;
			drawBox(h.center + corner, h.center - corner);
			};
		if (kenv.version == kenv.KVERSION_XXL1) {
			if (CKSrvDetector* srvDetector = kenv.levelObjects.getFirst<CKSrvDetector>()) {
				ProGeometry* progeoSphere = progeocache.getPro(sphereModel->geoList.geometries[0], &protexdict);
				gfx->setTransformMatrix(camera.sceneMatrix);
				gfx->unbindTexture(0);
				gfx->setBlendColor(0xFF00FF00); // green
				for (auto& aabb : srvDetector->aaBoundingBoxes)
					drawBox(aabb.highCorner, aabb.lowCorner);
				gfx->setBlendColor(0xFF0080FF); // orange
				for (auto& sph : srvDetector->spheres)
					drawBox(sph.center + Vector3(1, 1, 1) * sph.radius, sph.center - Vector3(1, 1, 1) * sph.radius);
				gfx->setBlendColor(0xFFFF00FF); // pink
				for (auto& h : srvDetector->rectangles) {
					drawRectDetector(h);
				}
				//
				gfx->setBlendColor(0xFF00FF00); // green
				for (auto& aabb : srvDetector->aaBoundingBoxes) {
					gfx->setTransformMatrix(Matrix::getTranslationMatrix((aabb.highCorner + aabb.lowCorner) * 0.5f) * camera.sceneMatrix);
					progeoSphere->draw();
				}
				gfx->setBlendColor(0xFF0080FF); // orange
				for (auto& sph : srvDetector->spheres) {
					gfx->setTransformMatrix(Matrix::getTranslationMatrix(sph.center) * camera.sceneMatrix);
					progeoSphere->draw();
				}
				gfx->setBlendColor(0xFFFF00FF); // pink
				for (auto& rect : srvDetector->rectangles) {
					gfx->setTransformMatrix(Matrix::getTranslationMatrix(rect.center) * camera.sceneMatrix);
					progeoSphere->draw();
				}
			}
		}
		if (kenv.hasClass<CKSectorDetector>()) {
			ProGeometry* progeoSphere = progeocache.getPro(sphereModel->geoList.geometries[0], &protexdict);
			gfx->unbindTexture(0);
			int strid = -2;
			for (CKObject* osector : kenv.levelObjects.getClassType<CKSectorDetector>().objects) {
				++strid;
				if (!isSectorShown(strid + 1))
					continue;
				gfx->setTransformMatrix(camera.sceneMatrix);
				CKSectorDetector* sector = osector->cast<CKSectorDetector>();
				for (auto& detector : sector->sdDetectors) {
					auto& geo = detector->dbGeometry;
					if (auto* aabb = std::get_if<AABoundingBox>(&geo->mgShape)) {
						gfx->setBlendColor(0xFF00FF00); // green
						drawBox(aabb->highCorner, aabb->lowCorner);
					}
					else if (auto* sph = std::get_if<BoundingSphere>(&geo->mgShape)) {
						gfx->setBlendColor(0xFF0080FF); // orange
						Vector3 ext = Vector3(1, 1, 1) * sph->radius;
						drawBox(sph->center + ext, sph->center - ext);
					}
					else if (auto* rect = std::get_if<AARectangle>(&geo->mgShape)) {
						gfx->setBlendColor(0xFFFF00FF); // pink
						drawRectDetector(*rect);
					}
				}
				//
				for (auto& detector : sector->sdDetectors) {
					auto& geo = detector->dbGeometry;
					if (auto* aabb = std::get_if<AABoundingBox>(&geo->mgShape)) {
						gfx->setBlendColor(0xFF00FF00); // green
						gfx->setTransformMatrix(Matrix::getTranslationMatrix((aabb->highCorner + aabb->lowCorner) * 0.5f) * camera.sceneMatrix);
						progeoSphere->draw();
					}
					else if (auto* sph = std::get_if<BoundingSphere>(&geo->mgShape)) {
						gfx->setBlendColor(0xFF0080FF); // orange
						gfx->setTransformMatrix(Matrix::getTranslationMatrix(sph->center) * camera.sceneMatrix);
						progeoSphere->draw();
					}
					else if (auto* rect = std::get_if<AARectangle>(&geo->mgShape)) {
						gfx->setBlendColor(0xFFFF00FF); // pink
						gfx->setTransformMatrix(Matrix::getTranslationMatrix(rect->center) * camera.sceneMatrix);
						progeoSphere->draw();
					}
				}
			}
		}
	}

	if (false) {
		gfx->setTransformMatrix(camera.sceneMatrix);
		gfx->setBlendColor(0xFFFFFFFF); // white
		for (CKObject *sobj : kenv.levelObjects.getClassType<CKSector>().objects) {
			CKSector *str = sobj->cast<CKSector>();
			if(str != kenv.levelObjects.getFirst<CKSector>())
				if(str->boundaries.highCorner.x >= str->boundaries.lowCorner.x &&
					str->boundaries.highCorner.y >= str->boundaries.lowCorner.y &&
					str->boundaries.highCorner.z >= str->boundaries.lowCorner.z)
						drawBox(str->boundaries.lowCorner, str->boundaries.highCorner);
		}
	}

	if (showLights && kenv.hasClass<CKGrpLight>()) {
		gfx->unbindTexture(0);
		gfx->setBlendColor(0xFF00FFFF); // yellow
		if (CKGrpLight *grpLight = kenv.levelObjects.getFirst<CKGrpLight>()) {
			auto &points = grpLight->node->cast<CNode>()->geometry->cast<CKParticleGeometry>()->pgPoints;
			ProGeometry *progeo = progeocache.getPro(sphereModel->geoList.geometries[0], &protexdict);
			for (const Vector3 &pnt : points) {
				gfx->setTransformMatrix(Matrix::getTranslationMatrix(pnt) * camera.sceneMatrix);
				progeo->draw();
			}
		}
	}

	RenderAnimation(*this);
}

GameX2::IKGrpEnemy* EditorInterface::getX2PlusEnemyGroup()
{
	CKObject* group = nullptr;
	if (kenv.version == KEnvironment::KVERSION_XXL2) {
		group = kenv.levelObjects.getFirst<GameX2::CKGrpA2Enemy>();
	}
	else if (kenv.version == KEnvironment::KVERSION_ARTHUR) {
		auto& cltype = kenv.levelObjects.getClassType(4, 94);
		group = cltype.objects.empty() ? nullptr : cltype.objects[0];
	}
	else if (kenv.version == KEnvironment::KVERSION_OLYMPIC) {
		group = kenv.levelObjects.getFirst<GameOG::CKGrpA3Enemy>();
	}
	else if (kenv.version == KEnvironment::KVERSION_SPYRO) {
		auto& cltype = kenv.levelObjects.getClassType(4, 41);
		group = cltype.objects.empty() ? nullptr : cltype.objects[0];
	}
	else if (kenv.version == KEnvironment::KVERSION_ALICE) {
		auto& cltype = kenv.levelObjects.getClassType(4, 57);
		group = cltype.objects.empty() ? nullptr : cltype.objects[0];
	}
	return group ? group->dyncast<GameX2::IKGrpEnemy>() : nullptr;
}

bool EditorInterface::openLevel(int number, bool original)
{
	std::error_code ec;
	if (number < 0 || !(std::filesystem::is_regular_file(kenv.levelFile(kenv.gamePath, number), ec)
		|| (!original && std::filesystem::is_regular_file(kenv.levelFile(kenv.outGamePath, number), ec))))
		return false;
	selGeometry = nullptr;
	selNode = nullptr;
	selBeaconSector = -1;
	selGround = nullptr;
	selectedSquad = nullptr;
	selectedX2Squad = nullptr;
	selectedPFGraphNode = nullptr;
	selectedMarkerIndex = -1;
	selectedHook = nullptr;
	selectedGroup = nullptr;
	selectedTrigger = nullptr;
	selectedShapeType = -1;
	selectedShapeIndex = -1;
	selClones.clear();
	rayHits.clear();
	nearestRayHit = nullptr;

	progeocache.clear();
	gndmdlcache.clear();
	if (!kenv.openLevel(number, original))
		return false;
	levelNum = number;
	foreignLevel = false;
	prepareLevelGfx();
	return true;
}

std::string EditorInterface::saveQuestion() const
{
	if (foreignLevel)
		return fmt::format("This is the level of the host you edited together with.\n\nSaving it here replaces your own level {}. Do you want that?", levelNum);
	if (kenv.openedLevel >= 0 && levelNum != kenv.openedLevel)
		return fmt::format("Level {} is open, but the level number says {}.\n\nDo you really want to save level {} as level {}?", kenv.openedLevel, levelNum, kenv.openedLevel, levelNum);
	if (kenv.openedVersion == KEnvironment::LevelVersion::ORIGINAL && kenv.savedVersion(levelNum) == KEnvironment::LevelVersion::OWN)
		return fmt::format("You opened the original of level {}, but you also have your own saved version.\n\nSaving now replaces your own version. Do you want that?", levelNum);
	if (kenv.version >= KEnvironment::KVERSION_ARTHUR)
		for (CKObject* object : kenv.levelObjects.getClassType<CKTrigger>().objects)
			if (!object->cast<CKTrigger>()->condition)
				return fmt::format("The trigger \"{}\" has nothing under WHEN. The game crashes with it.\n\nBetter remove it first. Save anyway?", kenv.getObjectName(object));
	return "";
}

const std::string& EditorInterface::openedLevelText()
{
	const auto key = std::make_tuple(levelLoads, levelSaves, kenv.openedLevel);
	if (key == openedTextKey)
		return openedText;
	openedTextKey = key;
	openedText.clear();
	if (kenv.openedLevel < 0)
		return openedText;
	openedText = fmt::format("Level {}, ", kenv.openedLevel);
	if (kenv.openedVersion != KEnvironment::LevelVersion::OWN)
		return openedText += "original";
	openedText += "your version";
	struct _stat64 info;
	tm when;
	char date[40];
	if (!_wstat64(kenv.levelFile(kenv.outGamePath, kenv.openedLevel).c_str(), &info) && !localtime_s(&when, &info.st_mtime)
		&& strftime(date, sizeof(date), " (saved %d %b, %H:%M)", &when))
		openedText += date;
	return openedText;
}

void EditorInterface::IGMain()
{
	static uint32_t lastMessageTime;
	static std::string lastMessage;

	if (const std::string& opened = openedLevelText(); !opened.empty())
		ImGui::TextWrapped("Open: %s", opened.c_str());
	ImGui::InputInt("Level number##LevelNum", &levelNum);
	const bool load = ImGui::Button("Load");
	ImGui::SetItemTooltip("Opens your saved version of this level. If there is none, opens the original.");
	ImGui::SameLine();
	ImGui::BeginDisabled(!kenv.hasOriginalLevel(levelNum));
	const bool loadOriginal = ImGui::Button("Load original");
	ImGui::EndDisabled();
	if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled))
		ImGui::SetTooltip("Opens the level of the original game. Your saved version stays as it is until you save.");
	if (load || loadOriginal) {
		if (openLevel(levelNum, loadOriginal)) {
			lastMessage = "Loaded!";
			lastMessageTime = SDL_GetTicks();
		}
		else
			MsgBox_Ok(g_window, fmt::format("Level {} does not exist.", levelNum).c_str(), MsgBoxIcon::Error);
	}
	ImGui::SameLine();
	if (ImGui::Button("Save")) {
		bool doit = noSaving.empty();
		if (!doit) MsgBox_Ok(g_window, noSaving.c_str(), MsgBoxIcon::Information);
		const std::string question = saveQuestion();
		if (doit && !question.empty())
			doit = MsgBox_YesNo(g_window, question.c_str(), MsgBoxIcon::Warning) == MsgBoxButton::Yes;
		// Check for level's folder existence and create it if it doesn't exist
		auto dir = std::filesystem::u8path(kenv.outGamePath) / fmt::format("LVL{:03d}", levelNum);
		if (doit && !std::filesystem::is_directory(dir)) {
			std::string msg = fmt::format("The following folder:\n\n{}\n\nis missing. Do you want to create it and then save as Level {}?\n\nNote: Language files won't be created.", dir.string(), levelNum);
			const MsgBoxButton boxResult = MsgBox_YesNo(g_window, msg.c_str(), MsgBoxIcon::Warning);
			if (boxResult == MsgBoxButton::Yes) {
				std::filesystem::create_directory(dir);
			} else {
				doit = false;
			}
		}
		// Do the save!
		if (doit) {
			if (shell)
				shell->beforeSave(*this);
			kenv.saveLevel(levelNum);
			if (shell)
				shell->afterSave(*this);
			kenv.openedLevel = levelNum;
			kenv.openedVersion = KEnvironment::LevelVersion::OWN;
			++levelSaves;

			lastMessage = "Saved!";
			lastMessageTime = SDL_GetTicks();
		}
	}
	if (kenv.platform == kenv.PLATFORM_PC && !kenv.isRemaster && kenv.version <= KEnvironment::KVERSION_OLYMPIC) {
		ImGui::SameLine();
		if (ImGui::Button("Test")) {
			bool success = launcher.loadLevel(levelNum);
			if (!success) {
				MsgBox_Ok(g_window, "The GameModule could not be launched!\nBe sure the path to the GameModule is correctly set in the project file.", MsgBoxIcon::Error);
			}
		}
	}
	if (!lastMessage.empty()) {
		ImGui::SameLine();
		const uint32_t timeout = 2000u;
		const uint32_t curTime = SDL_GetTicks();
		const float intensity = std::clamp(4.0f - 4.0f * (float)(curTime - lastMessageTime) / (float)timeout, 0.0f, 1.0f);
		ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, intensity), "%s", lastMessage.c_str());
		if (curTime - lastMessageTime > timeout)
			lastMessage.clear();
	}
	ImGui::Separator();
	ImGui::DragFloat3("Cam pos", &camera.position.x, 0.1f);
	ImGui::DragFloat3("Cam ori", &camera.orientation.x, 0.1f);
	ImGui::DragFloat("Cam speed", &_camspeed, 0.1f);
	ImGui::DragFloatRange2("Depth range", &camera.nearDist, &camera.farDist);
	ImGui::Checkbox("Orthographic", &camera.orthoMode); ImGui::SameLine();
	if (ImGui::Button("Top-down view")) {
		camera.orientation = Vector3(-1.5707f, 0.0f, 0.0f);
	}
	ImGui::Separator();
	ImGui::RadioButton("Move", &guizmoOperation, 0);
	ImGui::SameLine();
	ImGui::RadioButton("Rotate", &guizmoOperation, 1);
	ImGui::SameLine();
	ImGui::RadioButton("Scale", &guizmoOperation, 2);
	if (shell) {
		ImGui::SameLine();
		const bool possible = shell->canResize(*this);
		ImGui::BeginDisabled(!possible);
		ImGui::RadioButton("Resize", &guizmoOperation, 3);
		ImGui::EndDisabled();
		if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
			ImGui::SetTooltip(possible ? "Drag a side or a corner of the flat ground. The opposite side stays where it is." : "Only for flat grounds: select one first.");
	}
	ImGui::DragFloat3("Cursor", &cursorPosition.x, 0.1f);
	ImGui::AlignTextToFramePadding();
	ImGui::TextUnformatted("Selected:");
	ImGui::SameLine();
	ImGui::BeginDisabled(!nearestRayHit || nearestRayHit->getTypeID() == 0);
	if (ImGui::Button("Details") && nearestRayHit && !(shell && shell->showDetails(*this))) {
		nearestRayHit->onDetails();
	}
	ImGui::EndDisabled();
	if (nearestRayHit && nearestRayHit->getTypeID() != 0) {
		ImGui::TextUnformatted(nearestRayHit->getInfo().c_str());
	}
	else {
		ImGui::TextDisabled("nothing selected");
	}
	ImGui::Separator();
	ImGui::TextUnformatted("Sectors:");
	IGSectorSelector();
	ImGui::Checkbox("Scene nodes", &showNodes); ImGui::SameLine();
	ImGui::Checkbox("Textures", &showTextures); ImGui::SameLine();
	ImGui::Checkbox("Alpha clip", &enableAlphaClip);
	ImGui::Checkbox("Invisible nodes", &showInvisibleNodes); ImGui::SameLine();
	ImGui::Checkbox("Clone nodes", &showClones);
	if (kenv.hasClass<CSGBkgRootNode>()) {
		ImGui::Checkbox("Far background", &showBackgrounds);
		if (ImGui::IsItemHovered())
			ImGui::SetTooltip("Sky and scenery that is far away in the game.\nThe editor shows it inside the level, so it is hidden at first.");
	}
	ImGui::Checkbox("Beacons", &showBeacons); ImGui::SameLine();
	ImGui::Checkbox("Beacon kluster bounds", &showBeaconKlusterBounds); //ImGui::SameLine();
	ImGui::Checkbox("Grounds", &showGrounds); ImGui::SameLine();
	ImGui::Checkbox("Gnd bounds", &showGroundBounds); ImGui::SameLine();
	ImGui::Checkbox("Dynamic Gnd", &showDynamicGrounds); ImGui::SameLine();
	ImGui::Checkbox("Infinite walls", &showInfiniteWalls);
	ImGui::Checkbox("Sas bounds", &showSasBounds); ImGui::SameLine();
	ImGui::Checkbox("Lines & splines", &showLines); //ImGui::SameLine();
	ImGui::Checkbox("Squads + choreos", &showSquadChoreos); ImGui::SameLine();
	ImGui::Checkbox("Squad bounds", &showSquadBoxes);
	ImGui::Checkbox("MsgAction bounds", &showMsgActionBoxes);
	if (kenv.version >= kenv.KVERSION_XXL2) {
		ImGui::PushItemWidth(ImGui::CalcItemWidth() * 0.5f);
		ImGui::InputInt("##ShowingChoreo", &showingChoreography); ImGui::SameLine();
		ImGui::InputInt("Choreo/Key", &showingChoreoKey);
		ImGui::PopItemWidth();
	}
	else
		ImGui::InputInt("Choreo key", &showingChoreoKey);
	ImGui::Checkbox("Pathfinding graph", &showPFGraph); ImGui::SameLine();
	ImGui::Checkbox("Markers", &showMarkers); ImGui::SameLine();
	ImGui::Checkbox("Detectors", &showDetectors);
	ImGui::Checkbox("Lights", &showLights);
}

void EditorInterface::IGLocaleEditor()
{
	if (!g_localeEditor)
		g_localeEditor = std::make_unique<LocaleEditor>(kenv, gfx, g_window);
	g_localeEditor->gui();
}

void EditorInterface::checkNodeRayCollision(CKSceneNode * node, const Vector3 &rayDir, const Matrix &matrix)
{
	for(; node; node = node->next.get()) {
		if (!showBackgrounds && node->isSubclassOf<CSGBkgRootNode>())
			continue;
		Matrix nodeTransform = node->transform;
		nodeTransform.m[0][3] = nodeTransform.m[1][3] = nodeTransform.m[2][3] = 0.0f;
		nodeTransform.m[3][3] = 1.0f;
		Matrix globalTransform = nodeTransform * matrix;

		auto checkGeo = [this,node,&rayDir,&globalTransform](RwGeometry *rwgeo) {
			Vector3 sphereSize = globalTransform.getScalingVector() * rwgeo->sphereRadius;
			if (rayIntersectsSphere(camera.position, rayDir, rwgeo->spherePos.transform(globalTransform), std::max({ sphereSize.x, sphereSize.y, sphereSize.z }))) {
				for (auto &tri : rwgeo->tris) {
					std::array<Vector3, 3> trverts;
					for (int i = 0; i < 3; i++)
						trverts[i] = rwgeo->verts[tri.indices[i]].transform(globalTransform);
					auto ixres = getRayTriangleIntersection(camera.position, rayDir, trverts[0], trverts[1], trverts[2]);
					if (ixres.has_value()) {
						CKSceneNode *tosel = node;
						if (!tosel->isSubclassOf<CSGSectorRoot>()) {
							while (!tosel->parent->isSubclassOf<CSGSectorRoot>() && !tosel->parent->isSubclassOf<CZoneNode>())
								tosel = tosel->parent.get();
							rayHits.push_back(std::make_unique<NodeSelection>(*this, *ixres, shell ? mainNode(tosel) : tosel, node));
						}
						else { // non-editable selection for sector root to still let the user to set cursor position there
							rayHits.push_back(std::make_unique<UISelection>(*this, *ixres));
						}
					}
				}
			}
		};

		if (showInvisibleNodes || !IsNodeInvisible(node, kenv.version >= 2)) {
			if (node->isSubclassOf<CClone>() || node->isSubclassOf<CAnimatedClone>()) {
				if (showClones) {
					CCloneManager *clm = kenv.levelObjects.getFirst<CCloneManager>();
					//auto it = std::find_if(clm->_clones.begin(), clm->_clones.end(), [node](const kobjref<CSGBranch> &ref) {return ref.get() == node; });
					//assert(it != clm->_clones.end());
					//size_t clindex = it - clm->_clones.begin();
					int clindex = nodeCloneIndexMap.at((CSGBranch*)node);
					for (uint32_t part : clm->_team.dongs[clindex].bongs)
						if (part != 0xFFFFFFFF) {
							RwGeometry *rwgeo = clm->_teamDict._bings[part]._clump.atomic.geometry.get();
							checkGeo(rwgeo);
						}
				}
			}
			else if (node->isSubclassOf<CNode>() /*&& !node->isSubclassOf<CSGSectorRoot>()*/) {
				for (CKAnyGeometry *kgeo = node->cast<CNode>()->geometry.get(); kgeo; kgeo = kgeo->nextGeo.get()) {
					CKAnyGeometry *rgeo = kgeo->duplicateGeo ? kgeo->duplicateGeo.get() : kgeo;
					if (auto& clump = rgeo->clump)
						if (RwGeometry *rwgeo = clump->atomic.geometry.get())
							checkGeo(rwgeo);
				}
			}
			if (node->isSubclassOf<CSGBranch>()) {
				checkNodeRayCollision(node->cast<CSGBranch>()->child.get(), rayDir, globalTransform);
			}
			if (CAnyAnimatedNode *anyanimnode = node->dyncast<CAnyAnimatedNode>()) {
				checkNodeRayCollision(anyanimnode->branchs.get(), rayDir, globalTransform);
			}
		}
	}
}

void EditorInterface::checkMouseRay()
{
	Vector3 rayDir = getRay(camera, g_window);
	numRayHits = 0;
	rayHits.clear();
	nearestRayHit = nullptr;

	auto checkOnSector = [this,&rayDir](KObjectList &objlist) {
		// Nodes
		if(showNodes && kenv.hasClass<CSGSectorRoot>() && kenv.hasClass<CKGeometry>())
			checkNodeRayCollision(objlist.getFirst<CSGSectorRoot>(), rayDir, Matrix::getIdentity());

		// Beacons
		if (showBeacons && kenv.hasClass<CKBeaconKluster>()) {
			for (CKBeaconKluster *kluster = objlist.getFirst<CKBeaconKluster>(); kluster; kluster = kluster->nextKluster.get()) {
				int nbing = 0;
				for (auto &bing : kluster->bings) {
					if (bing.active) {
						int nbeac = 0;
						for (auto &beacon : bing.beacons) {
							Vector3 pos = Vector3(beacon.posx, beacon.posy, beacon.posz) * 0.1f;
							pos.y += 0.5f;
							std::optional<Vector3> rsi;
							if (bing.handler->isSubclassOf<CKCrateCpnt>()) {
								Vector3 lc = pos - Vector3(0.5f, 0.5f, 0.5f);
								Vector3 hc = pos + Vector3(0.5f, (float)(beacon.params & 7) - 0.5f, 0.5f);
								rsi = getRayAABBIntersection(camera.position, rayDir, hc, lc);
							}
							else {
								rsi = getRaySphereIntersection(camera.position, rayDir, pos, 0.5f);
							}
							if (rsi.has_value()) {
								rayHits.push_back(std::make_unique<BeaconSelection>(*this, *rsi, bing.sectorIndex, bing.klusterIndex, nbing, nbeac));
							}
							nbeac++;
						}
					}
					nbing++;
				}
			}
		}

		// Grounds
		if ((showGroundBounds || showGrounds) && kenv.hasClass<CKMeshKluster>()) {
			if (CKMeshKluster *mkluster = objlist.getFirst<CKMeshKluster>()) {
				for (auto &ground : mkluster->grounds) {
					if (!showDynamicGrounds && ground->isSubclassOf<CDynamicGround>())
						continue;
					std::optional<Matrix> transform;
					if (auto* dynGround = ground->dyncast<CDynamicGround>()) {
						transform = dynGround->getTransform();
					}
					auto rbi = getRayAABBIntersection(camera.position, rayDir, ground->aabb.highCorner, ground->aabb.lowCorner);
					if (rbi.has_value() || transform) {
						for (auto &tri : ground->triangles) {
							Vector3 v0 = ground->vertices[tri.indices[0]];
							Vector3 v1 = ground->vertices[tri.indices[1]];
							Vector3 v2 = ground->vertices[tri.indices[2]];
							if (transform) {
								v0 = v0.transform(*transform);
								v1 = v1.transform(*transform);
								v2 = v2.transform(*transform);
							}
							auto rti = getRayTriangleIntersection(camera.position, rayDir, v0, v2, v1);
							if(rti.has_value())
								rayHits.push_back(std::make_unique<GroundSelection>(*this, *rti, ground.get()));
						}
					}
				}
			}
		}
	};

	checkOnSector(kenv.levelObjects);
	for (int str = 0; str < (int)kenv.numSectors; str++)
		if (isSectorShown(str + 1))
			checkOnSector(kenv.sectorObjects[str]);

	// Squads
	if (showSquadChoreos && kenv.hasClass<CKGrpEnemy>()) {
		if (CKGrpEnemy *grpEnemy = kenv.levelObjects.getFirst<CKGrpEnemy>()) {
			for (CKGroup *grp = grpEnemy->childGroup.get(); grp; grp = grp->nextGroup.get()) {
				if (CKGrpSquadEnemy *squad = grp->dyncast<CKGrpSquadEnemy>()) {
					Vector3 sqpos = squad->mat1.getTranslationVector();
					RwGeometry *rwgeo = swordModel->geoList.geometries[0].get();
					if (rayIntersectsSphere(camera.position, rayDir, rwgeo->spherePos.transform(squad->mat1), rwgeo->sphereRadius)) {
						for (auto &tri : rwgeo->tris) {
							std::array<Vector3, 3> trverts;
							for (int i = 0; i < 3; i++)
								trverts[i] = rwgeo->verts[tri.indices[i]].transform(squad->mat1);
							auto ixres = getRayTriangleIntersection(camera.position, rayDir, trverts[0], trverts[1], trverts[2]);
							if (ixres.has_value()) {
								rayHits.push_back(std::make_unique<SquadSelection>(*this, *ixres, squad));
								break;
							}
						}
					}
					if (showingChoreoKey >= 0 && showingChoreoKey < (int)squad->choreoKeys.size()) {
						int spotIndex = 0;
						for (auto &slot : squad->choreoKeys[showingChoreoKey]->slots) {
							Vector3 trpos = slot.position.transform(squad->mat1);
							auto rbi = getRayAABBIntersection(camera.position, rayDir, trpos + Vector3(1, 2, 1), trpos - Vector3(1, 0, 1));
							if (rbi.has_value()) {
								rayHits.push_back(std::make_unique<X1ChoreoSpotSelection>(*this, *rbi, squad, spotIndex));
							}
							spotIndex++;
						}
					}
				}
			}
		}
	}

	// Squads XXL2+
	if (showSquadChoreos) {
		if (auto* grpEnemy = getX2PlusEnemyGroup()) {
			for (int sectorIndex = 0; sectorIndex <= kenv.numSectors; ++sectorIndex) {
				if (isSectorShown(sectorIndex)) {
					auto* fightZoneRoot = grpEnemy->fightZoneGroups.at(sectorIndex).get();
					for (CKGroup* grp1 = fightZoneRoot->childGroup.get(); grp1; grp1 = grp1->nextGroup.get()) {
						if (auto* fightZone = grp1->dyncast<GameX2::CKGrpFightZone>()) {
							for (CKGroup* grp2 = fightZone->childGroup.get(); grp2; grp2 = grp2->nextGroup.get()) {
								if (auto* squad = grp2->dyncast<CKGrpSquadX2>()) {
									if (showingChoreography < squad->phases.size()) {
										auto& phase = squad->phases[showingChoreography];
										Vector3 squadPosition = phase.mat.getTranslationVector();
										RwGeometry* rwgeo = swordModel->geoList.geometries[0].get();
										if (rayIntersectsSphere(camera.position, rayDir, rwgeo->spherePos.transform(phase.mat), rwgeo->sphereRadius)) {
											for (auto& tri : rwgeo->tris) {
												std::array<Vector3, 3> trverts;
												for (int i = 0; i < 3; i++)
													trverts[i] = rwgeo->verts[tri.indices[i]].transform(phase.mat);
												auto ixres = getRayTriangleIntersection(camera.position, rayDir, trverts[0], trverts[1], trverts[2]);
												if (ixres.has_value()) {
													rayHits.push_back(std::make_unique<X2SquadSelection>(*this, *ixres, squad));
													break;
												}
											}
										}
										if (showingChoreoKey >= 0 && showingChoreoKey < (int)phase.choreography->keys.size()) {
											int spotIndex = 0;
											for (auto& slot : phase.choreography->keys[showingChoreoKey]->slots) {
												Vector3 trpos = slot.position.transform(phase.mat);
												auto rbi = getRayAABBIntersection(camera.position, rayDir, trpos + Vector3(1, 2, 1), trpos - Vector3(1, 0, 1));
												if (rbi.has_value()) {
													// Single places only together with the old window that is made for them
													if (shell && !wndShowSquads) rayHits.push_back(std::make_unique<X2SquadSelection>(*this, *rbi, squad));
													else rayHits.push_back(std::make_unique<X2ChoreoSpotSelection>(*this, *rbi, squad, spotIndex));
												}
												spotIndex++;
											}
										}
									}
								}
							}
						}
					}
				}
			}
		}
	}

	if (shell && showSquadChoreos)
		for (auto& spot : shell->spots(*this))
			if (auto hit = getRaySphereIntersection(camera.position, rayDir, SpotSelection::middle(spot), 0.5f))
				rayHits.push_back(std::make_unique<SpotSelection>(*this, *hit, spot.owner, spot.number));

	// Markers
	if (showMarkers && kenv.hasClass<CKSrvMarker>()) {
		if (CKSrvMarker *srvMarker = kenv.levelObjects.getFirst<CKSrvMarker>()) {
			for (auto &list : srvMarker->lists) {
				int markerIndex = 0;
				for (auto &marker : list) {
					auto rsi = getRaySphereIntersection(camera.position, rayDir, marker.position, 0.5f);
					if (rsi.has_value()) {
						rayHits.push_back(std::make_unique<MarkerSelection>(*this, *rsi, markerIndex));
					}
					markerIndex += 1;
				}
			}
		}
	}

	// XXL1 Light hooks
	if (showLights && kenv.hasClass<CKGrpLight>()) {
		if (CKGrpLight* grpLight = kenv.levelObjects.getFirst<CKGrpLight>()) {
			auto& points = grpLight->node->cast<CNode>()->geometry->cast<CKParticleGeometry>()->pgPoints;
			int lightIndex = 0;
			for (const Vector3& pnt : points) {
				auto rsi = getRaySphereIntersection(camera.position, rayDir, pnt, 0.5f);
				if (rsi.has_value()) {
					rayHits.push_back(std::make_unique<HkLightSelection>(*this, *rsi, grpLight, lightIndex));
				}
				lightIndex += 1;
			}
		}
	}

	// XXL1 Detectors
	if (showDetectors && kenv.version == kenv.KVERSION_XXL1 && kenv.hasClass<CKSrvDetector>()) {
		if (CKSrvDetector* srvDetector = kenv.levelObjects.getFirst<CKSrvDetector>()) {
			size_t i = 0;
			for (auto& aabb : srvDetector->aaBoundingBoxes) {
				Vector3 center = (aabb.highCorner + aabb.lowCorner) * 0.5f;
				auto rsi = getRaySphereIntersection(camera.position, rayDir, center, 0.5f);
				if (rsi.has_value()) {
					rayHits.push_back(std::make_unique<X1DetectorSelection>(*this, *rsi, X1DetectorSelection::BOUNDINGBOX, i));
				}
				++i;
			}
			i = 0;
			for (auto& sph : srvDetector->spheres) {
				auto rsi = getRaySphereIntersection(camera.position, rayDir, sph.center, 0.5f);
				if (rsi.has_value()) {
					rayHits.push_back(std::make_unique<X1DetectorSelection>(*this, *rsi, X1DetectorSelection::SPHERE, i));
				}
				++i;
			}
			i = 0;
			for (auto& rect : srvDetector->rectangles) {
				auto rsi = getRaySphereIntersection(camera.position, rayDir, rect.center, 0.5f);
				if (rsi.has_value()) {
					rayHits.push_back(std::make_unique<X1DetectorSelection>(*this, *rsi, X1DetectorSelection::RECTANGLE, i));
				}
				++i;
			}
		}
	}

	// XXL2 Detectors
	if (showDetectors && kenv.hasClass<CKSectorDetector>()) {
		int strid = -2;
		for (CKObject* osector : kenv.levelObjects.getClassType<CKSectorDetector>().objects) {
			++strid;
			if (!isSectorShown(strid + 1))
				continue;
			CKSectorDetector* sector = osector->cast<CKSectorDetector>();
			for (auto& detector : sector->sdDetectors) {
				CMultiGeometry* geo = detector->dbGeometry.get();
				Vector3 center;
				if (auto* aabb = std::get_if<AABoundingBox>(&geo->mgShape)) {
					center = (aabb->highCorner + aabb->lowCorner) * 0.5f;
				}
				else if (auto* sph = std::get_if<BoundingSphere>(&geo->mgShape)) {
					center = sph->center;
				}
				else if (auto* rect = std::get_if<AARectangle>(&geo->mgShape)) {
					center = rect->center;
				}
				auto rsi = getRaySphereIntersection(camera.position, rayDir, center, 0.5f);
				if (rsi.has_value()) {
					rayHits.push_back(std::make_unique<X2DetectorSelection>(*this, *rsi, geo, detector.get()));
				}
			}
		}
	}

	if (!rayHits.empty()) {
		auto comp = [this](const std::unique_ptr<UISelection> &a, const std::unique_ptr<UISelection> &b) -> bool {
			return (camera.position - a->hitPosition).len3() < (camera.position - b->hitPosition).len3();
		};
		nearestRayHit = std::min_element(rayHits.begin(), rayHits.end(), comp)->get();
		cursorPosition = nearestRayHit->hitPosition;
	}
}

}
