#include "AddThings.h"
#include "Fences.h"
#include "Terrain.h"
#include "WalkingMap.h"
#include "Logic.h"
#include "Names.h"
#include "Describe.h"
#include "Lift.h"
#include "Breakable.h"
#include "Character.h"

#include "EditorInterface.h"
#include "File.h"
#include "KEnvironment.h"
#include "CKUtils.h"
#include "CoreClasses/CKDictionary.h"
#include "CoreClasses/CKGeometry.h"
#include "CoreClasses/CKGraphical.h"
#include "CoreClasses/CKGroup.h"
#include "CoreClasses/CKHook.h"
#include "CoreClasses/CKLogic.h"
#include "CoreClasses/CKNode.h"
#include "CoreClasses/CKService.h"
#include "GameClasses/CKGameOG.h"
#include "GameClasses/CKGameX2.h"

#include <fmt/format.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <limits>
#include <cstring>
#include <map>
#include <memory>
#include <sstream>
#include <set>

using namespace arthuritis;
using EditorUI::EditorInterface;
using GameX2::CKHkDoor;
using GameX2::CKHkPressionStone;
using GameOG::CKHkArLedge;
using GameOG::CKHkArPushStack;
using GameOG::CKHkArBar;
using GameOG::CKGrpArPushStack;
using GameOG::CKHkArBridge;
using GameOG::CKHkArFightDoor;
using GameOG::CKHkArHeroCage;
using GameOG::CKHkArSequenceMgr;
using GameOG::CKHkArCameraBeacon;
using GameOG::CKArFightDoorCpnt;
using GameX2::CKHkPlatform;
using GameX2::CKHkCrumblyZone;
using GameX2::CKHkDynamicObject;
using GameX2::CKHkMovableCharacter;
using GameX2::CKCrumblyZoneCpnt;
using GameOG::CKArLight;
using GameOG::CKArLightCpnt;
using GameOG::CKGrpArMeca;
using GameOG::CKHkArFixedMirror;
using GameOG::CKHkArTurningMirror;
using GameOG::CKHkArLightRay;
using GameOG::CKHkArReceptacle;
using GameOG::CKHkArSoldier;
using GameOG::CKArEnemyCpnt;
using GameOG::CKGrpArEnemy;
using GameX2::CKGrpFightZone;

namespace {
	const float LIGHT_ABOVE_FLOOR = 1.0f;	// rays leave and hit at this height, so that things on the same floor always fit together
	const float PLATE_ABOVE_FLOOR = 0.11f;	// a pressed stone must stay above the floor. 0.11 was tried in the game by the user

	struct BytesFile : File {
		std::vector<uint8_t> bytes;
		size_t position = 0;
		void read(void* out, size_t length) override {}
		void write(const void* in, size_t length) override
		{
			if (position + length > bytes.size()) bytes.resize(position + length);
			memcpy(bytes.data() + position, in, length);
			position += length;
		}
		void seek(size_t pos, int mode) override { position = mode == SEEK_SET ? pos : mode == SEEK_CUR ? position + pos : bytes.size() + pos; }
		size_t tell() override { return position; }
	};

	template <class T> T* boundTo(const KPostponedRef<T>& ref) { return ref.bound ? ref.get() : nullptr; }

	std::string shortOriginal(const KEnvironment& kenv, CKObject* object)
	{
		std::string name = kenv.getObjectName(object);
		return name.substr(0, name.find(" ("));
	}

	// Gives a new object a name, at the place in the list and with a number like the objects of the game have
	void giveName(KEnvironment& kenv, CKObject* object, std::string name)
	{
		const int sector = kenv.getObjectSector(object);
		auto& list = sector >= 0 ? kenv.sectorObjNames[sector] : kenv.levelObjNames;
		uint32_t number = 0;
		auto count = [&](const KEnvironment::ObjNameList& names) {
			for (auto& [other, info] : names.dict)
				if (other != object && other->getClassFullID() == object->getClassFullID() && info.anotherId < (1u << 20))
					number = std::max(number, info.anotherId + 1);
		};
		count(kenv.levelObjNames);
		for (auto& names : kenv.sectorObjNames) count(names);
		auto& info = list.dict[object];
		info.name = std::move(name);
		info.anotherId = number;
		std::erase(list.order, object);
		auto last = std::find_if(list.order.rbegin(), list.order.rend(), [&](CKObject* other) { return other && other->getClassFullID() == object->getClassFullID(); });
		list.order.insert(last.base() == list.order.begin() ? list.order.end() : last.base(), object);
	}

	std::vector<CKHook*> hooksOfGame(KEnvironment& kenv)
	{
		std::vector<CKHook*> hooks;
		if (kenv.version == KEnvironment::KVERSION_ARTHUR) {
			for (CKObject* object : kenv.levelObjects.getClassType<CKHkPressionStone>().objects) hooks.push_back(object->cast<CKHkPressionStone>());
			for (CKObject* object : kenv.levelObjects.getClassType<CKHkDoor>().objects) hooks.push_back(object->cast<CKHkDoor>());
			for (CKObject* object : kenv.levelObjects.getClassType<CKHkArLedge>().objects) hooks.push_back(object->cast<CKHkArLedge>());
			for (CKObject* object : kenv.levelObjects.getClassType<CKHkArPushStack>().objects) hooks.push_back(object->cast<CKHkArPushStack>());
			for (CKObject* object : kenv.levelObjects.getClassType<CKHkArBar>().objects) hooks.push_back(object->cast<CKHkArBar>());
			for (CKObject* object : kenv.levelObjects.getClassType<CKHkPlatform>().objects) hooks.push_back(object->cast<CKHkPlatform>());
			for (CKObject* object : kenv.levelObjects.getClassType<CKHkArBridge>().objects) hooks.push_back(object->cast<CKHkArBridge>());
			for (CKObject* object : kenv.levelObjects.getClassType<CKHkArLightRay>().objects) hooks.push_back(object->cast<CKHkArLightRay>());
			for (CKObject* object : kenv.levelObjects.getClassType<CKHkArReceptacle>().objects) hooks.push_back(object->cast<CKHkArReceptacle>());
			for (CKObject* object : kenv.levelObjects.getClassType<CKHkArFixedMirror>().objects) hooks.push_back(object->cast<CKHkArFixedMirror>());
			for (CKObject* object : kenv.levelObjects.getClassType<CKHkArTurningMirror>().objects) hooks.push_back(object->cast<CKHkArTurningMirror>());
			for (CKObject* object : kenv.levelObjects.getClassType<CKHkCrumblyZone>().objects) hooks.push_back(object->cast<CKHkCrumblyZone>());
			for (CKObject* object : kenv.levelObjects.getClassType<CKHkDynamicObject>().objects) hooks.push_back(object->cast<CKHkDynamicObject>());
			for (CKObject* object : kenv.levelObjects.getClassType<CKHkMovableCharacter>().objects) hooks.push_back(object->cast<CKHkMovableCharacter>());
		}
		return hooks;
	}

	CKArLight* lightOf(CKHook* hook)
	{
		if (CKHkArLightRay* ray = hook->dyncast<CKHkArLightRay>()) return ray;
		if (CKHkArReceptacle* receptacle = hook->dyncast<CKHkArReceptacle>()) return receptacle;
		if (CKHkArFixedMirror* mirror = hook->dyncast<CKHkArFixedMirror>()) return mirror;
		if (CKHkArTurningMirror* mirror = hook->dyncast<CKHkArTurningMirror>()) return mirror;
		return nullptr;
	}

	// The thing, and the rays or camera beacons that belong to it
	std::vector<CKHook*> withRays(CKHook* hook)
	{
		std::vector<CKHook*> list = { hook };
		if (CKHkArFixedMirror* mirror = hook->dyncast<CKHkArFixedMirror>())
			for (auto& ray : mirror->mirrorRays)
				if (ray) list.push_back(ray.get());
		if (CKHkArTurningMirror* mirror = hook->dyncast<CKHkArTurningMirror>(); mirror && mirror->turnRay) list.push_back(mirror->turnRay.get());
		if (CKHkArFightDoor* gate = hook->dyncast<CKHkArFightDoor>())
			for (auto& look : gate->gateLooks)
				if (look.camera) list.push_back(look.camera.get());
		if (CKHkArHeroCage* cage = hook->dyncast<CKHkArHeroCage>(); cage && cage->cageCamera) list.push_back(cage->cageCamera.get());
		return list;
	}

	CKObject* sphereOf(CKHook* hook)
	{
		if (CKHkArBar* bar = hook->dyncast<CKHkArBar>()) return bar->barSphere.get();
		if (CKHkArReceptacle* receptacle = hook->dyncast<CKHkArReceptacle>()) return receptacle->receptacleSphere.get();
		if (CKHkArFixedMirror* mirror = hook->dyncast<CKHkArFixedMirror>()) return mirror->mirrorSphere.get();
		if (CKHkArTurningMirror* mirror = hook->dyncast<CKHkArTurningMirror>()) return mirror->turnSphere.get();
		if (CKHkCrumblyZone* breakable = hook->dyncast<CKHkCrumblyZone>()) return boundTo(breakable->ckhczUnk4);	// a box
		if (CKHkMovableCharacter* character = hook->dyncast<CKHkMovableCharacter>()) return character->ckhmcUnk27.get();
		if (CKHkArHeroCage* cage = hook->dyncast<CKHkArHeroCage>()) return cage->cageBall.get();
		return nullptr;
	}

	CKGroup* groupOf(CKHook* hook, CKGroup* group)
	{
		for (CKHook* h = group->childHook.get(); h; h = h->next.get())
			if (h == hook) return group;
		for (CKGroup* child = group->childGroup.get(); child; child = child->nextGroup.get())
			if (CKGroup* found = groupOf(hook, child)) return found;
		return nullptr;
	}

	// Many models are stored once, and the others of the same kind in that sector borrow it
	CKAnyGeometry* lender(CKAnyGeometry* geo)
	{
		while (geo->duplicateGeo) geo = geo->duplicateGeo.get();
		return geo;
	}

	// The parts are the simplest kinds only: a node with models, and children of the same kind
	// Bars also have a weight that is moved by an animation
	// What plays the animation of a model: one controller, or a blender with two of them inside
	bool simplePlayer(CKObject* player, CAnimatedNode* node, CKObject* owner = nullptr, int depth = 0)
	{
		if (CKArAnimController* controller = player ? player->dyncast<CKArAnimController>() : nullptr) return controller->acNode.get() == node && controller->acNext.get() == owner;
		CKArAnimBlender* blender = player && depth < 4 ? player->dyncast<CKArAnimBlender>() : nullptr;
		if (!blender || blender->abNode.get() != node || blender->abNext.get() != owner) return false;
		return std::all_of(blender->abInputs.begin(), blender->abInputs.end(), [&](auto& input) { return simplePlayer(input.get(), node, blender, depth + 1); });
	}

	void playerParts(CKObject* player, std::vector<CKObject*>& parts)
	{
		if (!player) return;
		parts.push_back(player);
		if (CKArAnimBlender* blender = player->dyncast<CKArAnimBlender>())
			for (auto& input : blender->abInputs) playerParts(input.get(), parts);
	}

	bool simpleEffect(CKSceneNode* node);

	// bones: parts can also hang on the bones of an animated model, and effects below it
	bool simpleNode(CKSceneNode* node, bool animated = false, bool anchors = false, bool bones = false)
	{
		if (bones && node && node->isSubclassOf<CParticlesNodeFx>()) return simpleEffect(node);
		if (anchors && node && node->isSubclassOf<CSGAnchor>()) return true;	// a place the camera looks at
		if (node && node->getClassFullID() == CSGBranch::FULL_ID) {
			for (CKSceneNode* child = node->cast<CSGBranch>()->child.get(); child; child = child->next.get())
				if (!simpleNode(child, animated, anchors, bones)) return false;
			return true;
		}
		if (CGlowNodeFx* glow = node && animated ? node->dyncast<CGlowNodeFx>() : nullptr) {
			for (CKAnyGeometry* geo = glow->geometry.get(); geo; geo = geo->nextGeo.get())
				if (!geo->material || geo->ogUnkObj || geo->material->t78_kpbufferRef || geo->material->arPfxAnotherMaterial || geo->material->arPfxGeometry) return false;
			return !glow->child;
		}
		if (CAnimatedNode* moved = node && animated ? node->dyncast<CAnimatedNode>() : nullptr) {
			if ((moved->branchs && !bones) || !simplePlayer(moved->ogBlender.get(), moved)) return false;
			for (CKSceneNode* part = moved->branchs.get(); part; part = part->next.get())
				if (!simpleNode(part, animated, anchors, bones)) return false;
		}
		else if (!node || node->getClassFullID() != CNode::FULL_ID)
			return false;
		CNode* n = node->cast<CNode>();
		for (CKAnyGeometry* geo = n->geometry.get(); geo; geo = geo->nextGeo.get()) {
			const bool known = geo->getClassFullID() == CKGeometry::FULL_ID || (animated && geo->getClassFullID() == CKSkinGeometry::FULL_ID);
			if (!known || !lender(geo)->clump || !geo->material || geo->ogUnkObj)
				return false;
			const int type = (geo->material->flags >> 3) & 15;
			if (type == 7 || type == 8 || geo->material->t78_kpbufferRef || geo->material->arPfxAnotherMaterial || geo->material->arPfxGeometry)
				return false;
		}
		for (CKSceneNode* child = n->child.get(); child; child = child->next.get())
			if (!simpleNode(child, animated, anchors, bones)) return false;
		return true;
	}

	// An effect made of particles
	bool simpleEffect(CKSceneNode* node)
	{
		CParticlesNodeFx* effect = node ? node->dyncast<CParticlesNodeFx>() : nullptr;
		if (!effect || effect->child || !effect->geometry) return false;
		for (CKAnyGeometry* geo = effect->geometry.get(); geo; geo = geo->nextGeo.get())
			if (!lender(geo)->clump || !geo->material || geo->ogUnkObj || geo->material->t78_kpbufferRef || geo->material->arPfxAnotherMaterial || geo->material->arPfxGeometry) return false;
		return true;
	}

	bool isPartOf(CKSceneNode* node, CKSceneNode* root)
	{
		for (; node; node = node->parent.get())
			if (node == root) return true;
		return false;
	}

	std::vector<CGround*> groundsOf(CKHook* hook)
	{
		std::vector<CGround*> grounds;
		if (CKHkPressionStone* plate = hook->dyncast<CKHkPressionStone>())
			grounds = { boundTo(plate->ckhpsUnk7), boundTo(plate->ckhpsUnk8) };
		else if (CKHkDoor* door = hook->dyncast<CKHkDoor>())
			grounds = { boundTo(door->ckhdGround) };
		else if (CKHkArLedge* ledge = hook->dyncast<CKHkArLedge>())
			grounds = { boundTo(ledge->ledgeGround) };
		else if (CKHkArPushStack* block = hook->dyncast<CKHkArPushStack>())
			grounds = { boundTo(block->blockGround) };
		else if (CKHkArBar* bar = hook->dyncast<CKHkArBar>())
			for (auto& ground : bar->barGrounds) grounds.push_back(boundTo(ground));
		else if (CKHkPlatform* lift = hook->dyncast<CKHkPlatform>())
			for (auto& ground : lift->ckhpGrounds) grounds.push_back(boundTo(ground));
		else if (CKHkArBridge* bridge = hook->dyncast<CKHkArBridge>()) {
			for (auto& drawer : bridge->bridgeDrawers) {
				grounds.push_back(boundTo(drawer.groundA));
				grounds.push_back(boundTo(drawer.groundB));
			}
			for (auto& part : bridge->bridgeParts) grounds.push_back(boundTo(part.ground));
			grounds.push_back(boundTo(bridge->bridgeWall));
		}
		else if (CKHkArFightDoor* gate = hook->dyncast<CKHkArFightDoor>())
			for (auto& ground : gate->gateWalls) grounds.push_back(boundTo(ground));
		else if (CKHkArHeroCage* cage = hook->dyncast<CKHkArHeroCage>())
			for (auto& ground : cage->cageGrounds) grounds.push_back(boundTo(ground));
		else if (CKHkCrumblyZone* breakable = hook->dyncast<CKHkCrumblyZone>()) {
			grounds = { boundTo(breakable->ckhczUnk1), boundTo(breakable->ckhczUnk20) };
			for (auto& ground : breakable->ckhczGroundList1) grounds.push_back(boundTo(ground));
			for (auto& ground : breakable->ckhczGroundList2) grounds.push_back(boundTo(ground));
		}
		else if (CKHkDynamicObject* moving = hook->dyncast<CKHkDynamicObject>()) {
			if (CKObject* ground = boundTo(moving->arUnkRef)) grounds = { ground->dyncast<CGround>() };
		}
		std::erase(grounds, nullptr);
		return grounds;
	}

	CKSoundDictionaryID* soundsOf(CKHook* hook)
	{
		if (CKHkPressionStone* plate = hook->dyncast<CKHkPressionStone>()) return boundTo(plate->ckhpsUnk9);
		if (CKHkDoor* door = hook->dyncast<CKHkDoor>()) return boundTo(door->ckhdUnk3);
		if (CKHkArLedge* ledge = hook->dyncast<CKHkArLedge>()) return boundTo(ledge->ledgeSounds);
		if (CKHkArPushStack* block = hook->dyncast<CKHkArPushStack>()) return boundTo(block->blockSounds);
		if (CKHkArBar* bar = hook->dyncast<CKHkArBar>()) return boundTo(bar->barSounds);
		if (CKHkPlatform* lift = hook->dyncast<CKHkPlatform>()) return boundTo(lift->ckhpUnk6);
		if (CKHkArBridge* bridge = hook->dyncast<CKHkArBridge>()) return boundTo(bridge->bridgeSounds);
		if (CKHkArReceptacle* receptacle = hook->dyncast<CKHkArReceptacle>()) return boundTo(receptacle->receptacleSounds);
		if (CKHkArFixedMirror* mirror = hook->dyncast<CKHkArFixedMirror>()) return boundTo(mirror->mirrorSounds);
		if (CKHkArTurningMirror* mirror = hook->dyncast<CKHkArTurningMirror>()) return boundTo(mirror->turnSounds);
		if (CKHkCrumblyZone* breakable = hook->dyncast<CKHkCrumblyZone>()) return boundTo(breakable->ckhczUnk0);
		if (CKHkMovableCharacter* character = hook->dyncast<CKHkMovableCharacter>()) return boundTo(character->ckhmcUnk26);
		if (CKHkArHeroCage* cage = hook->dyncast<CKHkArHeroCage>()) return boundTo(cage->cageSounds);
		return nullptr;
	}

	// All models of a node and its children, with their names
	void modelsOf(const KEnvironment& kenv, CKSceneNode* node, std::set<std::string>& models)
	{
		if (CNode* n = node->dyncast<CNode>())
			for (CKAnyGeometry* geo = n->geometry.get(); geo; geo = geo->nextGeo.get())
				if (!(geo->flags & 0x1000)) models.insert(shortOriginal(kenv, geo));	// 0x1000: helper boxes that the game does not draw
		if (CSGBranch* branch = node->dyncast<CSGBranch>())
			for (CKSceneNode* child = branch->child.get(); child; child = child->next.get()) modelsOf(kenv, child, models);
	}

	Vector3 spotPlace(CSGHotSpot* spot)
	{
		return Vector3(spot->csghsUnk2[0], spot->csghsUnk2[1], spot->csghsUnk2[2]).transform(spot->csghsUnk0->getGlobalMatrix());
	}

	// Where a hero can step onto a thing, seen from the place of the thing. The highest part, or the low end of a slanted platform
	float topOf(CKHook* hook)
	{
		const float place = hook->node->getGlobalMatrix()._42;
		float top = -1e9f, low = 1e9f;
		for (CGround* ground : groundsOf(hook)) {
			CDynamicGround* moving = ground->dyncast<CDynamicGround>();
			if (!moving) continue;
			const Matrix global = moving->getTransform();
			for (auto& triangle : ground->triangles) {
				Vector3 p[3];
				for (int i = 0; i < 3; ++i) p[i] = ground->vertices[triangle.indices[i]].transform(global);
				const Vector3 normal = (p[1] - p[0]).cross(p[2] - p[0]);
				if (std::abs(normal.y) > 0.7f * normal.len3())
					for (auto& point : p) top = std::max(top, point.y - place), low = std::min(low, point.y - place);
			}
		}
		if (top < low) return 0.0f;
		return hook->isSubclassOf<CKHkPlatform>() && top - low > 0.5f ? low : top;
	}

	std::vector<CSGHotSpot*> spotsOf(CKHook* hook)
	{
		std::vector<CSGHotSpot*> spots;
		auto add = [&](auto& ref) { spots.push_back(ref ? ref->template dyncast<CSGHotSpot>() : nullptr); };
		if (CKHkArPushStack* block = hook->dyncast<CKHkArPushStack>()) add(block->blockSpot);
		if (CKHkArBar* bar = hook->dyncast<CKHkArBar>())
			for (auto& ref : bar->barSpots) add(ref);
		if (CKHkArTurningMirror* mirror = hook->dyncast<CKHkArTurningMirror>())
			for (auto& ref : mirror->turnSpots) add(ref);
		if (CKHkArFightDoor* gate = hook->dyncast<CKHkArFightDoor>())
			for (auto& ref : gate->gateSpots) add(ref);
		if (CKHkArHeroCage* cage = hook->dyncast<CKHkArHeroCage>())
			for (auto& ref : cage->cageSpots) add(ref);
		if (CKArLight* light = lightOf(hook))
			for (auto* ref : { &light->lightTarget, &light->lightExit })
				if (*ref) spots.push_back(ref->get());
		return spots;
	}

	std::vector<CAnimationDictionary*> animsOf(CKHkArBar* bar)
	{
		std::vector<CAnimationDictionary*> list;
		auto add = [&](auto& ref) { list.push_back(boundTo(ref) ? boundTo(ref)->template dyncast<CAnimationDictionary>() : nullptr); };
		for (auto& ref : bar->barHeroAnims) add(ref);
		add(bar->barAnims);
		return list;
	}

	std::vector<CAnimationDictionary*> animsOf(CKHkArHeroCage* cage)
	{
		std::vector<CAnimationDictionary*> list;
		for (auto& ref : cage->cageHeroAnims) list.push_back(boundTo(ref));
		for (auto& ref : cage->cageAnims) list.push_back(boundTo(ref));
		list.push_back(boundTo(cage->cagePilotAnims));
		return list;
	}

	std::vector<CAnimationDictionary*> animsOf(CKHkArTurningMirror* mirror)
	{
		std::vector<CAnimationDictionary*> list;
		for (auto& ref : mirror->turnHeroAnims) list.push_back(boundTo(ref) ? boundTo(ref)->dyncast<CAnimationDictionary>() : nullptr);
		return list;
	}

	std::vector<CAnimationDictionary*> animsOf(CKHkArLightRay* ray)
	{
		std::vector<CAnimationDictionary*> list;
		for (auto& ref : ray->rayAnims) list.push_back(boundTo(ref) ? boundTo(ref)->dyncast<CAnimationDictionary>() : nullptr);
		return list;
	}

	std::vector<CAnimationDictionary*> animsOf(CKGrpArPushStack* group)
	{
		std::vector<CAnimationDictionary*> list;
		auto add = [&](auto& ref) { list.push_back(boundTo(ref) ? boundTo(ref)->template dyncast<CAnimationDictionary>() : nullptr); };
		add(group->stackAnims);
		for (auto& ref : group->stackHeroAnims) add(ref);
		return list;
	}

	struct EventClearer : MemberListener {
		void reflect(uint8_t&, const char*) override {}
		void reflect(uint16_t&, const char*) override {}
		void reflect(uint32_t&, const char*) override {}
		void reflect(float&, const char*) override {}
		void reflectAnyRef(kanyobjref&, int, const char*) override {}
		void reflect(Vector3&, const char*) override {}
		void reflect(MarkerIndex&, const char*) override {}
		void reflect(std::string&, const char*) override {}
		void reflect(EventNode& ref, const char*, CKObject*) override { ref.enx2.datas.clear(); }
	};

	struct EventFinder : EventClearer {
		std::vector<std::pair<std::string, EventNode*>> found;
		void reflect(EventNode& ref, const char* name, CKObject*) override { found.push_back({ name ? name : "", &ref }); }
	};

	std::vector<std::pair<std::string, EventNode*>> eventNodes(KEnvironment& kenv, CKObject* object)
	{
		EventFinder finder;
		if (CKHook* hook = object->dyncast<CKHook>()) hook->virtualReflectMembers(finder, &kenv);
		else if (CKGroup* group = object->dyncast<CKGroup>()) group->virtualReflectMembers(finder, &kenv);
		else if (CKReflectableLogic* logic = object->dyncast<CKReflectableLogic>()) logic->virtualReflectMembers(finder, &kenv);
		return std::move(finder.found);
	}

	struct Copier {
		EditorInterface& ui;
		KEnvironment& kenv;
		KEnvironment& src;	// where the original is: the same, or another level
		int from, to;	// index of the sector files, -1 is the level file
		const bool foreign = &kenv != &src;
		bool scenery = false;	// its textures can be in any sector
		std::vector<CKObject*> made;
		std::map<CKSceneNode*, CKSceneNode*> nodes;

		// Types that a level does not have are switched off in its table of types
		void knowType(uint32_t type)
		{
			if (auto& here = kenv.levelObjects.getClassType(type); foreign && here.instantiation == KInstantiation::Globally && here.objects.empty())
				here.instantiation = src.levelObjects.getClassType(type).instantiation;
		}

		template <class T> T* clone(T* original, int sector, bool named = true)
		{
			knowType(original->getClassFullID());
			T* copy = kenv.cloneObject<CKObject>(original, sector)->template cast<T>();
			made.push_back(copy);
			if (named) giveName(kenv, copy, shortOriginal(src, original));
			return copy;
		}

		void textures(CKAnyGeometry* geo)
		{
			if ((!foreign && (from == to || from < 0)) || !lender(geo)->clump) return;
			BytesFile file;
			lender(geo)->clump->serialize(&file);
			auto& target = kenv.sectorObjects[to].getFirst<CTextureDictionary>()->piDict;
			const CTextureDictionary* everywhere = kenv.levelObjects.getFirst<CTextureDictionary>();	// for all sectors
			auto take = [&](const CTextureDictionary* source) {
				if (!source) return;
				for (auto& texture : source->piDict.textures) {
					const std::string& name = texture.texture.name;
					if (name.empty() || target.findTexture(name) != (size_t)-1) continue;
					if ((foreign || scenery) && everywhere && everywhere->piDict.findTexture(name) != (size_t)-1) continue;
					if (std::search(file.bytes.begin(), file.bytes.end(), name.c_str(), name.c_str() + name.size() + 1) != file.bytes.end())
						target.textures.push_back(texture);
				}
			};
			if (from >= 0) take(src.sectorObjects[from].getFirst<CTextureDictionary>());
			if (foreign) take(src.levelObjects.getFirst<CTextureDictionary>());
		}

		std::map<CKObject*, CKObject*> players;	// that several models share
		CKObject* player(CKObject* original, CKSceneNode* node, CKObject* owner)
		{
			if (const auto it = players.find(original); it != players.end()) return it->second;
			if (CKArAnimController* old = original->dyncast<CKArAnimController>()) {
				CKArAnimController* controller = clone(old, to);
				controller->acNode = node;
				controller->acNext = owner;
				return controller;
			}
			CKArAnimBlender* old = original->cast<CKArAnimBlender>();
			CKArAnimBlender* blender = clone(old, to);
			blender->abNode = node;
			blender->abNext = owner;
			for (size_t i = 0; i < blender->abInputs.size(); ++i) blender->abInputs[i] = player(old->abInputs[i].get(), node, blender);
			return blender;
		}

		CKSceneNode* anchor(CSGAnchor* original, CSGBranch* parent)
		{
			CSGAnchor* copy = clone(original, to);
			nodes[original] = copy;
			copy->parent = parent;
			copy->next = nullptr;
			copy->cameraBeacon = nullptr;	// the thing sets it
			return copy;
		}

		CSGBranch* node(CKSceneNode* original, CSGBranch* parent)
		{
			CSGBranch* branch = original->cast<CSGBranch>();
			CSGBranch* copy = clone(branch, to);
			nodes[original] = copy;
			copy->parent = parent;
			copy->next = nullptr;
			copy->child = nullptr;
			if (CNode* old = original->dyncast<CNode>()) models(old, copy->cast<CNode>());
			effectTexture(original);
			if (CAnimatedNode* moved = copy->dyncast<CAnimatedNode>()) {
				moved->ogBlender = player(moved->ogBlender.get(), moved, nullptr);
				CKSceneNode* oldPart = moved->branchs.get();	// what hangs on the bones
				moved->branchs = nullptr;
				for (CKSceneNode* last = nullptr; oldPart; oldPart = oldPart->next.get()) {
					CKSceneNode* part = node(oldPart, copy);
					(last ? last->next : moved->branchs) = part;
					last = part;
				}
			}
			CKSceneNode* lastChild = nullptr;
			for (CKSceneNode* child = branch->child.get(); child; child = child->next.get()) {
				CKSceneNode* newChild = child->isSubclassOf<CSGAnchor>() ? anchor(child->cast<CSGAnchor>(), copy) : node(child, copy);
				(lastChild ? lastChild->next : copy->child) = newChild;
				lastChild = newChild;
			}
			return copy;
		}

		// A node with nothing but the sector above it
		CKSceneNode* loose(CKSceneNode* original, CSGSectorRoot* root)
		{
			// The first child of a sector is its background: new ones come after it
			CKSceneNode* copy = node(original, root);
			copy->next = root->child->next;
			root->child->next = copy;
			const Matrix global = original->getGlobalMatrix();
			for (int i = 0; i < 4; ++i)
				for (int j = 0; j < 3; ++j) copy->transform.m[i][j] = global.m[i][j];
			return copy;
		}

		// Fog or glow in the common part of the level, where the game has them too: a shared part cannot say in which sector something is.
		// This changes the numbers of fogs, glows, particle models and materials in all sectors. No raw bytes link to those, see facts/light-puzzles-how.md
		CKSceneNode* effect(CNode* original)
		{
			CSGBranch* root = nullptr;
			CKSceneNode* oldRoot = original->parent.get();	// none: the eyes of enemies, the game puts them on the head
			if (oldRoot) {
				for (CKObject* object : kenv.levelObjects.getClassType(oldRoot->getClassFullID()).objects)
					if (!root && shortOriginal(kenv, object) == shortOriginal(src, oldRoot)) root = object->dyncast<CSGBranch>();
				if (!root || !root->child) return nullptr;
			}
			CNode* copy = clone(original, -1);
			nodes[original] = copy;
			copy->child = nullptr;
			copy->parent = root;
			copy->next = nullptr;
			if (root) {
				copy->next = root->child->next;
				root->child->next = copy;
			}
			copy->geometry = nullptr;
			CKAnyGeometry* last = nullptr;
			for (CKAnyGeometry* geo = original->geometry.get(); geo; geo = geo->nextGeo.get()) {
				CKAnyGeometry* newGeo = clone(geo, -1);
				CMaterial* material = clone(geo->material.get(), -1);
				material->geometry = newGeo;
				newGeo->material = material;
				newGeo->nextGeo = nullptr;
				newGeo->lightSet = static_cast<CLightSet*>(lights(geo->lightSet.get()));
				newGeo->duplicateGeo = nullptr;
				(last ? last->nextGeo : copy->geometry) = newGeo;
				last = newGeo;
			}
			effectTexture(original);
			return copy;
		}

		// The box of a breakable thing and the ball of a character hang in the common part too. The game puts them below the model when the level starts
		template <class T> T* box(T* original)
		{
			CSGBranch* root = nullptr;
			CKSceneNode* oldRoot = original->parent.get();
			if (!oldRoot) return nullptr;
			for (CKObject* object : kenv.levelObjects.getClassType(oldRoot->getClassFullID()).objects)
				if (!root && shortOriginal(kenv, object) == shortOriginal(src, oldRoot)) root = object->dyncast<CSGBranch>();
			if (!root || !root->child) return nullptr;
			T* copy = clone(original, -1);
			copy->parent = root;
			copy->next = root->child->next;
			root->child->next = copy;
			return copy;
		}

		// Fogs and glows know their texture by its name
		void effectTexture(CKSceneNode* original)
		{
			std::string name;
			if (CFogBoxNodeFx* fog = original->dyncast<CFogBoxNodeFx>()) name = fog->fogUnk02;
			if (CGlowNodeFx* glow = original->dyncast<CGlowNodeFx>()) name = glow->cgnfUnk4;
			CTextureDictionary *from = src.levelObjects.getFirst<CTextureDictionary>(), *here = kenv.levelObjects.getFirst<CTextureDictionary>();
			if (foreign && from && here && !name.empty() && here->piDict.findTexture(name) == (size_t)-1)
				for (auto& texture : from->piDict.textures)
					if (texture.texture.name == name) {
						here->piDict.textures.push_back(texture);
						break;
					}
		}

		// The pictures over the whole screen know their texture by its name, somewhere in their raw bytes
		CKObject* screenEffect(CKObject* original)
		{
			CKObject* copy = original ? shared(original) : nullptr;
			CKUnknown* raw = dynamic_cast<CKUnknown*>(copy);
			CTextureDictionary *from = src.levelObjects.getFirst<CTextureDictionary>(), *here = kenv.levelObjects.getFirst<CTextureDictionary>();
			if (foreign && raw && from && here)
				for (auto& texture : from->piDict.textures) {
					const std::string& name = texture.texture.name;
					if (name.size() > 3 && here->piDict.findTexture(name) == (size_t)-1 && std::search(raw->mem.begin(), raw->mem.end(), name.begin(), name.end()) != raw->mem.end()) here->piDict.textures.push_back(texture);
				}
			return copy;
		}

		// Things the level file has: they do not belong to a sector
		CKObject* shared(CKObject* original)
		{
			if (CKUnknown* old = dynamic_cast<CKUnknown*>(original)) {
				knowType(original->getClassFullID());
				CKUnknown* copy = static_cast<CKUnknown*>(kenv.createObject(original->getClassFullID(), -1));
				made.push_back(copy);
				copy->mem = old->mem;
				giveName(kenv, copy, shortOriginal(src, original));
				return copy;
			}
			knowType(original->getClassFullID());
			CKObject* copy = kenv.cloneObject<CKObject>(original, -1);
			made.push_back(copy);
			if (GameOG::CKArQuake* shake = foreign ? copy->dyncast<GameOG::CKArQuake>() : nullptr; shake && shake->quake) {	// one that this level has
				auto& all = kenv.levelObjects.getClassType(shake->quake->getClassFullID()).objects;
				shake->quake = all.empty() ? nullptr : all[0];
			}
			if (GameOG::CKArProjectileLink* link = foreign ? copy->dyncast<GameOG::CKArProjectileLink>() : nullptr) link->projectile = nullptr;	// flying pieces
			giveName(kenv, copy, shortOriginal(src, original));
			return copy;
		}

		// Settings of an effect, for a thing of another level: the effects have other numbers there. The new settings show none
		CKObject* noEffect(CKObject* original)
		{
			if (!foreign || !original) return original;
			CKObject* copy = shared(original);
			CKUnknown* raw = dynamic_cast<CKUnknown*>(copy);
			const uint32_t type = copy->getClassFullID();
			if (raw && type == (12 | 131 << 6) && raw->mem.size() == 10) raw->mem[4] = 0xFF;	// particles. A gate of the game has this too
			return copy;
		}

		// What a character says: nothing
		CKObject* noTalk(CKObject* original)
		{
			CKObject* copy = shared(original);
			if (CKUnknown* raw = dynamic_cast<CKUnknown*>(copy)) std::fill(raw->mem.begin() + 4, raw->mem.end(), 0xFF);
			return copy;
		}

		// The lights that shine on a model: the ones with the same name, or the normal ones of the level
		CKObject* lights(CKObject* original)
		{
			if (!foreign || !original) return original;
			auto& all = kenv.levelObjects.getClassType(original->getClassFullID()).objects;
			for (CKObject* here : all)
				if (shortOriginal(kenv, here) == shortOriginal(src, original)) return here;
			return all.empty() ? nullptr : all[0];
		}

		void models(CNode* old, CNode* copy)
		{
			copy->geometry = nullptr;
			CKAnyGeometry* lastGeo = nullptr;
			for (CKAnyGeometry* geo = old->geometry.get(); geo; geo = geo->nextGeo.get()) {
				CKAnyGeometry* newGeo = clone(geo, to);
				CMaterial* material = clone(geo->material.get(), to);
				material->geometry = newGeo;
				newGeo->material = material;
				newGeo->nextGeo = nullptr;
				newGeo->lightSet = static_cast<CLightSet*>(lights(geo->lightSet.get()));
				newGeo->clump = lender(geo)->clump;	// a borrowed model becomes its own: the lender is in another sector
				newGeo->duplicateGeo = nullptr;
				(lastGeo ? lastGeo->nextGeo : copy->geometry) = newGeo;
				lastGeo = newGeo;
				textures(geo);
			}
		}

		template <class T> T* ground(T* original)
		{
			T* copy = clone(original, to);
			copy->editing = std::nullopt;
			copy->x2sectorObj = kenv.levelObjects.getClassType<CKSector>().objects.at(to + 1)->template cast<CKSector>();
			if (CDynamicGround* moving = copy->template dyncast<CDynamicGround>())
				moving->node = nodes.at(moving->node.get());
			kenv.sectorObjects[to].getFirst<CKMeshKluster>()->grounds.emplace_back(copy);
			return copy;
		}

		// The hero stands or holds on there
		CSGHotSpot* spot(CSGHotSpot* original)
		{
			CSGHotSpot* copy = clone(original, -1);
			copy->csghsUnk0 = nodes.at(original->csghsUnk0.get());
			return copy;
		}

		// A list of animations. They are stored in packs, one for every sector: the new list uses the pack of the new sector
		CAnimationDictionary* animations(CAnimationDictionary* original)
		{
			CAnimationDictionary* copy = clone(original, to);
			copy->arSector = to + 1;
			auto& packs = kenv.levelObjects.getFirst<CAnimationManager>()->arSectors;
			auto& oldPacks = src.levelObjects.getFirst<CAnimationManager>()->arSectors;
			auto bytes = [&](CSectorAnimation::Animation& anim) {
				BytesFile file;
				anim.rwAnim.serialize(&file);
				file.write(anim.x2AnimVals.data(), sizeof(anim.x2AnimVals));
				file.write(anim.arAnimValues.data(), sizeof(anim.arAnimValues));
				return std::move(file.bytes);
			};
			auto& target = packs.at(to + 1)->anims;
			if (known.empty())
				for (size_t i = 0; i < target.size(); ++i) known.insert({ bytes(target[i]), (uint32_t)i });
			for (uint32_t& index : copy->animIndices) {
				if (index == 0xFFFFFFFF || (!foreign && ((index >> 24) == 0 || (int)(index >> 24) == to + 1))) continue;	// empty, shared or already there
				auto& anim = oldPacks.at(index >> 24)->anims.at(index & 0xFFFFFF);
				const auto [it, added] = known.insert({ bytes(anim), (uint32_t)target.size() });
				if (added) target.push_back(anim);
				index = (uint32_t)(to + 1) << 24 | it->second;
			}
			return copy;
		}
		std::map<std::vector<uint8_t>, uint32_t> known;	// animations in the pack of the new sector

		// The recording itself. Shared ones can be used from everywhere
		CKObject* recording(CKObject* wave)
		{
			if (!wave || (!foreign && (from == to || kenv.getObjectSector(wave) == -1))) return wave;
			const int place = src.getObjectSector(wave);
			if (place < -1) return wave;
			auto* source = src.getObjectList(place).getFirst<CKSoundDictionary>();
			auto* target = kenv.getObjectList(to).getFirst<CKSoundDictionary>();
			if (!source) return nullptr;
			auto known = [&](CKSoundDictionary* sounds) -> CKObject* {	// shared, or copied before
				if (sounds)
					for (auto& sound : sounds->sounds)
						if (sound.waveObj && !strcmp(kenv.getObjectName(sound.waveObj.get()), src.getObjectName(wave))) return sound.waveObj.get();
				return nullptr;
			};
			if (CKObject* same = known(target)) return same;
			if (CKObject* same = foreign ? known(kenv.levelObjects.getFirst<CKSoundDictionary>()) : nullptr) return same;
			for (size_t i = 0; i < source->sounds.size(); ++i)
				if (source->sounds[i].waveObj.get() == wave) {
					knowType(wave->getClassFullID());
					CKObject* copy = kenv.createObject(wave->getClassFullID(), to);
					made.push_back(copy);
					static_cast<CKUnknown*>(copy)->mem = static_cast<CKUnknown*>(wave)->mem;
					giveName(kenv, copy, src.getObjectName(wave));
					if (target->rwSoundDict.info.bytes.size() == 0) target->rwSoundDict.info = source->rwSoundDict.info;
					target->sounds.push_back(source->sounds[i]);
					target->sounds.back().waveObj = copy;
					target->rwSoundDict.list.sounds.push_back(source->rwSoundDict.list.sounds.at(i));
					return copy;
				}
			return nullptr;
		}

		CKSoundDictionaryID* sounds(CKSoundDictionaryID* original)
		{
			CKSoundDictionaryID* copy = clone(original, to);
			copy->x2Sector = to + 1;
			for (auto& ref : copy->x2Sounds) {
				CKSound* sound = clone(ref.get()->cast<CKSound>(), to);
				ref = sound;
				sound->sndSector = to + 1;
				sound->sndWaveObj = recording(boundTo(sound->sndWaveObj));
				if (auto* place = std::get_if<1>(&sound->sndPosition))
					*place = nodes.at(place->get());
			}
			return copy;
		}

		// Links that would still lead to the other level. There must be none
		std::vector<CKObject*> strangers()
		{
			std::vector<CKObject*> list;
			if (!foreign) return list;
			kenv.prepareSavingMap();
			kenv.missingRefs = &list;
			for (CKObject* object : made) {
				BytesFile file;
				object->serialize(&kenv, &file);
			}
			kenv.missingRefs = nullptr;
			kenv.saveMap.clear();
			kenv.saveUuidMap.clear();
			return list;
		}
	};

	int sectorOf(const KEnvironment& kenv, CKSceneNode* node)	// index of the sector file, or -1
	{
		while (node && !node->isSubclassOf<CSGSectorRoot>()) node = node->parent.get();
		for (int s = 0; node && s < (int)kenv.numSectors; ++s)
			if (kenv.sectorObjects[s].getFirst<CSGSectorRoot>() == node) return s;
		return -1;
	}

	// All mechanisms of a level are in one group. Its number is the same in all levels
	CKGroup* groupLike(CKGroup* original, CKGroup* group)
	{
		if (group->getClassFullID() == original->getClassFullID()) return group;
		for (CKGroup* child = group->childGroup.get(); child; child = child->nextGroup.get())
			if (CKGroup* found = groupLike(original, child)) return found;
		return nullptr;
	}

	// Slot names with their words, from Events_Arthur.json
	const nlohmann::json* propertiesOf(EditorInterface& ui, CKObject* object)
	{
		if (auto* js = ui.g_encyclo.getClassJson(object->getClassFullID()))
			if (auto it = js->find("properties"); it != js->end())
				return &it.value();
		return nullptr;
	}

	EventNode* nodeOf(KEnvironment& kenv, CKObject* object, const std::string& slot)
	{
		for (auto& [name, node] : eventNodes(kenv, object))
			if (name == slot) return node;
		return nullptr;
	}

	std::string eventName(EditorInterface& ui, CKObject* sender, const std::string& slot)
	{
		for (auto& s : eventSlots(ui, sender))
			if (s.slot == slot) return shortOriginal(ui.kenv, sender) + " :: " + s.french;
		return shortOriginal(ui.kenv, sender) + " :: " + slot;
	}

	CKTriggerDomain* groupForRules(KEnvironment& kenv, int sector)
	{
		CKTriggerDomain* root = kenv.levelObjects.getFirst<CKSrvTrigger>()->rootDomain.get();
		const std::string start = fmt::format("S{:02}_Secteur_{:02}", sector, sector);
		for (auto& child : root->subdomains)
			if ((int)child->activeSector == sector && std::string(kenv.getObjectName(child.get())).starts_with(start))
				return child.get();
		CKTriggerDomain* group = kenv.createObject<CKTriggerDomain>(-1);
		group->activeSector = sector;
		group->flags = sector == 0 ? 3 : 0;	// the game switches on the group of the sector where the hero is
		root->subdomains.emplace_back(group);
		giveName(kenv, group, start + " - new rules");
		return group;
	}

	template <class T> std::string freeName(KEnvironment& kenv, const std::string& start)
	{
		for (int number = 1;; ++number) {
			const std::string name = fmt::format("{}{:02}", start, number);
			auto& objects = kenv.levelObjects.getClassType<T>().objects;
			if (std::none_of(objects.begin(), objects.end(), [&](CKObject* object) { return shortOriginal(kenv, object) == name; }))
				return name;
		}
	}
}

namespace {
	// Blocks need a group in their sector, with what the heroes do and what is seen and heard then
	CKGrpArPushStack* groupForBlocks(Copier& copier, CKGrpArPushStack* original, CSGSectorRoot* root)
	{
		KEnvironment& kenv = copier.kenv;
		for (CKObject* object : kenv.levelObjects.getClassType<CKGrpArPushStack>().objects)
			if (CKGrpArPushStack* group = object->cast<CKGrpArPushStack>(); (int)group->unk2 == copier.to + 1) return group;
		CKGrpArPushStack* group = copier.clone(original, -1, false);
		giveName(kenv, group, fmt::format("new_S{:02}_Pousser-Empiler", copier.to + 1));
		group->unk2 = copier.to + 1;
		group->nextGroup = nullptr;
		group->childGroup = nullptr;
		group->childHook = nullptr;
		group->life = nullptr;
		group->stackAnims = copier.animations(boundTo(original->stackAnims)->cast<CAnimationDictionary>());
		for (size_t i = 0; i < group->stackHeroAnims.size(); ++i)
			group->stackHeroAnims[i] = copier.animations(boundTo(original->stackHeroAnims[i])->cast<CAnimationDictionary>());
		for (size_t i = 0; i < group->stackEffects.size(); ++i)
			group->stackEffects[i] = copier.loose(original->stackEffects[i].get(), root);
		group->stackSounds = copier.sounds(original->stackSounds.get());
		// The game goes through the bundles to find the groups
		CKBundle* bundle = copier.clone(original->bundle.get(), -1);
		bundle->x2Group = group;
		bundle->activeHook = nullptr;
		bundle->inactiveHook = nullptr;
		original->bundle->next = bundle;	// the copy already points to the one that came next
		group->bundle = bundle;
		original->parentGroup->addGroup(group);
		return group;
	}

	void commonTextures(Copier& copier, CNode* node);

	// What all locked gates of a level share. Most levels have none
	CKArFightDoorCpnt* gatesOfLevel(Copier& copier, CKArFightDoorCpnt* original)
	{
		KEnvironment& kenv = copier.kenv;
		if (CKArFightDoorCpnt* here = kenv.levelObjects.getFirst<CKArFightDoorCpnt>()) return here;
		CKGrpArMeca* group = kenv.levelObjects.getFirst<CKGrpArMeca>();
		if (!group) return nullptr;
		CKArFightDoorCpnt* cpnt = copier.clone(original, -1, false);
		giveName(kenv, cpnt, "new_locked_gates");
		for (size_t i = 0; i < cpnt->gateEffects.size(); ++i) {
			cpnt->gateEffects[i] = copier.effect(original->gateEffects[i]->cast<CNode>());
			commonTextures(copier, original->gateEffects[i]->cast<CNode>());
		}
		cpnt->gateShake = copier.shared(original->gateShake.get());
		group->mecaCpnts.emplace_back(cpnt);
		return cpnt;
	}

	bool drawsRays(CKArLightCpnt* cpnt)
	{
		return cpnt && cpnt->lightGlow && cpnt->lightGlow->isSubclassOf<CGlowNodeFx>()
			&& std::all_of(cpnt->lightFogs.begin(), cpnt->lightFogs.end(), [](auto& fog) { return fog && fog->template isSubclassOf<CFogBoxNodeFx>(); });
	}

	// What all light things of a level share. Most levels have none
	CKArLightCpnt* lightsOfLevel(Copier& copier, CKArLightCpnt* original)
	{
		KEnvironment& kenv = copier.kenv;
		if (CKArLightCpnt* here = kenv.levelObjects.getFirst<CKArLightCpnt>()) return here;
		CKGrpArMeca* group = kenv.levelObjects.getFirst<CKGrpArMeca>();
		if (!group) return nullptr;
		CKArLightCpnt* cpnt = copier.clone(original, -1, false);
		giveName(kenv, cpnt, "new_lights");
		for (size_t i = 0; i < cpnt->lightFogs.size(); ++i) cpnt->lightFogs[i] = copier.effect(original->lightFogs[i]->cast<CNode>());
		cpnt->lightGlow = copier.effect(original->lightGlow->cast<CNode>());
		group->mecaCpnts.emplace_back(cpnt);
		return cpnt;
	}

	// Shots only hit what is in a list of targets: breakable things with their box, small enemies with their first three
	// hit shapes, brutes with four. Every one in the game has exactly one list. See facts/projectile-targets.md
	bool giveTarget(KEnvironment& kenv, CKObject* thing)
	{
		CKSrvCollision* service = kenv.levelObjects.getFirst<CKSrvCollision>();
		if (!service) return false;
		std::vector<CKObject*> shapes;
		if (CKHkCrumblyZone* breakable = thing->dyncast<CKHkCrumblyZone>()) {
			if (CKObject* box = boundTo(breakable->ckhczUnk4)) shapes.push_back(box);
		}
		else if (CKHkArSoldier* soldier = thing->dyncast<CKHkArSoldier>())
			for (size_t i = 0; i < soldier->shapes.size() && i < (soldier->kind == 2 ? 4u : 3u); ++i)
				if (CKObject* shape = soldier->shapes[i].get()) shapes.push_back(shape);
		if (shapes.empty()) return false;
		for (auto& list : service->projectileTargets)
			for (auto& ref : list)
				if (ref.get() == shapes[0]) return false;	// it has one
		auto& list = service->projectileTargets.emplace_back();
		for (CKObject* shape : shapes) list.emplace_back(shape);
		return true;
	}

	// Heroes and the thing notice each other through these pairs, always one for the way there with one more below it
	void copyCollisions(Copier& copier, CKHook* original, CKHook* thing, const std::map<CKObject*, CKBoundingShape*>& shapes)
	{
		KEnvironment& kenv = copier.kenv;
		CKSrvCollision* service = kenv.levelObjects.getFirst<CKSrvCollision>();
		CKSrvCollision* source = copier.src.levelObjects.getFirst<CKSrvCollision>();
		// Another level has the same heroes, but as other objects
		auto here = [&](CKObject* object) -> CKObject* {
			if (!copier.foreign || !object) return object;
			for (CKObject* other : kenv.levelObjects.getClassType(object->getClassFullID()).objects)
				if (shortOriginal(kenv, other) == shortOriginal(copier.src, object)) return other;
			return nullptr;
		};
		std::map<int, int> added;
		const int count = (int)source->collisionTests.size();
		for (int i = 0; i < count; ++i) {
			const CKSrvCollision::CollisionTest test = source->collisionTests[i];
			if (!shapes.count(test.shapeNode1.get()) && !shapes.count(test.shapeNode2.get())) continue;
			if (test.aa[2] != 0xFFFF && copier.foreign && !added.count(test.aa[2])) continue;
			bool known = true;
			auto handler = [&](uint16_t number) -> CKObject* {
				CKObject* object = number == 0xFFFF ? nullptr : source->collidingLifes.at(number).get();
				CKObject* same = object == original ? thing : here(object);
				if (object && !same) known = false;
				return same;
			};
			auto shape = [&](const kobjref<CKObject>& ref) {
				const auto own = shapes.find(ref.get());
				CKObject* same = own != shapes.end() ? nullptr : here(ref.get());
				CKBoundingShape* result = own != shapes.end() ? own->second : same ? same->dyncast<CKBoundingShape>() : nullptr;
				if (!result) known = false;
				return result;
			};
			CKObject *handler1 = handler(test.lifeIndex1), *handler2 = handler(test.lifeIndex2);
			CKBoundingShape *shape1 = shape(test.shapeNode1), *shape2 = shape(test.shapeNode2);
			if (!known) continue;	// this level does not have that hero
			const int index = service->addCollision(handler1, shape1, handler2, shape2);
			service->collisionTests[index].priority = test.priority;
			added[i] = index;
			if (test.aa[2] != 0xFFFF && added.count(test.aa[2])) service->setParent(index, added.at(test.aa[2]));
		}
		giveTarget(kenv, thing);
	}

	void copyCollisions(Copier& copier, CKHook* original, CKHook* thing, CKObject* oldSphere, CKBoundingShape* sphere)
	{
		copyCollisions(copier, original, thing, { { oldSphere, sphere } });
	}

	void removeCollisions(KEnvironment& kenv, const std::set<CKObject*>& parts)
	{
		CKSrvCollision* service = kenv.levelObjects.getFirst<CKSrvCollision>();
		if (!service) return;
		std::erase_if(service->projectileTargets, [&](auto& list) { return std::any_of(list.begin(), list.end(), [&](auto& ref) { return parts.count(ref.get()) != 0; }); });
		auto& tests = service->collisionTests;
		std::vector<uint16_t> number(tests.size(), 0xFFFF);
		uint16_t kept = 0;
		for (size_t i = 0; i < tests.size(); ++i)
			if (!parts.count(tests[i].shapeNode1.get()) && !parts.count(tests[i].shapeNode2.get())) number[i] = kept++;
		if (kept != tests.size()) {
			// Two chains go through the tests, forward and back. Removed ones are skipped
			auto skip = [&](uint16_t i, int way) {
				while (i != 0xFFFF && number[i] == 0xFFFF) i = tests[i].aa[way];
				return i == 0xFFFF ? i : number[i];
			};
			std::vector<CKSrvCollision::CollisionTest> list;
			list.reserve(kept);
			const uint16_t inactive = skip(service->inactiveList, 0), active = skip(service->activeList, 0);
			for (size_t i = 0; i < tests.size(); ++i) {
				if (number[i] == 0xFFFF) continue;
				auto test = tests[i];
				test.aa[0] = skip(test.aa[0], 0);
				test.aa[1] = skip(test.aa[1], 1);
				if (test.aa[2] != 0xFFFF) test.aa[2] = number[test.aa[2]];
				list.push_back(std::move(test));
			}
			tests = std::move(list);
			service->inactiveList = inactive;
			service->activeList = active;
		}
		auto& lifes = service->collidingLifes;
		for (size_t i = lifes.size(); i-- > 0;) {
			if (!parts.count(lifes[i].get())) continue;
			lifes.erase(lifes.begin() + i);
			for (auto& test : tests)
				for (uint16_t* index : { &test.lifeIndex1, &test.lifeIndex2 })
					if (*index != 0xFFFF && *index > i) --*index;
		}
	}
}

int arthuritis::sectorForNewThings(const KEnvironment& kenv)
{
	return kenv.version == KEnvironment::KVERSION_ARTHUR && kenv.levelLoaded ? (int)kenv.numSectors : 0;
}

CGround* arthuritis::flatFloor(KEnvironment& kenv, int sector)
{
	CGround* best = nullptr;
	float size = 20.0f * 20.0f;
	for (CKObject* object : kenv.sectorObjects.at(sector - 1).getClassType<CGround>().objects) {
		CGround* ground = object->cast<CGround>();
		if (ground->vertices.empty() || ground->triangles.empty() || isGroundOfTerrain(kenv, ground)) continue;
		const auto &low = ground->aabb.lowCorner, &high = ground->aabb.highCorner;
		const float area = (high.x - low.x) * (high.z - low.z);
		if (area <= size || std::any_of(ground->vertices.begin(), ground->vertices.end(), [&](const Vector3& v) { return std::abs(v.y - ground->vertices[0].y) > 0.01f; })) continue;
		size = area;
		best = ground;
	}
	return best;
}

int arthuritis::firstOwnSector(KEnvironment& kenv)
{
	int sector = sectorForNewThings(kenv);
	while (sector > 1) {
		CGround* floor = flatFloor(kenv, sector);
		if (!floor || !isAdded(kenv, floor)) break;
		--sector;
	}
	return sector;
}

int arthuritis::sectorAt(KEnvironment& kenv, const Vector3& place)
{
	const int last = sectorForNewThings(kenv);
	int best = last;
	float nearest = std::numeric_limits<float>::infinity();
	for (int sector = last > 0 ? firstOwnSector(kenv) : last + 1; sector < last || (sector == last && best != last); ++sector)
		if (CGround* floor = flatFloor(kenv, sector)) {
			const auto &low = floor->aabb.lowCorner, &high = floor->aabb.highCorner;
			const float x = std::max({ low.x - place.x, 0.0f, place.x - high.x }), z = std::max({ low.z - place.z, 0.0f, place.z - high.z });
			if (x * x + z * z >= nearest) continue;
			nearest = x * x + z * z;
			best = sector;
		}
	return best;
}

int arthuritis::sectorOfFights(KEnvironment& kenv)
{
	for (CKObject* object : kenv.levelObjects.getClassType<CKGrpFightZone>().objects)
		if (isAdded(kenv, object)) return (int)object->cast<CKGrpFightZone>()->zoneSomething;
	return 0;
}

void arthuritis::nameNew(KEnvironment& kenv, CKObject* object, const std::string& name) { giveName(kenv, object, name); }

// Where fights are, or will be
static int sectorForFights(KEnvironment& kenv)
{
	const int here = arthuritis::sectorOfFights(kenv);
	return here ? here : arthuritis::sectorForNewThings(kenv);
}

std::string arthuritis::whyNotCopied(KEnvironment& kenv, CKHook* hook)
{
	CKSceneNode* node = hook->node.bound ? hook->node.get() : nullptr;
	CKHkArBar* bar = hook->dyncast<CKHkArBar>();
	CKArLight* light = lightOf(hook);
	if (light && light->lightOwner) return "belongs to a mirror";
	CKHkCrumblyZone* breakable = hook->dyncast<CKHkCrumblyZone>();
	CKHkArFightDoor* gate = hook->dyncast<CKHkArFightDoor>();
	CKHkArHeroCage* cage = hook->dyncast<CKHkArHeroCage>();
	if (!simpleNode(node, bar || light || breakable || cage || hook->isSubclassOf<CKHkMovableCharacter>(), gate || cage, cage)) return "special model";
	std::vector<CKSceneNode*> nodes = { node };
	if (cage)
		for (CKSceneNode* loose : cage->looseNodes()) {
			if (!simpleNode(loose, true, true, true) || !loose->parent || !loose->parent->isSubclassOf<CSGSectorRoot>()) return "special mosquito";
			nodes.push_back(loose);
		}
	if (gate) {
		if (!gate->key() || !simpleNode(gate->key(), false, true) || isPartOf(gate->key(), node)) return "special key";
		nodes.push_back(gate->key());
	}
	if (bar) {
		for (CKSceneNode* loose : bar->looseNodes()) {
			if (!simpleNode(loose, true) || !loose->parent || !loose->parent->isSubclassOf<CSGSectorRoot>()) return "special bar";
			nodes.push_back(loose);
		}
	}
	for (CKHook* part : withRays(hook))
		if (CKHkArLightRay* ray = part->dyncast<CKHkArLightRay>())
			for (CKSceneNode* loose : ray->looseNodes()) {
				if (!simpleNode(loose, true)) return "special ray";
				nodes.push_back(loose);
			}
	if (CKSceneNode* broken = breakable ? boundTo(breakable->ckhczUnk3) : nullptr) {
		if (!simpleNode(broken, true) || (!isPartOf(broken, node) && !(broken->parent && broken->parent->isSubclassOf<CSGSectorRoot>()))) return "special broken model";
		nodes.push_back(broken);
	}
	auto inside = [&](CKSceneNode* part) { return part && std::any_of(nodes.begin(), nodes.end(), [&](CKSceneNode* root) { return isPartOf(part, root); }); };
	for (CGround* ground : groundsOf(hook))
		if (CDynamicGround* moving = ground->dyncast<CDynamicGround>(); moving && !inside(moving->node.get())) return "special ground";
	if (CKHkPressionStone* plate = hook->dyncast<CKHkPressionStone>()) {
		if (!isPartOf(boundTo(plate->ckhpsUnk6), node) || groundsOf(hook).size() != 2) return "special plate";
	}
	else if (CKHkDoor* door = hook->dyncast<CKHkDoor>()) {
		CKSceneNode* leaf = boundTo(door->ckhdUnk6);
		if (!door->ckhdDetectors.empty()) return "opens by itself";
		if (leaf && !isPartOf(leaf, node)) return "special second leaf";	// it would not follow when the gate is moved
	}
	else if (CKHkArLedge* ledge = hook->dyncast<CKHkArLedge>()) {
		if (!isPartOf(boundTo(ledge->ledgeModel), node) || groundsOf(hook).size() != 1) return "special ledge";
	}
	else if (CKHkArPushStack* block = hook->dyncast<CKHkArPushStack>()) {
		if (!block->blockGroup || !inside(boundTo(block->blockPart)) || groundsOf(hook).size() != 1 || !block->blockShadow || !block->blockTalk || block->blockUnk3 || block->blockUnk4[0] || block->blockUnk4[1]) return "special block";
		for (auto& ref : block->blockEffects)
			if (!simpleEffect(boundTo(ref))) return "special effect";
		// Some blocks of the game stand on another one from the beginning, as a part of it
		for (CKObject* object : kenv.levelObjects.getClassType<CKHkArPushStack>().objects)
			if (CKHkArPushStack* other = object->cast<CKHkArPushStack>(); other != block && other->node.bound && isPartOf(other->node.get(), node)) return "holds another block";
		CKGrpArPushStack* group = block->blockGroup.get();
		for (CAnimationDictionary* list : animsOf(group))
			if (!list) return "special animations";
		if (!group->bundle || !boundTo(group->stackSounds) || !simpleEffect(boundTo(group->stackEffects[0])) || !simpleEffect(boundTo(group->stackEffects[1])) || !simpleNode(boundTo(group->stackEffects[2]))) return "special group of blocks";
	}
	else if (bar) {
		if (nodes.size() != 3 || boundTo(bar->barNodes[0]) != node || !inside(boundTo(bar->barWeight)) || groundsOf(hook).size() != 3 || !bar->barSphere || !bar->barSphere->isSubclassOf<CKBoundingSphere>()) return "special bar";
		if (boundTo(bar->barExtra1) || boundTo(bar->barExtra2) || boundTo(bar->barExtra3)) return "special effect";
		for (CAnimationDictionary* list : animsOf(bar))
			if (!list) return "special animations";
		for (auto& ref : bar->barTalk)
			if (!ref) return "special bar";
	}
	else if (hook->isSubclassOf<CKHkPlatform>() || hook->isSubclassOf<CKHkArBridge>()) {
		if (groundsOf(hook).empty()) return "special platform";
		std::set<std::string> models;
		modelsOf(kenv, node, models);
		if (models.empty()) return "invisible";
		for (auto& type : kenv.levelObjects.categories[2].type)
			for (CKObject* object : type.objects)
				if (CKHook* other = object->dyncast<CKHook>(); other && other != hook && other->node.bound && other->node.get() && isPartOf(other->node.get(), node)) return "carries something else";
		if (CKHkArBridge* bridge = hook->dyncast<CKHkArBridge>()) {
			bool whole = bridge->bridgeWall.bound && boundTo(bridge->bridgeWall);
			for (auto& drawer : bridge->bridgeDrawers) whole &= boundTo(drawer.groundA) && boundTo(drawer.groundB) && inside(boundTo(drawer.model));
			for (auto& part : bridge->bridgeParts) whole &= boundTo(part.ground) && inside(boundTo(part.model));
			if (!whole) return "special bridge";
		}
	}
	else if (light) {
		if (!drawsRays(light->lightCpnt.get())) return "special light";
		for (CKHook* part : withRays(hook))
			if (CKHkArLightRay* ray = part->dyncast<CKHkArLightRay>()) {
				if (!ray->node.bound || !inside(ray->node.get()) || !inside(boundTo(ray->raySecond)) || !spotsOf(ray).empty()) return "special ray";
				for (CAnimationDictionary* list : animsOf(ray))
					if (!list) return "special animations";
			}
		if (CKHkArReceptacle* receptacle = hook->dyncast<CKHkArReceptacle>()) {
			if (!light->lightTarget || !inside(boundTo(receptacle->receptacleEffect))) return "special receptacle";
			if (std::abs(light->lightTarget->csghsUnk2[0]) + std::abs(light->lightTarget->csghsUnk2[2]) > 0.5f) return "belongs to the treasure";	// not a thing, but a part of the big puzzle of level 13
			for (auto& ring : receptacle->receptacleRings)
				if (!inside(boundTo(ring.node))) return "special receptacle";
		}
		if (CKHkArFixedMirror* mirror = hook->dyncast<CKHkArFixedMirror>())
			if (!light->lightTarget || !light->lightExit || withRays(hook).size() != 3 || !inside(boundTo(mirror->mirrorNodes[0])) || !inside(boundTo(mirror->mirrorNodes[1]))) return "special mirror";
		if (CKHkArTurningMirror* mirror = hook->dyncast<CKHkArTurningMirror>()) {
			if (!light->lightTarget || !light->lightExit || withRays(hook).size() != 2 || !inside(boundTo(mirror->turnGlow))) return "special mirror";
			for (auto& ref : mirror->turnNodes)
				if (!inside(boundTo(ref))) return "special mirror";
			for (auto& ref : mirror->turnEffects)
				if (!ref) return "special effect";
			for (CAnimationDictionary* list : animsOf(mirror))
				if (!list) return "special animations";
		}
		if (!hook->isSubclassOf<CKHkArLightRay>() && (!sphereOf(hook) || !sphereOf(hook)->isSubclassOf<CKBoundingSphere>())) return "special light";
	}
	else if (breakable) {
		std::set<std::string> models;
		modelsOf(kenv, node, models);
		if (models.empty()) return "invisible";
		if (boundTo(breakable->ckhczUnk2) != node || !sphereOf(hook) || !sphereOf(hook)->isSubclassOf<CKOBB>() || !sphereOf(hook)->cast<CKOBB>()->parent || !breakable->ckhczUnk28 || !breakable->ogProjectileAcc) return "special breakable thing";
		if (boundTo(breakable->ckhczUnk6) || boundTo(breakable->ckhczUnk7)) return "special effect";
		if (CKObject* list = boundTo(breakable->ckhczUnk37); list && !list->isSubclassOf<CAnimationDictionary>()) return "special animations";
		if (!breakable->ogHotSpots.empty()) return "special place for the hero";
		if (boundTo(breakable->ckhczUnk20) || !breakable->ckhczGroundList2.empty()) return "special ground";
		for (auto& type : kenv.levelObjects.categories[2].type)
			for (CKObject* object : type.objects)
				if (CKHook* other = object->dyncast<CKHook>(); other && other != hook && other->node.bound && other->node.get() && isPartOf(other->node.get(), node)) return "carries something else";
	}
	else if (CKHkDynamicObject* moving = hook->dyncast<CKHkDynamicObject>()) {
		std::set<std::string> models;
		modelsOf(kenv, node, models);
		if (models.empty()) return "invisible";
		if (CKObject* ground = boundTo(moving->arUnkRef); ground && !ground->isSubclassOf<CDynamicGround>()) return "special ground";
		if (hook->life) return "special moving object";
	}
	else if (CKHkMovableCharacter* character = hook->dyncast<CKHkMovableCharacter>()) {
		std::set<std::string> models;
		modelsOf(kenv, node, models);
		if (models.empty()) return "invisible";
		if (character->ogUnk1 == 2 || character->ogObj1) return "follows a path";
		CKBoundingSphere* sphere = character->ckhmcUnk27.get();
		CKUnknown* talk = dynamic_cast<CKUnknown*>(character->ogObj3.get());
		if (!sphere || !sphere->parent || !character->ckhmcUnk28 || !character->ogObj2 || !talk || talk->mem.size() < 4 || !character->ogNodes.empty()) return "special character";
		for (auto& type : kenv.levelObjects.categories[2].type)
			for (CKObject* object : type.objects)
				if (CKHook* other = object->dyncast<CKHook>(); other && other != hook && other->node.bound && other->node.get() && isPartOf(other->node.get(), node)) return "carries something else";
	}
	else if (gate) {
		if (gate->gateWings.size() != 1 || boundTo(gate->gateWings[0]) != node || groundsOf(hook).size() != 1) return "special gate";	// with more wings it is a whole room
		for (auto& ref : gate->gateNodes)
			if (!inside(boundTo(ref))) return "special gate";
		for (auto& ref : gate->gateHeroAnims)
			if (!boundTo(ref)) return "special animations";
		for (auto& ref : gate->gateSounds)
			if (!boundTo(ref)) return "special sounds";
		for (auto& look : gate->gateLooks)
			if (!look.camera || !look.camera->node.bound || !inside(look.camera->node.get())) return "special camera";
		if (!gate->gateCpnt || !gate->gateRumble || !gate->gateUnk2 || !dynamic_cast<CKUnknown*>(gate->gateTalk.get())) return "special gate";
	}
	else if (cage) {
		if (nodes.size() != 2 || groundsOf(hook).size() != 3 || !soundsOf(hook)) return "special cage";
		for (auto& ref : cage->cageNodes)
			if (!inside(boundTo(ref))) return "special cage";
		for (auto& ref : cage->cageParticles)
			if (!inside(boundTo(ref))) return "special cage";
		for (CAnimationDictionary* list : animsOf(cage))
			if (!list) return "special animations";
		for (auto& ref : cage->cageShadows)
			if (!ref) return "special cage";
		if (!cage->cageShake || !dynamic_cast<CKUnknown*>(cage->cageTalk.get()) || !cage->cageUnk1 || !cage->cageBall || !cage->cageBall->isSubclassOf<CKBoundingSphere>()) return "special cage";
		if (!cage->cageCamera || !cage->cageCamera->node.bound || !inside(cage->cageCamera->node.get())) return "special camera";
	}
	else return "unknown type";
	for (CSGHotSpot* spot : spotsOf(hook))
		if (!spot || !inside(boundTo(spot->csghsUnk0))) return "special place for the hero";
	CKSoundDictionaryID* sounds = soundsOf(hook);
	if (!sounds) return "";
	for (auto& ref : sounds->x2Sounds) {
		CKSound* sound = ref.bound && ref.get() ? ref.get()->dyncast<CKSound>() : nullptr;
		if (!sound) return "special sounds";
		if (auto* place = std::get_if<1>(&sound->sndPosition); place && !(place->bound && inside(place->get()))) return "special sounds";
		CKObject* wave = boundTo(sound->sndWaveObj);
		if (wave && !dynamic_cast<CKUnknown*>(wave)) return "special sounds";
	}
	return "";
}

std::string arthuritis::lookOf(const KEnvironment& kenv, CKHook* hook)
{
	CNode* node = hook->node->dyncast<CNode>();
	std::string key = std::to_string(hook->getClassFullID());
	if (CKHkArLedge* ledge = hook->dyncast<CKHkArLedge>()) {
		node = ledge->ledgeModel->dyncast<CNode>();
		for (int i = 0; i < 4; ++i) key += fmt::format("|{}", ledge->ledgeNumbers[i]);
	}
	if (CKHkArBar* bar = hook->dyncast<CKHkArBar>())
		for (float number : bar->barNumbers) key += fmt::format("|{}", number);
	if (!node) return "";
	std::set<std::string> models;	// their order is not always the same
	if (hook->isSubclassOf<CKHkPlatform>() || hook->isSubclassOf<CKHkArTurningMirror>() || hook->isSubclassOf<CKHkCrumblyZone>() || hook->isSubclassOf<CKHkDynamicObject>() || hook->isSubclassOf<CKHkMovableCharacter>()) modelsOf(kenv, node, models);
	if (CKHkMovableCharacter* character = hook->dyncast<CKHkMovableCharacter>()) key += fmt::format("|{}", (int)character->ogUnk1);	// stands, walks or flies
	if (CKHkArBridge* bridge = hook->dyncast<CKHkArBridge>()) key += fmt::format("|{}", bridge->bridgeDrawers.size());
	for (CKAnyGeometry* geo = node->geometry.get(); geo; geo = geo->nextGeo.get()) models.insert(shortOriginal(kenv, geo));
	if (CKHkArBar* bar = hook->dyncast<CKHkArBar>())
		for (CKAnyGeometry* geo = bar->barWeight->cast<CNode>()->geometry.get(); geo; geo = geo->nextGeo.get()) models.insert(shortOriginal(kenv, geo));
	if (hook->isSubclassOf<CKHkMovableCharacter>()) {	// some levels write the same names in small letters
		std::set<std::string> small;
		for (std::string model : models) {
			std::transform(model.begin(), model.end(), model.begin(), [](unsigned char c) { return (char)std::tolower(c); });
			if (const size_t tex = model.find(" - tex"); tex != std::string::npos) model[tex + 3] = 'T';
			small.insert(model);
		}
		models = std::move(small);
	}
	for (auto& model : models) key += "|" + model;
	return key;
}

std::vector<CKHook*> arthuritis::thingsToCopy(KEnvironment& kenv, bool forOtherLevel)
{
	std::vector<CKHook*> list;
	std::set<std::string> seen;
	auto hooks = hooksOfGame(kenv);
	std::stable_partition(hooks.begin(), hooks.end(), [&](CKHook* hook) { return !isAdded(kenv, hook); });
	for (CKHook* hook : hooks) {
		if (!whyNotCopied(kenv, hook).empty() || (forOtherLevel && !canComeFromOtherLevels(hook))) continue;
		const std::string key = lookOf(kenv, hook);	// same type and same model: one is enough
		if (key.empty()) continue;
		if (seen.insert(key).second) list.push_back(hook);
	}
	std::stable_partition(list.begin(), list.end(), [](CKHook* hook) { return hook->isSubclassOf<CKHkPressionStone>(); });
	return list;
}

// Blocks and bars also need groups, animations and collisions of the heroes. That works only inside a level so far
bool arthuritis::canComeFromOtherLevels(CKHook* hook)
{
	return !hook->isSubclassOf<CKHkArPushStack>() && !hook->isSubclassOf<CKHkArBar>();
}

bool arthuritis::isAdded(const KEnvironment& kenv, CKObject* object)
{
	const char* name = object ? kenv.getObjectName(object) : "";
	return !strncmp(name, "new_", 4) || !strncmp(name, "test_", 5);
}

CNode* arthuritis::copyScenery(EditorInterface& ui, CNode* original, KEnvironment& src, int to)
{
	auto& sector = ui.kenv.sectorObjects.at(to);
	CSGSectorRoot* root = sector.getFirst<CSGSectorRoot>();
	if (!root || !root->child || !sector.getFirst<CTextureDictionary>()) return nullptr;
	Copier copier{ ui, ui.kenv, src, src.getObjectSector(original), to };
	CNode* copy = copier.loose(original, root)->cast<CNode>();
	// The model is in the level file, but some textures are only in the sectors where the game uses it
	copier.scenery = true;
	for (copier.from = 0; copier.from < (int)src.sectorObjects.size(); ++copier.from)
		for (CKAnyGeometry* geo = original->geometry.get(); geo; geo = geo->nextGeo.get()) copier.textures(geo);
	if (to < (int)ui.str_protexdicts.size()) ui.str_protexdicts.at(to).reset(sector.getFirst<CTextureDictionary>());
	for (CKAnyGeometry* geo = copy->geometry.get(); geo; geo = geo->nextGeo.get()) geo->ogUnkObj = nullptr;	// particles on the grass of level 8
	if (const auto strangers = copier.strangers(); !strangers.empty()) {
		for (CKObject* object : strangers) printf("Copy of %s: link to (%d,%d) of the other level\n", src.getObjectName(original), object->getClassCategory(), object->getClassID());
		root->removeChild(copy);
		destroyObjects(ui.kenv, copier.made);
		return nullptr;
	}
	return copy;
}

CKHook* arthuritis::copyThing(EditorInterface& ui, CKHook* original, const Vector3& place, KEnvironment* source)
{
	auto& kenv = ui.kenv;
	const int to = sectorAt(kenv, place) - 1;
	auto& src = source ? *source : kenv;
	const bool foreign = &src != &kenv;
	if (to < 0 || !whyNotCopied(src, original).empty() || (foreign && !canComeFromOtherLevels(original)))
		return nullptr;
	CKGroup* group = groupOf(original, src.levelObjects.getFirst<CKGroupRoot>());
	if (group && foreign) group = groupLike(group, kenv.levelObjects.getFirst<CKGroupRoot>());
	auto& sector = kenv.sectorObjects[to];
	CSGSectorRoot* root = sector.getFirst<CSGSectorRoot>();
	if (!group || !root || !root->child || !sector.getFirst<CKMeshKluster>() || !sector.getFirst<CTextureDictionary>() || !sector.getFirst<CKSoundDictionary>())
		return nullptr;

	CKSceneNode* oldNode = original->node.get();
	Copier copier{ ui, kenv, src, sectorOf(src, oldNode), to };
	const Matrix before = oldNode->getGlobalMatrix();
	CKSceneNode* node = copier.loose(oldNode, root);

	CKHook* hook = nullptr;
	auto start = [&](auto* old) {
		auto* copy = copier.clone(old, -1, false);
		copy->x2Sector = to + 1;
		copy->node = node;
		copy->life = nullptr;
		EventClearer clearer;
		copy->virtualReflectMembers(clearer, &kenv);
		hook = copy;
		return copy;
	};
	std::string name;
	CKArLightCpnt* lights = nullptr;
	if (CKArLight* light = lightOf(original)) {
		lights = lightsOfLevel(copier, light->lightCpnt.get());
		if (!drawsRays(lights)) return nullptr;
	}
	auto startLight = [&](CKArLight* light, CKArLight* old) {
		light->lightCpnt = lights;
		light->lightTarget = old->lightTarget ? copier.spot(old->lightTarget.get()) : nullptr;
		light->lightExit = old->lightExit ? copier.spot(old->lightExit.get()) : nullptr;
		light->lightOwner = nullptr;
	};
	auto startRay = [&](CKHkArLightRay* ray, CKHkArLightRay* old) {
		startLight(ray, old);
		for (size_t i = 0; i < ray->rayAnims.size(); ++i) ray->rayAnims[i] = copier.animations(old->rayAnims[i]->cast<CAnimationDictionary>());
		CKSceneNode* second = old->raySecond.get();
		ray->raySecond = copier.nodes.count(second) ? copier.nodes.at(second) : copier.loose(second, root);
	};
	auto newSphere = [&](CKHook* old, CKHook* thing) {
		CKBoundingSphere* sphere = copier.clone(sphereOf(old)->cast<CKBoundingSphere>(), -1);
		sphere->object = thing;
		copyCollisions(copier, old, thing, sphereOf(old), sphere);
		return sphere;
	};
	auto copyCamera = [&](CKHkArCameraBeacon* old, CKGroup* cameras, const char* start) {
		CKHkArCameraBeacon* camera = copier.clone(old, -1, false);
		EventClearer clearer;
		camera->virtualReflectMembers(clearer, &kenv);
		camera->x2Sector = to + 1;
		camera->life = nullptr;
		camera->next = nullptr;
		camera->x2nextLife = nullptr;
		camera->node = copier.nodes.at(old->node.get());
		camera->node->cast<CSGAnchor>()->cameraBeacon = camera;
		camera->beaconArea = copier.shared(old->beaconArea.get());
		giveName(kenv, camera, freeName<CKHkArCameraBeacon>(kenv, start));
		cameras->addHook(camera);
		return camera;
	};
	if (CKHkArLightRay* old = original->dyncast<CKHkArLightRay>()) {
		name = freeName<CKHkArLightRay>(kenv, "new_ray_");
		CKHkArLightRay* ray = start(old);
		startRay(ray, old);
		ray->lightFlags = 1;
		ray->rayStart = 3;	// shines from the beginning
	}
	else if (CKHkArReceptacle* old = original->dyncast<CKHkArReceptacle>()) {
		name = freeName<CKHkArReceptacle>(kenv, "new_receptacle_");
		CKHkArReceptacle* receptacle = start(old);
		startLight(receptacle, old);
		receptacle->receptacleEffect = copier.nodes.at(old->receptacleEffect.get());
		for (size_t i = 0; i < receptacle->receptacleRings.size(); ++i) receptacle->receptacleRings[i].node = copier.nodes.at(old->receptacleRings[i].node.get());
		receptacle->receptacleStart = 0;
		receptacle->receptacleSphere = newSphere(old, receptacle);
		if (CKSoundDictionaryID* sounds = soundsOf(old)) receptacle->receptacleSounds = copier.sounds(sounds);
	}
	else if (CKHkArFixedMirror* old = original->dyncast<CKHkArFixedMirror>()) {
		name = freeName<CKHkArFixedMirror>(kenv, "new_mirror_");
		CKHkArFixedMirror* mirror = start(old);
		startLight(mirror, old);
		for (int i = 0; i < 2; ++i) {
			CKHkArLightRay* oldRay = old->mirrorRays[i].get();
			CKHkArLightRay* ray = start(oldRay);
			startRay(ray, oldRay);
			ray->node = copier.nodes.at(oldRay->node.get());
			ray->lightOwner = mirror;
			mirror->mirrorRays[i] = ray;
			mirror->mirrorNodes[i] = copier.nodes.at(old->mirrorNodes[i].get());
			giveName(kenv, ray, fmt::format("{}_ray_{}", name, i + 1));
			group->addHook(ray);
		}
		hook = mirror;
		mirror->mirrorAngle = 90.0f;
		mirror->mirrorAim = nullptr;	// like a real mirror
		mirror->mirrorSphere = newSphere(old, mirror);
		if (CKSoundDictionaryID* sounds = soundsOf(old)) mirror->mirrorSounds = copier.sounds(sounds);
	}
	else if (CKHkArTurningMirror* old = original->dyncast<CKHkArTurningMirror>()) {
		name = freeName<CKHkArTurningMirror>(kenv, "new_turning_mirror_");
		CKHkArLightRay* oldRay = old->turnRay.get();
		CKHkArLightRay* ray = start(oldRay);
		startRay(ray, oldRay);
		ray->node = copier.nodes.at(oldRay->node.get());
		giveName(kenv, ray, name + "_ray_1");
		group->addHook(ray);
		CKHkArTurningMirror* mirror = start(old);
		startLight(mirror, old);
		mirror->lightFlags &= ~CKArLight::IS_ON;
		mirror->turnRay = ray;
		ray->lightOwner = mirror;
		for (size_t i = 0; i < mirror->turnNodes.size(); ++i) mirror->turnNodes[i] = copier.nodes.at(old->turnNodes[i].get());
		for (size_t i = 0; i < mirror->turnSpots.size(); ++i) mirror->turnSpots[i] = copier.spot(old->turnSpots[i].get());
		mirror->turnGlow = copier.nodes.at(old->turnGlow.get());
		mirror->turnSphere = newSphere(old, mirror);
		mirror->turnCamera = nullptr;	// one of the game has none either. The normal camera stays
		mirror->turnSpeed = 80.0f;	// as most of the game
		mirror->turnUpDown = 80.0f;
		mirror->turnSides = 140.0f;
		for (size_t i = 0; i < mirror->turnHeroAnims.size(); ++i) mirror->turnHeroAnims[i] = copier.animations(old->turnHeroAnims[i]->cast<CAnimationDictionary>());
		for (auto& ref : mirror->turnEffects) ref = copier.noEffect(ref.get());
		if (CKSoundDictionaryID* sounds = soundsOf(old)) mirror->turnSounds = copier.sounds(sounds);
	}
	else if (CKHkPressionStone* old = original->dyncast<CKHkPressionStone>()) {
		name = freeName<CKHkPressionStone>(kenv, "new_plate_");
		CKHkPressionStone* plate = start(old);
		plate->ckhpsUnk6 = copier.nodes.at(old->ckhpsUnk6.get())->cast<CNode>();
		plate->ckhpsUnk7 = copier.ground(old->ckhpsUnk7.get());
		plate->ckhpsUnk8 = copier.ground(old->ckhpsUnk8.get());
		if (CKSoundDictionaryID* sounds = soundsOf(old)) plate->ckhpsUnk9 = copier.sounds(sounds);
	}
	else if (CKHkArLedge* old = original->dyncast<CKHkArLedge>()) {
		name = freeName<CKHkArLedge>(kenv, "new_ledge_");
		CKHkArLedge* ledge = start(old);
		ledge->ledgeModel = copier.nodes.at(old->ledgeModel.get());
		ledge->ledgeGround = copier.ground(old->ledgeGround.get());
		if (CKSoundDictionaryID* sounds = soundsOf(old)) ledge->ledgeSounds = copier.sounds(sounds);
		for (auto& ref : ledge->ledgeEffects) ref = copier.noEffect(ref.get());
	}
	else if (CKHkArPushStack* old = original->dyncast<CKHkArPushStack>()) {
		name = freeName<CKHkArPushStack>(kenv, "new_block_");
		CKGrpArPushStack* blocks = groupForBlocks(copier, old->blockGroup.get(), root);
		CKHkArPushStack* block = start(old);
		group = blocks;
		block->blockGroup = blocks;
		block->blockSounds = copier.sounds(soundsOf(old));
		block->blockGround = copier.ground(old->blockGround.get());
		for (size_t i = 0; i < block->blockEffects.size(); ++i) block->blockEffects[i] = copier.loose(old->blockEffects[i].get(), root);
		block->blockOther = nullptr;
		block->blockEnd = block->blockStart = before.getTranslationVector();	// no puzzle waits for it. Both follow when it is moved
		block->blockPart = copier.nodes.at(old->blockPart.get());
		block->blockSpot = copier.spot(spotsOf(old)[0]);
		block->blockShadow = copier.shared(old->blockShadow.get());
		block->blockTalk = copier.shared(old->blockTalk.get());
	}
	else if (CKHkArBar* old = original->dyncast<CKHkArBar>()) {
		name = freeName<CKHkArBar>(kenv, "new_bar_");
		CKHkArBar* bar = start(old);
		bar->barNodes[0] = node;
		for (int i = 1; i < 3; ++i) bar->barNodes[i] = copier.loose(old->barNodes[i].get(), root);
		bar->barWeight = copier.nodes.at(old->barWeight.get());
		for (size_t i = 0; i < bar->barHeroAnims.size(); ++i) bar->barHeroAnims[i] = copier.animations(old->barHeroAnims[i]->cast<CAnimationDictionary>());
		bar->barAnims = copier.animations(old->barAnims->cast<CAnimationDictionary>());
		if (CKSoundDictionaryID* sounds = soundsOf(old)) bar->barSounds = copier.sounds(sounds);
		for (size_t i = 0; i < bar->barGrounds.size(); ++i) bar->barGrounds[i] = copier.ground(old->barGrounds[i].get());
		CKBoundingSphere* sphere = copier.clone(old->barSphere->cast<CKBoundingSphere>(), -1);
		sphere->object = bar;
		bar->barSphere = sphere;
		const auto spots = spotsOf(old);
		for (size_t i = 0; i < spots.size(); ++i) bar->barSpots[i] = copier.spot(spots[i]);
		bar->barCamera = nullptr;	// it looks at the old place
		for (size_t i = 0; i < bar->barTalk.size(); ++i) bar->barTalk[i] = copier.shared(old->barTalk[i].get());
		copyCollisions(copier, old, bar, old->barSphere.get(), sphere);
	}
	else if (CKHkPlatform* old = original->dyncast<CKHkPlatform>()) {
		name = freeName<CKHkPlatform>(kenv, "new_lift_");
		CKHkPlatform* lift = start(old);
		for (size_t i = 0; i < lift->ckhpGrounds.size(); ++i) lift->ckhpGrounds[i] = copier.ground(old->ckhpGrounds[i].get());
		if (CKSoundDictionaryID* sounds = soundsOf(old)) lift->ckhpUnk6 = copier.sounds(sounds);
		newLift(lift);
		// It begins where the model stands now. moveHook takes that along
		for (int i = 0; i < 3; ++i) lift->ckhpUnk4[3 + i] = node->transform.m[3][i];
	}
	else if (CKHkArBridge* old = original->dyncast<CKHkArBridge>()) {
		name = freeName<CKHkArBridge>(kenv, "new_bridge_");
		CKHkArBridge* bridge = start(old);
		for (size_t i = 0; i < bridge->bridgeDrawers.size(); ++i) {
			auto &from = old->bridgeDrawers[i], &drawer = bridge->bridgeDrawers[i];
			drawer.groundA = copier.ground(from.groundA.get());
			drawer.model = copier.nodes.at(from.model.get());
			drawer.groundB = copier.ground(from.groundB.get());
		}
		for (size_t i = 0; i < bridge->bridgeParts.size(); ++i) {
			bridge->bridgeParts[i].ground = copier.ground(old->bridgeParts[i].ground.get());
			bridge->bridgeParts[i].model = copier.nodes.at(old->bridgeParts[i].model.get());
		}
		if (CKSoundDictionaryID* sounds = soundsOf(old)) bridge->bridgeSounds = copier.sounds(sounds);
		for (auto& way : bridge->bridgeWays) way = nullptr;	// they belong to the old place
		bridge->bridgeWall = copier.ground(old->bridgeWall.get());
	}
	else if (CKHkCrumblyZone* old = original->dyncast<CKHkCrumblyZone>()) {
		name = freeName<CKHkCrumblyZone>(kenv, "new_breakable_");
		CKHkCrumblyZone* breakable = start(old);
		if (CKSoundDictionaryID* sounds = soundsOf(old)) breakable->ckhczUnk0 = copier.sounds(sounds);
		breakable->ckhczUnk2 = node->cast<CNode>();
		if (CKSceneNode* broken = boundTo(old->ckhczUnk3))
			breakable->ckhczUnk3 = (copier.nodes.count(broken) ? copier.nodes.at(broken) : copier.loose(broken, root))->cast<CNode>();
		if (CGround* ground = boundTo(old->ckhczUnk1)) breakable->ckhczUnk1 = copier.ground(ground);
		for (size_t i = 0; i < breakable->ckhczGroundList1.size(); ++i)
			breakable->ckhczGroundList1[i] = copier.ground(old->ckhczGroundList1[i].get());
		CKOBB* box = copier.box(boundTo(old->ckhczUnk4));
		if (!box) return nullptr;
		box->object = breakable;
		breakable->ckhczUnk4 = box;
		copyCollisions(copier, old, breakable, boundTo(old->ckhczUnk4), box);
		breakable->ogProjectileAcc = copier.noEffect(old->ogProjectileAcc.get());
		if (CKObject* list = boundTo(old->ckhczUnk37)) breakable->ckhczUnk37 = copier.animations(list->cast<CAnimationDictionary>());
		breakable->ckhczUnk28 = kenv.levelObjects.getFirst<CKCrumblyZoneCpnt>();	// every level has one
		breakable->ckhczUnk11 = 0xFFFF;	// the map for finding ways is the one of the old place
		newBreakable(breakable);
	}
	else if (CKHkDynamicObject* old = original->dyncast<CKHkDynamicObject>()) {
		name = freeName<CKHkDynamicObject>(kenv, "new_moving_");
		CKHkDynamicObject* moving = start(old);
		if (CKObject* ground = boundTo(old->arUnkRef)) moving->arUnkRef = copier.ground(ground->cast<CDynamicGround>());
	}
	else if (CKHkMovableCharacter* old = original->dyncast<CKHkMovableCharacter>()) {
		name = freeName<CKHkMovableCharacter>(kenv, "new_character_");
		CKHkMovableCharacter* character = start(old);
		if (CKObject* list = boundTo(old->ckhmcUnk25)) character->ckhmcUnk25 = copier.animations(list->cast<CAnimationDictionary>());
		if (CKSoundDictionaryID* sounds = soundsOf(old)) character->ckhmcUnk26 = copier.sounds(sounds);
		CKBoundingSphere* sphere = copier.box(old->ckhmcUnk27.get());
		if (!sphere) return nullptr;
		sphere->object = character;
		character->ckhmcUnk27 = sphere;
		copyCollisions(copier, old, character, old->ckhmcUnk27.get(), sphere);
		character->ckhmcUnk28 = copier.clone(old->ckhmcUnk28.get(), -1);
		character->ogObj2 = copier.shared(old->ogObj2.get());
		character->ogObj3 = copier.noTalk(old->ogObj3.get());
		newCharacter(character);
	}
	else if (CKHkArFightDoor* old = original->dyncast<CKHkArFightDoor>()) {
		name = freeName<CKHkArFightDoor>(kenv, "new_locked_gate_");
		CKArFightDoorCpnt* cpnt = gatesOfLevel(copier, old->gateCpnt.get());
		CKGroup* cameras = groupOf(old->gateLooks[0].camera.get(), src.levelObjects.getFirst<CKGroupRoot>());
		if (cameras && foreign) cameras = groupLike(cameras, kenv.levelObjects.getFirst<CKGroupRoot>());
		if (!cpnt || !cameras) return nullptr;
		CKHkArFightDoor* gate = start(old);
		copier.loose(old->key(), root);
		for (size_t i = 0; i < gate->gateWings.size(); ++i) gate->gateWings[i] = copier.nodes.at(boundTo(old->gateWings[i]));
		for (size_t i = 0; i < gate->gateWalls.size(); ++i) gate->gateWalls[i] = copier.ground(boundTo(old->gateWalls[i]));
		for (size_t i = 0; i < gate->gateNodes.size(); ++i) gate->gateNodes[i] = copier.nodes.at(boundTo(old->gateNodes[i]));
		for (size_t i = 0; i < gate->gateHeroAnims.size(); ++i) gate->gateHeroAnims[i] = copier.animations(boundTo(old->gateHeroAnims[i]));
		for (size_t i = 0; i < gate->gateSounds.size(); ++i) gate->gateSounds[i] = copier.sounds(boundTo(old->gateSounds[i]));
		for (size_t i = 0; i < gate->gateSpots.size(); ++i) gate->gateSpots[i] = copier.spot(old->gateSpots[i].get());
		for (auto& way : gate->gateWays) way = nullptr;	// ways through the gate for enemies
		gate->gateCpnt = cpnt;
		gate->gateRumble = copier.shared(old->gateRumble.get());
		gate->gateUnk2 = copier.shared(old->gateUnk2.get());
		gate->gateTalk = copier.noTalk(old->gateTalk.get());
		for (size_t i = 0; i < gate->gateLooks.size(); ++i) {
			gate->gateLooks[i].camera = copyCamera(old->gateLooks[i].camera.get(), cameras, "new_gate_camera_");
		}
		// Like the gate of level 7. The one of level 2 belongs to the lesson with Pinpin
		gate->x2UnkA = 0x200020C;
		gate->gateStart1 = 0;
		gate->gateStart2 = 1;
	}
	else if (CKHkArHeroCage* old = original->dyncast<CKHkArHeroCage>()) {
		name = freeName<CKHkArHeroCage>(kenv, "new_cage_");
		CKHkArCameraBeacon* oldCamera = old->cageCamera.get();
		CKGroup* cameras = groupOf(oldCamera, src.levelObjects.getFirst<CKGroupRoot>());
		if (cameras && foreign) cameras = groupLike(cameras, kenv.levelObjects.getFirst<CKGroupRoot>());
		if (!cameras) return nullptr;
		CKHkArHeroCage* cage = start(old);
		for (CKSceneNode* mosquito : old->looseNodes()) copier.loose(mosquito, root);
		for (size_t i = 0; i < cage->cageHeroAnims.size(); ++i) cage->cageHeroAnims[i] = copier.animations(boundTo(old->cageHeroAnims[i]));
		for (size_t i = 0; i < cage->cageAnims.size(); ++i) cage->cageAnims[i] = copier.animations(boundTo(old->cageAnims[i]));
		cage->cagePilotAnims = copier.animations(boundTo(old->cagePilotAnims));
		cage->cageSounds = copier.sounds(boundTo(old->cageSounds));
		for (size_t i = 0; i < cage->cageGrounds.size(); ++i) cage->cageGrounds[i] = copier.ground(boundTo(old->cageGrounds[i]));
		for (size_t i = 0; i < cage->cageNodes.size(); ++i) cage->cageNodes[i] = copier.nodes.at(boundTo(old->cageNodes[i]));
		for (size_t i = 0; i < cage->cageParticles.size(); ++i) cage->cageParticles[i] = copier.nodes.at(boundTo(old->cageParticles[i]));
		for (size_t i = 0; i < cage->cageSpots.size(); ++i) cage->cageSpots[i] = copier.spot(old->cageSpots[i].get());
		for (auto& ref : cage->cageShadows) ref = copier.shared(ref.get());
		cage->cageShake = copier.shared(old->cageShake.get());
		cage->cageTalk = copier.noTalk(old->cageTalk.get());
		cage->cageUnk1 = copier.shared(old->cageUnk1.get());
		cage->cageBall = newSphere(old, cage);
		cage->cageCamera = copyCamera(oldCamera, cameras, "new_cage_camera_");
		// The original cameras stand at fixed places. The game works without them, level 12 has a fight like that
		for (auto& ref : cage->cageLooks1) ref = nullptr;
		for (auto& ref : cage->cageLooks2) ref = nullptr;
		for (auto& ref : cage->cageScreen) ref = copier.screenEffect(ref.get());
		// Waits high above, invisible, until a trigger sends it down
		cage->cageFlags = CKHkArHeroCage::START_UP | CKHkArHeroCage::AGAIN_UP | CKHkArHeroCage::AGAIN_VISIBLE;
	}
	else {
		CKHkDoor* oldDoor = original->cast<CKHkDoor>();
		name = freeName<CKHkDoor>(kenv, "new_gate_");
		CKHkDoor* door = start(oldDoor);
		CKSceneNode* leaf = boundTo(oldDoor->ckhdUnk6);
		door->ckhdUnk6 = leaf ? copier.nodes.at(leaf) : nullptr;
		door->ckhdUnk7 = nullptr;	// ways through the door for enemies
		door->ckhdUnk8 = nullptr;
		if (CGround* barrier = boundTo(oldDoor->ckhdGround)) door->ckhdGround = copier.ground(barrier);
		if (CKSoundDictionaryID* sounds = soundsOf(oldDoor)) door->ckhdUnk3 = copier.sounds(sounds);
		door->pfxData = copier.noEffect(oldDoor->pfxData.get());
	}
	giveName(kenv, hook, name);
	group->addHook(hook);
	if (foreign || copier.from != to)
		ui.str_protexdicts.at(to).reset(sector.getFirst<CTextureDictionary>());

	Matrix after = before;
	after.setTranslation(Vector3(0.0f, 0.0f, 0.0f));
	if (CKHkDoor* door = original->dyncast<CKHkDoor>(); door && boundTo(door->ckhdGround) && !boundTo(door->ckhdGround)->isSubclassOf<CDynamicGround>()) {
		// A gate faces the camera, in steps of 90 degrees so that all gates fit together
		const auto& box = door->ckhdGround->aabb;
		const bool thinInX = box.highCorner.x - box.lowCorner.x < box.highCorner.z - box.lowCorner.z;
		if (thinInX != (std::abs(ui.camera.direction.x) > std::abs(ui.camera.direction.z)))
			after = after * Matrix::getRotationYMatrix(1.5707963f);
	}
	if (CKHkArFightDoor* gate = original->dyncast<CKHkArFightDoor>()) {
		// The heroes open it from the side where the bar is: that side faces the camera, in steps of 90 degrees
		const auto wallMiddle = (boundTo(gate->gateWalls[0])->aabb.lowCorner + boundTo(gate->gateWalls[0])->aabb.highCorner) * 0.5f;
		const Vector3 side = spotPlace(gate->gateSpots[0].get()) - wallMiddle;
		const auto& box = boundTo(gate->gateWalls[0])->aabb;
		const bool thinInX = box.highCorner.x - box.lowCorner.x < box.highCorner.z - box.lowCorner.z;
		const Vector3 front = thinInX ? Vector3(side.x < 0.0f ? -1.0f : 1.0f, 0.0f, 0.0f) : Vector3(0.0f, 0.0f, side.z < 0.0f ? -1.0f : 1.0f);
		const bool alongX = std::abs(ui.camera.direction.x) > std::abs(ui.camera.direction.z);
		const Vector3 wanted = alongX ? Vector3(ui.camera.direction.x < 0.0f ? 1.0f : -1.0f, 0.0f, 0.0f) : Vector3(0.0f, 0.0f, ui.camera.direction.z < 0.0f ? 1.0f : -1.0f);
		for (int i = 0; i < 4; ++i) {
			const Matrix turned = Matrix::getRotationYMatrix(1.5707963f * i);
			if (front.transform(turned).dot(wanted) > 0.9f) {
				after = after * turned;
				break;
			}
		}
	}
	if (hook->isSubclassOf<CKHkArPushStack>()) after = Matrix::getIdentity();
	if (hook->isSubclassOf<CKHkMovableCharacter>()) {	// looks at the camera
		const Vector3 up(0.0f, 1.0f, 0.0f), at = Vector3(-ui.camera.direction.x, 0.0f, -ui.camera.direction.z).normal(), right = up.cross(at);
		const Vector3* rows[3] = { &right, &up, &at };
		for (int i = 0; i < 3 && std::abs(at.len3() - 1.0f) < 0.01f; ++i) {
			const float size = Vector3(before.m[i][0], before.m[i][1], before.m[i][2]).len3();
			after.m[i][0] = rows[i]->x * size, after.m[i][1] = rows[i]->y * size, after.m[i][2] = rows[i]->z * size;
		}
	}
	if (CKHkPlatform* old = original->dyncast<CKHkPlatform>()) {
		// The turn it has when it stands still. The model of the original can be in the middle of a movement
		const float x = old->ckhpUnk5[0], y = old->ckhpUnk5[1], z = old->ckhpUnk5[2], w = old->ckhpUnk5[3];
		const float turn[3][3] = { { 1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w) }, { 2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w) }, { 2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y) } };
		after = Matrix::getIdentity();
		for (int i = 0; i < 3; ++i)
			for (int j = 0; j < 3; ++j) after.m[i][j] = turn[i][j];
	}
	if (lights) {
		// A ray shines the way the camera looks, a mirror sends that light to the right, a receptacle stands upright
		const bool alongX = std::abs(ui.camera.direction.x) > std::abs(ui.camera.direction.z);
		const Vector3 way = alongX ? Vector3(ui.camera.direction.x < 0.0f ? -1.0f : 1.0f, 0.0f, 0.0f) : Vector3(0.0f, 0.0f, ui.camera.direction.z < 0.0f ? -1.0f : 1.0f);
		const Vector3 above(0.0f, 1.0f, 0.0f);
		auto axes = [&](const Vector3& up, const Vector3& at) {
			const Vector3 right = up.cross(at);
			const Vector3* rows[3] = { &right, &up, &at };
			for (int i = 0; i < 3; ++i) after.m[i][0] = rows[i]->x, after.m[i][1] = rows[i]->y, after.m[i][2] = rows[i]->z;
		};
		after = Matrix::getIdentity();
		if (hook->isSubclassOf<CKHkArLightRay>()) axes(way, above);
		if (hook->isSubclassOf<CKHkArTurningMirror>()) axes(above, way);	// it shines away from the camera, and the hero gets on from this side
		if (hook->isSubclassOf<CKHkArFixedMirror>()) axes(above, (way.cross(above) - way).normal());
	}
	after.setTranslation(place);
	ui.moveHook(hook, after);
	if (const auto strangers = copier.strangers(); !strangers.empty()) {
		for (CKObject* object : strangers) printf("Copy of %s: link to %s (%d,%d) of the other level\n", src.getObjectName(original), src.getObjectName(object), object->getClassCategory(), object->getClassID());
		removeThing(ui, hook);
		return nullptr;
	}
	return hook;
}

bool arthuritis::floorAt(EditorInterface& ui, const Vector3& place, CKHook* ignore, float& height, const std::vector<CGround*>& without)
{
	const int sector = sectorAt(ui.kenv, place);
	if (sector <= 0) return false;
	CKMeshKluster* kluster = ui.kenv.sectorObjects[sector - 1].getFirst<CKMeshKluster>();
	const auto own = ignore ? groundsOf(ignore) : std::vector<CGround*>();
	bool found = false;
	if (!kluster) return false;
	for (auto& ref : kluster->grounds) {
		CGround* ground = ref.get();
		if (!ground || ground->isSubclassOf<CDynamicGround>() || std::find(own.begin(), own.end(), ground) != own.end() || isWallOfFence(ui.kenv, ground)) continue;
		if (std::find(without.begin(), without.end(), ground) != without.end()) continue;
		for (auto& triangle : ground->triangles) {
			const Vector3 &a = ground->vertices[triangle.indices[0]], &b = ground->vertices[triangle.indices[1]], &c = ground->vertices[triangle.indices[2]];
			const float area = (b.x - a.x) * (c.z - a.z) - (c.x - a.x) * (b.z - a.z);
			if (std::abs(area) < 1e-6f) continue;	// a wall
			const float u = ((place.x - a.x) * (c.z - a.z) - (c.x - a.x) * (place.z - a.z)) / area;
			const float v = ((b.x - a.x) * (place.z - a.z) - (place.x - a.x) * (b.z - a.z)) / area;
			if (u < -1e-4f || v < -1e-4f || u + v > 1.0001f) continue;
			const float y = a.y + u * (b.y - a.y) + v * (c.y - a.y);
			if (y <= place.y + 1.5f && (!found || y > height)) {
				height = y;
				found = true;
			}
		}
	}
	return found;
}

std::vector<CGround*> arthuritis::groundsOfAdded(KEnvironment& kenv)
{
	std::vector<CGround*> grounds;
	for (CKHook* hook : hooksOfGame(kenv))
		if (isAdded(kenv, hook))
			for (CGround* ground : groundsOf(hook)) grounds.push_back(ground);
	for (auto& sector : kenv.sectorObjects)
		for (CKObject* ground : sector.getClassType<CGround>().objects)
			if (isWallOfFence(kenv, ground->cast<CGround>()) || isFloorOfPlanks(kenv, ground->cast<CGround>()) || isGroundOfTerrain(kenv, ground->cast<CGround>())) grounds.push_back(ground->cast<CGround>());
	return grounds;
}

Vector3 arthuritis::placeInFront(EditorInterface& ui)
{
	// On the floor where the camera looks, if that is not too far away
	const Vector3 start = ui.camera.position, way = ui.camera.direction.normal();
	for (float distance = 2.0f; distance <= 25.0f; distance += 0.25f) {
		const Vector3 place = start + way * distance;
		float height;
		if (floorAt(ui, place, nullptr, height) && place.y <= height)
			return Vector3(place.x, height, place.z);
	}
	return start + way * 8.0f;
}

// All blocks of the game stand in the middle of squares of one metre, and face one of the four sides
static void snapBlock(Matrix& place)
{
	const float quarter = 1.5707963f, angle = std::round(std::atan2(place._31, place._33) / quarter) * quarter;
	const Vector3 position = place.getTranslationVector();
	place = Matrix::getRotationYMatrix(angle);
	for (int i = 0; i < 3; ++i)
		for (int j = 0; j < 3; ++j) place.m[i][j] = std::round(place.m[i][j]);
	place.setTranslation(Vector3(std::floor(position.x) + 0.5f, position.y, std::floor(position.z) + 0.5f));
}

void arthuritis::stickToFloor(EditorInterface& ui, CKSceneNode* node, Matrix& place)
{
	CKHook* hook = ui.hookOfNode(node);
	if (isNewScenery(ui.kenv, node)) {
		const Vector3 position = place.getTranslationVector();
		if (isFenceKind(sceneryKind(ui.kenv, node))) {
			if (float height; floorAt(ui, position, nullptr, height) && position.y - height < 4.0f) place._42 = height;
			return;
		}
		// Only from close by: planks and vines can hang in the air. The place of a model can be above its lowest point
		const float low = isNewPlanks(ui.kenv, node) ? lowestPoint(node) : 0.0f;
		std::vector<CGround*> own;
		if (CGround* floor = floorOfPlanks(ui.kenv, node)) own.push_back(floor);
		if (float height; floorAt(ui, position, nullptr, height, own) && std::abs(position.y + low - height) < 0.6f) place._42 = height - low;
		return;
	}
	if (isTerrain(ui.kenv, node)) {	// only from close by, so that it can also hang in the air
		const Vector3 position = place.getTranslationVector();
		if (float height; floorAt(ui, position, nullptr, height, groundsOfTerrain(ui.kenv, node)) && position.y - height < 1.0f) place._42 = height;
		return;
	}
	if (!hook || hook->node.get() != node || !isAdded(ui.kenv, hook) || hook->isSubclassOf<CKHkArLedge>()) return;	// ledges are in the air
	if (hook->isSubclassOf<CKHkArPushStack>()) snapBlock(place);
	const Vector3 position = place.getTranslationVector();
	float height;
	if (CKArLight* light = hook->isSubclassOf<CKHkArTurningMirror>() ? nullptr : lightOf(hook)) {	// that one stands on the floor
		float target = 0.0f;	// how far the light meets it above its own place, as it is turned now
		if (CSGHotSpot* spot = light->lightTarget.get())
			target = spotPlace(spot).transform(hook->node->getGlobalMatrix().getInverse4x3() * place).y - place._42;
		if (floorAt(ui, position, hook, height) && position.y - height < 4.0f) place._42 = height + LIGHT_ABOVE_FLOOR - target;
		return;
	}
	if (floorAt(ui, position, hook, height) && position.y - height < 4.0f)
		place._42 = height + (hook->isSubclassOf<CKHkPressionStone>() ? PLATE_ABOVE_FLOOR
			: hook->isSubclassOf<CKHkPlatform>() || hook->isSubclassOf<CKHkArBridge>() ? PLATE_ABOVE_FLOOR - topOf(hook) : 0.0f);	// a hero can walk onto it
}

std::vector<EventSlot> arthuritis::eventSlots(EditorInterface& ui, CKObject* object)
{
	std::vector<EventSlot> slots;
	if (!object) return slots;
	const auto* properties = propertiesOf(ui, object);
	if (!properties) return slots;
	for (auto& [slot, node] : eventNodes(ui.kenv, object)) {
		auto it = properties->find(slot);
		if (it == properties->end()) continue;	// nobody knows what it means
		const std::string english = it->is_string() ? it->get<std::string>() : it->is_object() ? it->value<std::string>("name", "") : "";
		const std::string french = it->is_object() ? it->value<std::string>("elbName", english) : english;
		if (english.empty()) continue;
		std::string word = english;
		word[0] = (char)std::tolower((unsigned char)word[0]);
		slots.push_back({ slot, word, french, node });
	}
	return slots;
}

CKTrigger* arthuritis::newRule(EditorInterface& ui, CKObject* sender, const std::string& slot, int sector)
{
	auto& kenv = ui.kenv;
	EventNode* event = nodeOf(kenv, sender, slot);
	if (!event) return nullptr;
	CKTrigger* rule = kenv.createObject<CKTrigger>(-1);
	CKComparator* is = kenv.createObject<CKComparator>(-1);
	CKComparedData* left = kenv.createObject<CKComparedData>(-1);
	CKComparedData* yes = kenv.createObject<CKComparedData>(-1);
	left->cmpdatType = 2 << 2;
	left->cmpdatValue.emplace<2>().cmpdatT2Trigger = rule;
	yes->cmpdatType = 1 << 2;
	yes->cmpdatValue.emplace<1>().value.emplace<0>((uint8_t)1);
	is->condNodeType = 4 << 1;	// "is"
	is->leftCmpData = left;
	is->rightCmpData = yes;
	rule->condition = is;
	event->enx2.datas.emplace_back(left);
	const std::string name = freeName<CKTrigger>(kenv, "new_trigger_");
	groupForRules(kenv, sector)->triggers.emplace_back(rule);
	giveName(kenv, left, eventName(ui, sender, slot));
	giveName(kenv, yes, "Vrai");
	giveName(kenv, is, "Egal");
	giveName(kenv, rule, name);
	return rule;
}

bool arthuritis::canChangeEvent(EditorInterface& ui, const Logic& logic, CKComparedData* data)
{
	if (!data || data->getDataType() != 2) return false;
	const auto* source = logic.sourceOf(data);
	return source && source->owner && nodeOf(ui.kenv, source->owner, source->slot);
}

bool arthuritis::setEvent(EditorInterface& ui, const Logic& logic, CKComparedData* data, CKObject* sender, const std::string& slot)
{
	EventNode* to = sender ? nodeOf(ui.kenv, sender, slot) : nullptr;
	if (!to || !canChangeEvent(ui, logic, data)) return false;
	const auto source = *logic.sourceOf(data);
	EventNode* from = nodeOf(ui.kenv, source.owner, source.slot);
	std::erase_if(from->enx2.datas, [&](auto& ref) { return ref.get() == data; });
	to->enx2.datas.emplace_back(data);
	ui.kenv.setObjectName(data, eventName(ui, sender, slot));
	return true;
}

// ---- Markers ----

namespace {
	struct MarkerInfo { int id; const char *word, *file; float above; };
	// Heights as most of the markers in the levels have them
	const MarkerInfo g_markers[] = {
		{ 45, "Dragonfly egg", "egg", 0.3f },
		{ 46, "Surprise snail", "surprise_snail", 0.0f },
		{ 56, "Small brambles A", "small_brambles_a", 0.2f },
		{ 57, "Small brambles B", "small_brambles_b", 0.2f },
		{ 58, "Large brambles A", "large_brambles_a", 0.2f },
		{ 59, "Large brambles B", "large_brambles_b", 0.2f },
		{ 60, "Huge brambles", "huge_brambles", 0.2f },
	};
	const MarkerInfo* markerInfo(int id)
	{
		for (auto& info : g_markers)
			if (info.id == id) return &info;
		return nullptr;
	}
}

float arthuritis::markerAboveFloor(int id)
{
	auto* info = markerInfo(id);
	return info ? info->above : 0.0f;
}

CSGBranch* arthuritis::modelOfPool(EditorInterface& ui, CKObject* pool)
{
	CKGroup* group = pool ? pool->dyncast<CKGroup>() : nullptr;
	CKHook* hook = group ? group->childHook.get() : nullptr;
	if (!hook) return nullptr;
	if (hook->getClassFullID() == (CKHook::CATEGORY | (85 << 6)) || hook->getClassFullID() == (CKHook::CATEGORY | (67 << 6))) {
		// Number, group, model. Only the level file has them, and their numbers never change
		const auto data = hook->getUndecodedData();
		if (data.size() < 12) return nullptr;
		uint32_t id;
		memcpy(&id, data.data() + 8, 4);
		CKObject* model = id == 0xFFFFFFFF ? nullptr : ui.kenv.getObjPnt(id);
		return model ? model->dyncast<CSGBranch>() : nullptr;
	}
	CKSceneNode* node = hook->node.bound ? hook->node.get() : nullptr;
	return node ? node->dyncast<CSGBranch>() : nullptr;
}

std::vector<MarkerKind> arthuritis::markersToAdd(EditorInterface& ui)
{
	std::vector<MarkerKind> kinds;
	CKSrvBeacon* service = ui.kenv.levelObjects.getFirst<CKSrvBeacon>();
	if (!service || sectorForNewThings(ui.kenv) <= 0) return kinds;
	for (int handler = 0; handler < (int)service->handlers.size(); ++handler) {
		auto* info = markerInfo(service->handlers[handler].handlerId);
		if (!info) continue;
		// Another one is needed as an example of how it starts
		bool found = false;
		for (auto& sector : service->beaconSectors)
			for (auto& kluster : sector.beaconKlusters) found |= !kluster->bings[handler].beacons.empty();
		if (!found) continue;
		std::string model;
		if (CSGBranch* node = modelOfPool(ui, service->handlers[handler].object.get())) model = shortOriginal(ui.kenv, node);
		kinds.push_back({ handler, info->id, info->word, model });
	}
	std::stable_sort(kinds.begin(), kinds.end(), [](auto& a, auto& b) { return a.id < b.id; });
	return kinds;
}

void arthuritis::nameMarker(EditorInterface& ui, CKBeaconKluster* kluster, int handler)
{
	auto& kenv = ui.kenv;
	auto* info = markerInfo(kenv.levelObjects.getFirst<CKSrvBeacon>()->handlers[handler].handlerId);
	if (!info) return;
	for (int number = 1;; ++number) {
		const std::string name = fmt::format("new_{}_{:02}", info->file, number);
		bool used = false;
		for (auto& sector : kenv.sectorObjects)
			for (CKObject* other : sector.getClassType<CKBeaconKluster>().objects) used |= name == kenv.getObjectName(other);
		if (used) continue;
		giveName(kenv, kluster, name);
		return;
	}
}

CKBeaconKluster* arthuritis::addMarker(EditorInterface& ui, const MarkerKind& kind, const Vector3& place)
{
	auto& kenv = ui.kenv;
	CKSrvBeacon* service = kenv.levelObjects.getFirst<CKSrvBeacon>();
	const int sector = sectorAt(kenv, place);
	if (!service || sector <= 0 || sector >= (int)service->beaconSectors.size()) return nullptr;
	// The upper half says what is inside a surprise: the most common of the level. The lower half is the direction
	std::map<uint16_t, int> contents;
	for (auto& other : service->beaconSectors)
		for (auto& kluster : other.beaconKlusters)
			for (auto& beacon : kluster->bings[kind.handler].beacons) contents[beacon.params & 0xFF00]++;
	if (contents.empty()) return nullptr;
	SBeacon beacon;
	beacon.setPosition(place);
	beacon.params = std::max_element(contents.begin(), contents.end(), [](auto& a, auto& b) { return a.second < b.second; })->first;
	const int index = service->addKluster(kenv, sector);
	const int number = service->addBeacon(sector, index, kind.handler, beacon);
	service->copyStartState(kenv, sector, index, kind.handler, number);
	CKBeaconKluster* kluster = service->beaconSectors[sector].beaconKlusters[index].get();
	service->updateKlusterBounds(kluster);
	nameMarker(ui, kluster, kind.handler);
	return kluster;
}

std::string arthuritis::nameOfAdded(const KEnvironment& kenv, CKObject* object)
{
	if (object->isSubclassOf<CKSceneNode>()) return names().useFrench ? sceneryName(kenv, object).second : sceneryName(kenv, object).first;
	if (!object->isSubclassOf<CKBeaconKluster>()) return names().of(object);
	std::string name = kenv.getObjectName(object);
	if (name.empty()) return "This marker";
	name = "New " + name.substr(std::min<size_t>(4, name.size()));
	std::replace(name.begin(), name.end(), '_', ' ');
	return name;
}

// ---- Removing ----

namespace {
	bool isAddedRule(const KEnvironment& kenv, CKObject* object)
	{
		// All triggers of the game have their group in the name: "S01_Ouverture (/S00_Domaine racine/...)". So a new name does not matter
		const char* name = kenv.getObjectName(object);
		return object->isSubclassOf<CKTrigger>() && (!strstr(name, " (/") || !strncmp(name, "new_trigger_", 12) || !strncmp(name, "new_rule_", 9) || !strncmp(name, "Test plate ", 11));
	}

	void nodeParts(CKSceneNode* node, std::vector<CKObject*>& parts)
	{
		parts.push_back(node);
		if (CNode* n = node->dyncast<CNode>())
			for (CKAnyGeometry* geo = n->geometry.get(); geo; geo = geo->nextGeo.get()) {
				parts.push_back(geo);
				if (geo->material) parts.push_back(geo->material.get());
			}
		CSGBranch* branch = node->dyncast<CSGBranch>();
		if (!branch) return;
		for (CKSceneNode* child = branch->child.get(); child; child = child->next.get())
			nodeParts(child, parts);
		if (CAnimatedNode* moved = node->dyncast<CAnimatedNode>()) {
			if (moved->ogBlender) playerParts(moved->ogBlender.get(), parts);
			for (CKSceneNode* part = moved->branchs.get(); part; part = part->next.get()) nodeParts(part, parts);
		}
	}

	void soundParts(CKSoundDictionaryID* sounds, std::vector<CKObject*>& parts)
	{
		if (!sounds) return;
		parts.push_back(sounds);
		for (auto& ref : sounds->x2Sounds)
			if (ref.bound && ref.get()) parts.push_back(ref.get());
	}

	// Nodes with nothing but the sector above them
	std::vector<CKSceneNode*> looseNodes(CKHook* hook)
	{
		std::vector<CKSceneNode*> nodes;
		if (hook->node.bound && hook->node.get()) nodes.push_back(hook->node.get());
		if (CKHkArBar* bar = hook->dyncast<CKHkArBar>())
			for (CKSceneNode* node : bar->looseNodes()) nodes.push_back(node);
		for (CKHook* part : withRays(hook))
			if (CKHkArLightRay* ray = part->dyncast<CKHkArLightRay>())
				for (CKSceneNode* node : ray->looseNodes()) nodes.push_back(node);
		if (CKHkArPushStack* block = hook->dyncast<CKHkArPushStack>())
			for (auto& ref : block->blockEffects)
				if (boundTo(ref)) nodes.push_back(boundTo(ref));
		if (CKHkCrumblyZone* breakable = hook->dyncast<CKHkCrumblyZone>())
			if (CKSceneNode* broken = boundTo(breakable->ckhczUnk3); broken && !isPartOf(broken, hook->node.get())) nodes.push_back(broken);
		if (CKHkArFightDoor* gate = hook->dyncast<CKHkArFightDoor>(); gate && gate->key()) nodes.push_back(gate->key());
		if (CKHkArHeroCage* cage = hook->dyncast<CKHkArHeroCage>())
			for (CKSceneNode* node : cage->looseNodes()) nodes.push_back(node);
		return nodes;
	}

	void takeOut(CKSceneNode* node)
	{
		if (CSGBranch* parent = node->parent ? node->parent->dyncast<CSGBranch>() : nullptr) parent->removeChild(node);
	}

	// Everything that belongs to a thing alone. Recordings and textures stay in the sector, for the next copy
	std::vector<CKObject*> partsOf(CKHook* hook)
	{
		std::vector<CKObject*> parts = { hook };
		for (CKSceneNode* node : looseNodes(hook)) nodeParts(node, parts);
		for (CGround* ground : groundsOf(hook)) parts.push_back(ground);
		soundParts(soundsOf(hook), parts);
		auto add = [&](CKObject* object) { if (object) parts.push_back(object); };
		for (CSGHotSpot* spot : spotsOf(hook)) add(spot);
		if (CKHkArPushStack* block = hook->dyncast<CKHkArPushStack>()) {
			add(block->blockShadow.get());
			add(block->blockTalk.get());
		}
		if (CKHkArBar* bar = hook->dyncast<CKHkArBar>()) {
			for (CAnimationDictionary* list : animsOf(bar)) add(list);
			add(bar->barSphere.get());
			for (auto& ref : bar->barTalk) add(ref.get());
		}
		if (CKHkCrumblyZone* breakable = hook->dyncast<CKHkCrumblyZone>()) {
			add(sphereOf(hook));
			add(boundTo(breakable->ckhczUnk37));
		}
		if (CKHkArFightDoor* gate = hook->dyncast<CKHkArFightDoor>()) {
			for (auto& ref : gate->gateHeroAnims) add(boundTo(ref));
			for (auto& ref : gate->gateSounds) soundParts(boundTo(ref), parts);
			add(gate->gateRumble.get());
			add(gate->gateUnk2.get());
			add(gate->gateTalk.get());
			for (auto& look : gate->gateLooks) {
				add(look.camera.get());
				if (look.camera) add(look.camera->beaconArea.get());
			}
		}
		if (CKHkArHeroCage* cage = hook->dyncast<CKHkArHeroCage>()) {
			for (CAnimationDictionary* list : animsOf(cage)) add(list);
			for (auto& ref : cage->cageShadows) add(ref.get());
			for (auto& ref : cage->cageScreen) add(ref.get());
			for (CKObject* part : { cage->cageShake.get(), cage->cageTalk.get(), cage->cageUnk1.get(), sphereOf(cage), (CKObject*)cage->cageCamera.get() }) add(part);
			if (cage->cageCamera) add(cage->cageCamera->beaconArea.get());
		}
		if (CKHkMovableCharacter* character = hook->dyncast<CKHkMovableCharacter>()) {
			add(sphereOf(hook));
			add(boundTo(character->ckhmcUnk25));
			add(character->ckhmcUnk28.get());
			add(character->ogObj2.get());
			add(character->ogObj3.get());
		}
		if (lightOf(hook)) {
			add(sphereOf(hook));
			for (CKHook* part : withRays(hook)) {
				if (part != hook) add(part);
				if (CKHkArLightRay* ray = part->dyncast<CKHkArLightRay>())
					for (CAnimationDictionary* list : animsOf(ray)) add(list);
			}
			if (CKHkArTurningMirror* mirror = hook->dyncast<CKHkArTurningMirror>())
				for (CAnimationDictionary* list : animsOf(mirror)) add(list);
		}
		return parts;
	}

	template <class F> void forEachData(CKConditionNode* node, F&& f)
	{
		if (!node) return;
		if (CKCombiner* all = node->dyncast<CKCombiner>())
			for (auto& child : all->condNodeChildren) forEachData(child.get(), f);
		if (CKComparator* is = node->dyncast<CKComparator>())
			for (CKComparedData* data : { is->leftCmpData.get(), is->rightCmpData.get() })
				if (data) f(data);
	}

	void conditionParts(CKConditionNode* node, std::vector<CKObject*>& parts)
	{
		if (!node) return;
		parts.push_back(node);
		if (CKCombiner* all = node->dyncast<CKCombiner>())
			for (auto& child : all->condNodeChildren) conditionParts(child.get(), parts);
		if (CKComparator* is = node->dyncast<CKComparator>())
			for (CKComparedData* data : { is->leftCmpData.get(), is->rightCmpData.get() })
				if (data) parts.push_back(data);
	}

	struct UseFinder : EventClearer {
		const std::set<CKObject*>& parts;
		bool found = false;
		UseFinder(const std::set<CKObject*>& parts) : parts(parts) {}
		void reflect(EventNode&, const char*, CKObject*) override {}
		void reflectAnyRef(kanyobjref& ref, int, const char* name) override
		{
			for (const char* chain : { "next", "x2nextLife", "childHook", "nextGroup", "childGroup" })
				if (name && !strcmp(name, chain)) return;
			if (ref.get() && parts.count(ref.get())) found = true;
		}
	};

	template <class T> bool commandFor(const CKTrigger::Action& act, const T& parts)
	{
		if (act.target.bound && act.target.get() && parts.count(act.target.get())) return true;
		auto* value = std::get_if<3>(&act.value);
		return value && value->bound && value->get() && parts.count(value->get());
	}

	// Deletes objects that only refer to each other
	int destroy(KEnvironment& kenv, const std::vector<CKObject*>& parts)
	{
		const std::set<CKObject*> all(parts.begin(), parts.end());
		auto clearNames = [&](KEnvironment::ObjNameList& names) {
			for (auto& [object, info] : names.dict) {
				if (info.user && (all.count(object) || all.count(info.user.get()))) info.user = nullptr;
				if (info.user2 && (all.count(object) || all.count(info.user2.get()))) info.user2 = nullptr;
			}
		};
		clearNames(kenv.levelObjNames);
		for (auto& names : kenv.sectorObjNames) clearNames(names);
		// An empty object of the same type written over it lets go of everything
		for (CKObject* object : all) {
			if (!kenv.factories.count(object->getClassFullID())) continue;	// unknown types hold on to nothing
			std::unique_ptr<CKObject> blank(kenv.constructObject(object->getClassFullID()));
			kenv.factories.at(object->getClassFullID()).copy(blank.get(), object);
		}
		int left = 0;
		std::set<uint32_t> types;
		for (CKObject* object : all) types.insert(object->getClassFullID());
		for (CKObject* object : all) {
			if (object->getRefCount() == 0) kenv.removeObject(object);
			else ++left;
		}
		// In the levels of the game, types without objects are always switched off
		for (uint32_t type : types) {
			auto& list = kenv.levelObjects.getClassType(type);
			if (list.objects.empty() && list.globUuids.empty() && !list.globByte
				&& std::all_of(kenv.sectorObjects.begin(), kenv.sectorObjects.end(), [&](const KObjectList& sector) { return sector.getClassType(type).objects.empty(); }))
				list.instantiation = KInstantiation::Globally;
		}
		return left;
	}

	int removeRule(KEnvironment& kenv, CKTrigger* rule)
	{
		std::vector<CKObject*> parts = { rule };
		conditionParts(rule->condition.get(), parts);
		const std::set<CKObject*> all(parts.begin(), parts.end());
		for (int category : { 2, 4, 12 })
			for (auto& type : kenv.levelObjects.categories[category].type)
				for (CKObject* object : type.objects)
					for (auto& [slot, node] : eventNodes(kenv, object))
						std::erase_if(node->enx2.datas, [&](auto& ref) { return ref.get() && all.count(ref.get()); });
		for (CKObject* object : kenv.levelObjects.getClassType<CKTriggerDomain>().objects)
			std::erase_if(object->cast<CKTriggerDomain>()->triggers, [&](auto& ref) { return ref.get() == rule; });
		for (CKObject* object : kenv.levelObjects.getClassType<CKTrigger>().objects)
			if (object != rule) std::erase_if(object->cast<CKTrigger>()->actions, [&](auto& act) { return commandFor(act, all); });
		return destroy(kenv, parts);
	}

	// The group of the new blocks goes with the last block
	int removeEmptyGroup(KEnvironment& kenv, CKGrpArPushStack* group)
	{
		if (group->childHook || !isAdded(kenv, group)) return 0;
		std::vector<CKObject*> parts = { group, group->bundle.get() };
		for (CAnimationDictionary* list : animsOf(group)) parts.push_back(list);
		soundParts(boundTo(group->stackSounds), parts);
		for (auto& ref : group->stackEffects) {
			nodeParts(ref.get(), parts);
			takeOut(ref.get());
		}
		for (CKObject* object : kenv.levelObjects.getClassType<CKBundle>().objects)
			if (CKBundle* bundle = object->cast<CKBundle>(); bundle->next.get() == group->bundle.get()) bundle->next = group->bundle->next.get();
		if (group->parentGroup) group->parentGroup->removeGroup(group);
		return destroy(kenv, parts);
	}

	// The shared part goes with the last locked gate
	int removeUnusedGates(KEnvironment& kenv)
	{
		CKArFightDoorCpnt* cpnt = kenv.levelObjects.getFirst<CKArFightDoorCpnt>();
		if (!cpnt || !isAdded(kenv, cpnt) || !kenv.levelObjects.getClassType<CKHkArFightDoor>().objects.empty()) return 0;
		std::vector<CKObject*> parts = { cpnt, cpnt->gateShake.get() };
		for (auto& effect : cpnt->gateEffects) {
			nodeParts(effect.get(), parts);
			takeOut(effect.get());
		}
		if (CKGrpArMeca* group = kenv.levelObjects.getFirst<CKGrpArMeca>()) std::erase_if(group->mecaCpnts, [&](auto& ref) { return ref.get() == cpnt; });
		return destroy(kenv, parts);
	}

	// The shared part goes with the last light thing
	int removeUnusedLights(KEnvironment& kenv)
	{
		CKArLightCpnt* cpnt = kenv.levelObjects.getFirst<CKArLightCpnt>();
		if (!cpnt || !isAdded(kenv, cpnt)) return 0;
		for (int type : { 3, 4, 5, 8 })
			if (!kenv.levelObjects.getClassType(2, type).objects.empty()) return 0;
		std::vector<CKObject*> parts = { cpnt };
		auto add = [&](CKSceneNode* node) {
			nodeParts(node, parts);
			takeOut(node);
		};
		for (auto& fog : cpnt->lightFogs) add(fog.get());
		add(cpnt->lightGlow.get());
		if (CKGrpArMeca* group = kenv.levelObjects.getFirst<CKGrpArMeca>()) std::erase_if(group->mecaCpnts, [&](auto& ref) { return ref.get() == cpnt; });
		return destroy(kenv, parts);
	}

	CGround* testFloor(KEnvironment& kenv, const Vector3*& hole)
	{
		// 9 x 9 points and the four corners of the hole, 8 triangles around it
		for (CKObject* object : kenv.sectorObjects.at(arthuritis::firstOwnSector(kenv) - 1).getClassType<CGround>().objects) {
			CGround* ground = object->cast<CGround>();
			if (shortOriginal(kenv, ground) == "Ground statique test" && ground->vertices.size() == 85 && ground->triangles.size() == 134) {
				hole = &ground->vertices[81];
				return ground;
			}
		}
		return nullptr;
	}
}

// ---- Fights. See facts/how-to-add-a-fight.md ----

namespace {
	const char* const FIGHT_PATTERN = "S03_ZC_pont_tiroir";	// level 2: two small enemies, no cage, no gate
	const int FIGHT_SETTINGS = 0;	// of the pool. This one has a sword, 5 and 6 need arrows
	const int FIGHT_SOLDIERS = 2;

	CKGrpFightZone* fightPattern(KEnvironment& src)
	{
		for (CKObject* object : src.levelObjects.getClassType<CKGrpFightZone>().objects)
			if (shortOriginal(src, object) == FIGHT_PATTERN) return object->cast<CKGrpFightZone>();
		return nullptr;
	}

	const char *const SMALL_ENEMIES = "new_enemies_", *const BRUTES = "new_brutes_", *const FLYING = "new_flying_";
	const size_t ABILITIES = 59;	// place of the number in settings2 of an enemy
	const uint8_t CARRY = 4;		// carries heroes to the cage
	const uint8_t SHOOT = 0x40;		// an archer
	const int ARCHER_SETTINGS[] = { 5, 6 };	// of the small enemies in level 2: shoots every 8.5 or every 4 seconds
	const float ARCHER_RESPAWN = 4.0f;
	const uint8_t FROM_ABOVE = 2 << 3;
	const char *const ARCHERS = "new_archers_", *const ARROW = "new_arrow_";
	const int SMALL = 0, BRUTE = 1;	// the pools of a new fight, the second one is not always there
	const int BRUTE_SEQUENCE = 1;	// of moreLinks. 0 is the one for flying enemies
	const int FLYING_SEQUENCE = 0;
	const char* const SEQUENCE_NAMES[] = { "new_flying_sequence_", "new_brute_sequence_" };	// by their place in moreLinks
	const char *const FLYING_READY = "new_flying_ready_", *const FLYING_EYE = "new_flying_eye_";
	const int CAGE = 0, GATE = 1, MAIN_SQUAD = 2;	// links of a fight
	const uint8_t KEY_CARRIER = 4;	// flag of a place where an enemy appears
	const uint16_t NO_LIMIT = 0xFFFF;

	CKGrpPoolSquad* addedSoldiers(KEnvironment& kenv, const char* kind = SMALL_ENEMIES)
	{
		for (CKObject* object : kenv.levelObjects.getClassType<CKGrpPoolSquad>().objects)
			if (std::string_view(kenv.getObjectName(object)).starts_with(kind)) return object->cast<CKGrpPoolSquad>();
		return nullptr;
	}

	// The brute that the level has from the start, and the number of the only sector it has a body for
	CKHkArSoldier* originalBrute(KEnvironment& kenv, CKGrpPoolSquad*& pool, int& sector)
	{
		for (CKObject* object : kenv.levelObjects.getClassType<CKGrpPoolSquad>().objects) {
			pool = object->cast<CKGrpPoolSquad>();
			CKHkArSoldier* brute = !isAdded(kenv, pool) && pool->childHook ? pool->childHook->dyncast<CKHkArSoldier>() : nullptr;
			if (!brute || brute->kind != 2 || pool->components.empty() || !pool->components[0]->isSubclassOf<CKArEnemyCpnt>()) continue;
			for (sector = 1; sector < (int)brute->looks.size(); ++sector)
				if (brute->looks[sector].get()) return brute;
		}
		return nullptr;
	}

	CKHkArSoldier* anySoldier(KEnvironment& kenv)
	{
		auto& all = kenv.levelObjects.getClassType<CKHkArSoldier>().objects;
		return all.empty() ? nullptr : all[0]->cast<CKHkArSoldier>();
	}

	// Models in the common part of the level need their textures there too
	void commonTextures(Copier& copier, const BytesFile& file)
	{
		auto &from = copier.src.levelObjects.getFirst<CTextureDictionary>()->piDict, &here = copier.kenv.levelObjects.getFirst<CTextureDictionary>()->piDict;
		for (auto& texture : from.textures) {
			const std::string& name = texture.texture.name;
			if (name.empty() || here.findTexture(name) != (size_t)-1) continue;
			if (std::search(file.bytes.begin(), file.bytes.end(), name.c_str(), name.c_str() + name.size() + 1) != file.bytes.end())
				here.textures.push_back(texture);
		}
	}

	void commonTextures(Copier& copier, CNode* node)
	{
		for (CKAnyGeometry* geo = node->geometry.get(); geo; geo = geo->nextGeo.get()) {
			if (!lender(geo)->clump) continue;
			BytesFile file;
			lender(geo)->clump->serialize(&file);
			commonTextures(copier, file);
		}
	}

	size_t numberOfClone(CCloneManager* clones, CKObject* node)
	{
		size_t index = 0;
		while (index < clones->_clones.size() && (CKObject*)clones->_clones[index].get() != node) ++index;
		return index;
	}

	// The level has one model for all bodies or arrows of a kind, and a list of who uses it
	bool joinClones(Copier& copier, CSGBranch* original, CSGBranch* copy)
	{
		CCloneManager *from = copier.src.levelObjects.getFirst<CCloneManager>(), *here = copier.kenv.levelObjects.getFirst<CCloneManager>();
		const size_t index = numberOfClone(from, original);
		if (index == from->_clones.size()) return false;
		RwTeam::Dong entry = from->_team.dongs[index];
		auto bytes = [](RwTeamDictionary::Bing& model) {
			BytesFile file;
			model._clump.serialize(&file);
			return file;
		};
		auto& models = here->_teamDict._bings;
		for (uint32_t& number : entry.bongs) {
			auto& model = from->_teamDict._bings.at(number);
			const BytesFile wanted = bytes(model);
			size_t same = 0;
			while (same < models.size() && bytes(models[same]).bytes != wanted.bytes) ++same;
			if (same == models.size()) {
				models.push_back(model);
				commonTextures(copier, wanted);
			}
			number = (uint32_t)same;
		}
		here->_clones.emplace_back(copy);
		here->_team.dongs.push_back(std::move(entry));
		here->flinfos.push_back(from->flinfos[index]);
		here->_numClones = (uint32_t)here->_clones.size();
		return true;
	}

	void leaveClones(KEnvironment& kenv, const std::set<CKObject*>& bodies)
	{
		CCloneManager* clones = kenv.levelObjects.getFirst<CCloneManager>();
		std::set<uint32_t> models;
		for (size_t i = clones->_clones.size(); i-- > 0;) {
			if (!bodies.count(clones->_clones[i].get())) continue;
			models.insert(clones->_team.dongs[i].bongs.begin(), clones->_team.dongs[i].bongs.end());
			clones->_clones.erase(clones->_clones.begin() + i);
			clones->_team.dongs.erase(clones->_team.dongs.begin() + i);
			clones->flinfos.erase(clones->flinfos.begin() + i);
		}
		clones->_numClones = (uint32_t)clones->_clones.size();
		// A model that nobody uses any more. New ones are at the end, so no other number changes
		auto used = [&](uint32_t number) { return std::any_of(clones->_team.dongs.begin(), clones->_team.dongs.end(), [&](auto& entry) { return std::count(entry.bongs.begin(), entry.bongs.end(), number) != 0; }); };
		for (auto it = models.rbegin(); it != models.rend(); ++it)
			if (!used(*it) && *it + 1 == clones->_teamDict._bings.size()) clones->_teamDict._bings.pop_back();
	}

	CAnimatedClone* copyBody(Copier& copier, CAnimatedClone* original, CSGBranch* root)
	{
		CCloneManager* from = copier.src.levelObjects.getFirst<CCloneManager>();
		if (numberOfClone(from, original) == from->_clones.size()) return nullptr;
		CAnimatedClone* copy = copier.clone(original, -1);
		copier.nodes[original] = copy;
		copy->parent = root;
		copy->child = nullptr;
		copy->next = root->child;
		root->child = copy;
		joinClones(copier, original, copy);
		const int to = copier.to;
		copier.to = -1;
		CKObject* old = original->ogBlender.get();
		if (old) copy->ogBlender = copier.players[old] = copier.player(old, copy, nullptr);
		copier.to = to;
		return copy;
	}

	GameOG::CKEnemySectorCpnt* copyLook(Copier& copier, GameOG::CKEnemySectorCpnt* original, CKGrpArEnemy* group)
	{
		CSGBranch *common = group->branches.at(0).get(), *root = group->branches.at(copier.to + 1).get();
		CAnimatedClone* oldBody = original->ckescSceneNodes[0].get()->dyncast<CAnimatedClone>();
		CAnimatedClone* body = oldBody ? copyBody(copier, oldBody, common) : nullptr;
		if (oldBody && !body) return nullptr;
		auto* look = copier.clone(original, -1);
		auto under = [&](CKSceneNode* old) {
			CSGBranch* copy = copier.node(old, root);
			copy->next = root->child;
			root->child = copy;
			return copy;
		};
		if (body) look->ckescSceneNodes[0] = body;
		else {	// the brute has its own body, not a clone. All its parts share one player
			CAnimatedNode* old = original->ckescSceneNodes[0].get()->cast<CAnimatedNode>();
			CAnimatedNode* own = under(old)->cast<CAnimatedNode>();
			look->ckescSceneNodes[0] = own;
			copier.players[old->ogBlender.get()] = own->ogBlender.get();
		}
		for (size_t i = 1; i < look->ckescSceneNodes.size(); ++i)
			if (CKSceneNode* old = original->ckescSceneNodes[i].get()) look->ckescSceneNodes[i] = under(old);
		for (size_t i = 0; i < look->ckescUnk5.size(); ++i)
			if (CNode* old = original->ckescUnk5[i].get()) look->ckescUnk5[i] = under(old)->cast<CNode>();
		for (size_t i = 0; i < look->ckescBlenderControllers.size(); ++i)
			if (CKObject* old = original->ckescBlenderControllers[i].get()) look->ckescBlenderControllers[i] = copier.players.at(old);
		for (size_t i = 0; i < look->ckescUnk13.size(); ++i)
			if (CSGHotSpot* old = original->ckescUnk13[i].get()) look->ckescUnk13[i] = copier.spot(old);
		for (size_t i = 0; i < look->ckescAnimDicts.size(); ++i)
			if (CAnimationDictionary* old = original->ckescAnimDicts[i].get()) look->ckescAnimDicts[i] = copier.animations(old);
		for (size_t i = 0; i < look->ckescUnused2.size(); ++i)
			if (CKObject* old = original->ckescUnused2[i].get()) look->ckescUnused2[i] = copier.animations(old->cast<CAnimationDictionary>());
		if (CKSoundDictionaryID* old = original->ckescSoundDict.get()) look->ckescSoundDict = copier.sounds(old);
		return look;
	}

	CKObject* effectNamed(KEnvironment& kenv, const std::string& name)
	{
		for (CKObject* object : kenv.levelObjects.getClassType<CKHkArSoldier>().objects)
			for (auto& effect : object->cast<CKHkArSoldier>()->effects)
				if (effect && shortOriginal(kenv, effect.get()) == name) return effect.get();
		return nullptr;
	}

	std::vector<CKObject*> addedFlyingEffects(KEnvironment& kenv, const char* kind)
	{
		std::vector<CKObject*> found;
		for (CKObject* object : kenv.levelObjects.getClassType<CParticlesNodeFx>().objects)
			if (std::string_view(kenv.getObjectName(object)).starts_with(kind)) found.push_back(object);
		return found;
	}

	// Ready: only flying seides have it, one for all. It shows that their button sequence can begin
	CKObject* flyingEffect(Copier& copier, CKObject* original, const char* kind)
	{
		const auto here = addedFlyingEffects(copier.kenv, kind);
		if (kind == FLYING_READY && !here.empty()) return here[0];
		CKSceneNode* node = original->dyncast<CKSceneNode>();
		if (!node || !simpleEffect(node)) return nullptr;
		CKSceneNode* copy = copier.effect(node->cast<CNode>());
		if (!copy) return nullptr;
		for (CKAnyGeometry *from = node->cast<CNode>()->geometry.get(), *to = copy->cast<CNode>()->geometry.get(); from && to; from = from->nextGeo.get(), to = to->nextGeo.get()) to->clump = lender(from)->clump;
		commonTextures(copier, node->cast<CNode>());
		giveName(copier.kenv, copy, freeName<CParticlesNodeFx>(copier.kenv, kind));
		return copy;
	}

	int removeUnusedFlyingEffects(KEnvironment& kenv)
	{
		std::set<CKObject*> used;
		for (CKObject* object : kenv.levelObjects.getClassType<CKHkArSoldier>().objects)
			for (auto& effect : object->cast<CKHkArSoldier>()->effects) used.insert(effect.get());
		std::vector<CKObject*> parts;
		for (const char* kind : { FLYING_READY, FLYING_EYE })
			for (CKObject* effect : addedFlyingEffects(kenv, kind))
				if (!used.count(effect)) {
					nodeParts(effect->cast<CKSceneNode>(), parts);
					takeOut(effect->cast<CKSceneNode>());
				}
		return parts.empty() ? 0 : destroy(kenv, parts);
	}

	CKHkArSoldier* copySoldier(Copier& copier, CKHkArSoldier* original, CKGrpArEnemy* group, CKHkArSoldier* like, const Vector3& place)
	{
		const int number = original->looks.at(copier.from + 1).get() ? copier.from + 1 : 0;
		if (!number) return nullptr;
		CSGBranch* node = copier.box(original->node->cast<CSGBranch>());
		if (!node) return nullptr;
		node->child = nullptr;
		copier.nodes[original->node.get()] = node;
		auto* look = copyLook(copier, original->looks[number].get(), group);
		if (!look) return nullptr;
		CKHkArSoldier* soldier = copier.clone(original, -1, false);
		EventClearer clearer;
		soldier->virtualReflectMembers(clearer, &copier.kenv);
		giveName(copier.kenv, soldier, freeName<CKHkArSoldier>(copier.kenv, "new_enemy_"));
		soldier->node = node;
		soldier->next = nullptr;
		soldier->x2nextLife = nullptr;
		soldier->life = nullptr;
		soldier->position = soldier->homePosition = place;
		soldier->looks.assign(group->branches.size(), {});
		soldier->looks[copier.to + 1] = look;
		// All enemies of a level use the same effects
		if (copier.foreign)
			for (size_t i = 0; i < soldier->effects.size(); ++i) {
				CKObject *old = original->effects[i].get(), *same = nullptr;
				if (old && original->kind == 1) {
					// Its own eyes: they show when the button sequence can begin
					const std::string name = shortOriginal(copier.src, old);
					const bool eye = name.find("_Eye_") != std::string::npos;
					if (!eye) same = effectNamed(copier.kenv, name);
					if (!same) same = flyingEffect(copier, old, eye ? FLYING_EYE : FLYING_READY);
				}
				if (!same && i < like->effects.size()) same = like->effects[i].get();
				soldier->effects[i] = same;
			}
		CTrailNodeFx* oldTrail = original->trail->cast<CTrailNodeFx>();
		CTrailNodeFx* trail = copier.effect(oldTrail)->cast<CTrailNodeFx>();
		commonTextures(copier, oldTrail);
		soldier->trail = trail;
		for (auto& part : trail->parts)
			for (auto* spot : { &part.branch1, &part.branch2 })	// the game says later where they are
				if (spot->get()) *spot = copier.clone(spot->get()->cast<CSGHotSpot>(), -1);
		soldier->shadow = copier.shared(original->shadow.get());
		// The life gauge hangs nowhere
		CNode* oldGauge = original->gauge->cast<CNode>();
		CNode* gauge = copier.clone(oldGauge, -1);
		gauge->geometry = nullptr;
		CKAnyGeometry* last = nullptr;
		for (CKAnyGeometry* geo = oldGauge->geometry.get(); geo; geo = geo->nextGeo.get()) {
			CKAnyGeometry* copy = copier.clone(geo, -1);
			CMaterial* material = copier.clone(geo->material.get(), -1);
			material->geometry = copy;
			copy->material = material;
			copy->nextGeo = nullptr;
			copy->lightSet = static_cast<CLightSet*>(copier.lights(geo->lightSet.get()));
			copy->clump = lender(geo)->clump;
			copy->duplicateGeo = nullptr;
			(last ? last->nextGeo : gauge->geometry) = copy;
			last = copy;
		}
		commonTextures(copier, oldGauge);
		soldier->gauge = gauge;
		std::map<CKObject*, CKBoundingShape*> shapes;
		for (size_t i = 0; i < soldier->shapes.size(); ++i) {
			CKBoundingShape* old = original->shapes[i]->cast<CKBoundingShape>();
			CKBoundingShape* shape = copier.clone(old, -1);
			if (shape->object.get() == original) shape->object = soldier;
			shapes[old] = shape;
			soldier->shapes[i] = shape;
		}
		copyCollisions(copier, original, soldier, shapes);
		return soldier;
	}

	CKBundle* copyBundle(Copier& copier, CKGroup* original, CKGroup* group, CKGroup* like);

	CKArEnemyCpnt* copyFightSettings(Copier& copier, CKArEnemyCpnt* original, CKArEnemyCpnt* like)
	{
		CKArEnemyCpnt* copy = copier.clone(original, -1);
		auto take = [&](kobjref<CKObject>& ref, bool empty = false) {
			if (!ref) return;
			ref = copier.shared(ref.get());
			if (CKUnknown* raw = dynamic_cast<CKUnknown*>(ref.get()); raw && empty) std::fill(raw->mem.begin(), raw->mem.end(), 0xFF);
			if (GameOG::CKArProjectileLink* link = empty ? ref->dyncast<GameOG::CKArProjectileLink>() : nullptr) link->projectile = nullptr;
		};
		take(copy->link1);
		for (auto& ref : copy->sets) take(ref);
		take(copy->link2, true);
		for (size_t i = 0; i < copy->links3.size(); ++i) {
			take(copy->links3[i]);
			CKUnknown *raw = dynamic_cast<CKUnknown*>(copy->links3[i].get()), *here = like ? dynamic_cast<CKUnknown*>(like->links3[i].get()) : nullptr;
			if (!raw) continue;
			// Explosion settings end their first part with links to sounds and to an effect. The sounds are the ones this level has
			std::fill(raw->mem.begin() + 21, raw->mem.begin() + 29, 0xFF);
			if (here) std::copy_n(here->mem.begin() + 21, 4, raw->mem.begin() + 21);
		}
		take(copy->link4);
		take(copy->link5);
		for (auto& ref : copy->shakes) take(ref, true);
		for (auto& ref : copy->links6) take(ref);
		return copy;
	}

	// One brute, made from the one that the level has
	CKGrpPoolSquad* bruteForFights(EditorInterface& ui)
	{
		auto& kenv = ui.kenv;
		if (CKGrpPoolSquad* pool = addedSoldiers(kenv, BRUTES)) return pool;
		CKGrpPoolSquad* original;
		int sector;
		CKHkArSoldier* old = originalBrute(kenv, original, sector);
		CKGrpArEnemy* group = kenv.levelObjects.getFirst<CKGrpArEnemy>();
		const int to = sectorForFights(kenv) - 1;
		if (!old || !group || to < 0) return nullptr;
		Copier copier{ ui, kenv, kenv, sector - 1, to };
		CKHkArSoldier* brute = copySoldier(copier, old, group, old, old->homePosition);
		if (!brute) return nullptr;
		CKGrpPoolSquad* pool = copier.clone(original, -1, false);
		giveName(kenv, pool, std::string(BRUTES) + "01");
		pool->childHook = nullptr;
		pool->childGroup = nullptr;
		// The settings use the same parts as the original ones
		CKArEnemyCpnt* settings = copier.clone(original->components[0]->cast<CKArEnemyCpnt>(), -1);
		settings->settings2[ABILITIES] &= ~CARRY;
		pool->components.clear();
		pool->components.emplace_back(settings);
		((CKGroup*)group->poolGroup.get())->addGroup(pool);
		copyBundle(copier, original, pool, original);
		pool->addHook(brute);
		return pool;
	}

	CKBundle* copyBundle(Copier& copier, CKGroup* original, CKGroup* group, CKGroup* like)
	{
		CKBundle* bundle = copier.clone(original->bundle.get(), -1);
		bundle->x2Group = group;
		bundle->activeHook = nullptr;
		bundle->inactiveHook = nullptr;
		bundle->next = like->bundle->next.get();
		like->bundle->next = bundle;
		group->bundle = bundle;
		return bundle;
	}

	int countSoldiers(CKGrpPoolSquad* pool)
	{
		int count = 0;
		for (CKHook* hook = pool->childHook.get(); hook; hook = hook->next.get()) ++count;
		return count;
	}

	bool growSoldiers(Copier& copier, CKGrpPoolSquad* original, CKGrpPoolSquad* pool, CKHkArSoldier* like, int wanted, const Vector3& place)
	{
		const int bodies = countSoldiers(original);
		CKGrpArEnemy* group = copier.kenv.levelObjects.getFirst<CKGrpArEnemy>();
		int count = countSoldiers(pool), number = 0;
		if (!bodies) return false;
		// If there are not enough, the first ones are used again
		for (CKHook* old = original->childHook.get(); count < wanted; old = old->next ? old->next.get() : original->childHook.get()) {
			if (number++ < count) continue;
			copier.players.clear();
			CKHkArSoldier* soldier = copySoldier(copier, old->cast<CKHkArSoldier>(), group, like, place);
			if (!soldier) return false;
			pool->addHook(soldier);
			++count;
		}
		return count >= wanted;
	}

	CKGrpPoolSquad* soldiersForFights(Copier& copier, CKGrpPoolSquad* original, CKGrpArEnemy* group, const Vector3& place, const char* kind = SMALL_ENEMIES, int count = FIGHT_SOLDIERS)
	{
		auto& kenv = copier.kenv;
		if (CKGrpPoolSquad* pool = addedSoldiers(kenv, kind)) return pool;
		CKHkArSoldier* like = anySoldier(kenv);
		auto& pools = kenv.levelObjects.getClassType<CKGrpPoolSquad>().objects;
		CKGrpPoolSquad* likePool = pools.empty() ? nullptr : pools[0]->cast<CKGrpPoolSquad>();
		if (!like || !likePool || likePool->components.empty()) return nullptr;
		CKGrpPoolSquad* pool = copier.clone(original, -1, false);
		giveName(kenv, pool, std::string(kind) + "01");
		pool->childHook = nullptr;
		pool->childGroup = nullptr;
		pool->components.clear();
		pool->components.emplace_back(copyFightSettings(copier, original->components.at(FIGHT_SETTINGS)->cast<CKArEnemyCpnt>(), likePool->components[0]->dyncast<CKArEnemyCpnt>()));
		pool->components[0]->cast<CKArEnemyCpnt>()->settings2[ABILITIES] &= ~CARRY;	// see fitCarrying
		((CKGroup*)group->poolGroup.get())->addGroup(pool);
		copyBundle(copier, original, pool, likePool);
		return growSoldiers(copier, original, pool, like, count, place) ? pool : nullptr;
	}

	std::vector<CKObject*> fightParts(KEnvironment& kenv, CKGrpFightZone* zone)
	{
		std::vector<CKObject*> parts = { zone, zone->bundle.get() };
		for (CKGroup* child = zone->childGroup.get(); child; child = child->nextGroup.get()) {
			parts.push_back(child);
			parts.push_back(child->bundle.get());
			if (CKGrpSquadX2* squad = child->dyncast<CKGrpSquadX2>())
				for (auto& phase : squad->phases)
					if (CKChoreography* moves = phase.choreography.get(); moves && std::find(parts.begin(), parts.end(), moves) == parts.end()) {
						parts.push_back(moves);
						for (auto& key : moves->keys) parts.push_back(key.get());
					}
		}
		for (auto& fight : kenv.levelObjects.getFirst<CKGrpArEnemy>()->fights)
			if (fight.zone.get() == zone)
				for (int i : { 2, 3 })
					if (fight.moreLinks[i]) parts.push_back(fight.moreLinks[i].get());
		return parts;
	}

	void dropBundle(KEnvironment& kenv, CKBundle* gone)
	{
		for (CKObject* object : kenv.levelObjects.getClassType<CKBundle>().objects)
			if (CKBundle* bundle = object->cast<CKBundle>(); bundle->next.get() == gone) bundle->next = gone->next.get();
	}

	void removeHook(CKGroup* group, CKHook* gone)
	{
		auto cut = [&](auto& first, auto next) {
			if (first.get() == gone) {
				first = ((*gone).*next).get();
				return;
			}
			for (CKHook* hook = first.get(); hook; hook = ((*hook).*next).get())
				if (((*hook).*next).get() == gone) {
					(*hook).*next = ((*gone).*next).get();
					return;
				}
		};
		cut(group->childHook, &CKHook::next);
		if (group->bundle) {
			cut(group->bundle->activeHook, &CKHook::x2nextLife);
			cut(group->bundle->inactiveHook, &CKHook::x2nextLife);
		}
		gone->next = nullptr;
		gone->x2nextLife = nullptr;
	}

	// The soldiers go with the last fight. Their recordings, animations and textures stay for the next one.
	// keep: so many of them stay, with their settings
	int removeSoldiers(KEnvironment& kenv, CKGrpPoolSquad* pool, int keep = 0)
	{
		std::vector<CKHook*> leaving;
		const int count = countSoldiers(pool);
		for (CKHook* hook = pool->childHook.get(); hook && (int)leaving.size() < count - keep; hook = hook->next.get()) leaving.push_back(hook);
		if (leaving.empty() && keep) return 0;
		std::vector<CKObject*> parts;
		if (!keep) parts = { pool, pool->bundle.get() };
		std::set<CKObject*> bodies;
		auto add = [&](CKObject* object) { if (object) parts.push_back(object); };
		auto addNode = [&](CKSceneNode* node) {
			if (!node) return;
			nodeParts(node, parts);
			takeOut(node);
		};
		// What the settings of other enemies use too
		std::set<CKObject*> shared;
		for (CKObject* object : kenv.levelObjects.getClassType<CKArEnemyCpnt>().objects) {
			if (std::any_of(pool->components.begin(), pool->components.end(), [&](auto& ref) { return (CKObject*)ref.get() == object; })) continue;
			CKArEnemyCpnt* settings = object->cast<CKArEnemyCpnt>();
			for (auto* one : { &settings->link1, &settings->link2, &settings->link4, &settings->link5 }) shared.insert(one->get());
			for (auto& other : settings->sets) shared.insert(other.get());
			for (auto& other : settings->links3) shared.insert(other.get());
			for (auto& other : settings->shakes) shared.insert(other.get());
			for (auto& other : settings->links6) shared.insert(other.get());
		}
		if (!keep) for (auto& ref : pool->components) {
			CKArEnemyCpnt* settings = ref->cast<CKArEnemyCpnt>();
			add(settings);
			for (auto* one : { &settings->link1, &settings->link2, &settings->link4, &settings->link5 }) add(one->get());
			for (auto& other : settings->sets) add(other.get());
			for (auto& other : settings->links3) add(other.get());
			for (auto& other : settings->shakes) add(other.get());
			for (auto& other : settings->links6) add(other.get());
		}
		std::erase_if(parts, [&](CKObject* object) { return shared.count(object) != 0; });
		for (CKHook* hook : leaving) {
			CKHkArSoldier* soldier = hook->cast<CKHkArSoldier>();
			if (keep) removeHook(pool, hook);
			add(soldier);
			for (auto& ref : soldier->shapes) add(ref.get());
			add(soldier->shadow.get());
			CTrailNodeFx* trail = soldier->trail->cast<CTrailNodeFx>();
			for (auto& part : trail->parts) {
				add(part.branch1.get());
				add(part.branch2.get());
			}
			for (auto& ref : soldier->looks) {
				auto* look = ref.get();
				if (!look) continue;
				add(look);
				bodies.insert(look->ckescSceneNodes[0].get());
				for (auto& node : look->ckescUnk5) addNode(node.get());
				for (auto& node : look->ckescSceneNodes) addNode(node.get());
				for (auto& blender : look->ckescBlenderControllers) if (blender.get()) playerParts(blender.get(), parts);
				for (auto& spot : look->ckescUnk13) add(spot.get());
				for (auto& list : look->ckescAnimDicts) add(list.get());
				for (auto& list : look->ckescUnused2) add(list.get());
				soundParts(look->ckescSoundDict.get(), parts);
			}
			addNode(trail);
			addNode(soldier->gauge->cast<CKSceneNode>());
			addNode(soldier->node.get());
		}
		std::sort(parts.begin(), parts.end());
		parts.erase(std::unique(parts.begin(), parts.end()), parts.end());
		leaveClones(kenv, bodies);
		removeCollisions(kenv, std::set<CKObject*>(parts.begin(), parts.end()));
		if (!keep) {
			dropBundle(kenv, pool->bundle.get());
			if (pool->parentGroup) pool->parentGroup->removeGroup(pool);
		}
		return destroy(kenv, parts);
	}

	CKHkArSequenceMgr* addedSequence(KEnvironment& kenv, int kind)
	{
		for (CKObject* object : kenv.levelObjects.getClassType<CKHkArSequenceMgr>().objects)
			if (std::string_view(kenv.getObjectName(object)).starts_with(SEQUENCE_NAMES[kind])) return object->cast<CKHkArSequenceMgr>();
		return nullptr;
	}

	int removeSequence(KEnvironment& kenv, int kind)
	{
		CKHkArSequenceMgr* sequence = addedSequence(kenv, kind);
		if (!sequence) return 0;
		std::vector<CKObject*> parts = { sequence, sequence->icon.get() };
		if (CKSceneNode* node = boundTo(sequence->node)) {
			nodeParts(node, parts);
			takeOut(node);
		}
		for (CAnimationDictionary* list : sequence->animLists()) parts.push_back(list);
		for (CKSoundDictionaryID* list : sequence->soundLists()) soundParts(list, parts);
		for (auto& spot : sequence->cameraSpots) if (spot) parts.push_back(spot.get());
		for (auto& effect : sequence->particles) if (effect) parts.push_back(effect.get());
		if (CKCamera* camera = sequence->camera ? sequence->camera->dyncast<CKCamera>() : nullptr) {
			parts.push_back(camera);
			if (camera->ogFogData) parts.push_back((CKObject*)camera->ogFogData.get());
		}
		std::erase(parts, nullptr);
		for (auto& fight : kenv.levelObjects.getFirst<CKGrpArEnemy>()->fights)
			if (fight.moreLinks[kind].get() == sequence) fight.moreLinks[kind] = nullptr;
		if (CKGroup* group = groupOf(sequence, kenv.levelObjects.getFirst<CKGroupRoot>())) removeHook(group, sequence);
		return destroy(kenv, parts);
	}

	// Without it a brute or flying seide with yellow eyes can only be hit: no button above its head. One of each kind for all new fights
	CKHkArSequenceMgr* sequenceForFights(EditorInterface& ui, KEnvironment& src, int kind)
	{
		auto& kenv = ui.kenv;
		if (CKHkArSequenceMgr* here = addedSequence(kenv, kind)) return here;
		CKHkArSequenceMgr *original = nullptr, *here = nullptr;
		for (auto& fight : src.levelObjects.getFirst<CKGrpArEnemy>()->fights)
			if (!original && fight.moreLinks[kind]) original = fight.moreLinks[kind]->dyncast<CKHkArSequenceMgr>();
		for (auto& fight : kenv.levelObjects.getFirst<CKGrpArEnemy>()->fights)
			for (int i : { FLYING_SEQUENCE, BRUTE_SEQUENCE })
				if (!here && fight.moreLinks[i]) here = fight.moreLinks[i]->dyncast<CKHkArSequenceMgr>();
		const int to = sectorForFights(kenv) - 1;
		const bool foreign = &src != &kenv;
		CKGroup* group = original ? groupOf(original, src.levelObjects.getFirst<CKGroupRoot>()) : nullptr;
		if (group && foreign) {
			CKGroup* own = here ? groupOf(here, kenv.levelObjects.getFirst<CKGroupRoot>()) : nullptr;
			group = own ? own : groupLike(group, kenv.levelObjects.getFirst<CKGroupRoot>());
		}
		CKSceneNode* oldNode = original ? boundTo(original->node) : nullptr;
		if (!group || !oldNode || to < 0 || std::any_of(original->phases.begin(), original->phases.end(), [](auto& phase) { return boundTo(phase.node) != nullptr; })) return nullptr;
		Copier copier{ ui, kenv, src, (int)original->x2Sector - 1, to };
		CKSceneNode* node = copier.loose(oldNode, kenv.sectorObjects[to].getFirst<CSGSectorRoot>());
		CKHkArSequenceMgr* sequence = copier.clone(original, -1, false);
		EventClearer clearer;
		sequence->virtualReflectMembers(clearer, &kenv);
		giveName(kenv, sequence, std::string(SEQUENCE_NAMES[kind]) + "01");
		sequence->x2Sector = to + 1;
		sequence->node = node;
		sequence->life = nullptr;
		sequence->next = nullptr;
		sequence->x2nextLife = nullptr;
		std::map<CKObject*, CAnimationDictionary*> anims;
		std::map<CKObject*, CKSoundDictionaryID*> sounds;
		for (CAnimationDictionary* list : original->animLists()) anims[list] = copier.animations(list);
		for (CKSoundDictionaryID* list : original->soundLists()) sounds[list] = copier.sounds(list);
		for (auto& step : sequence->sequences) {
			for (auto& anim : step.anims) if (boundTo(anim.list)) anim.list = anims.at(boundTo(anim.list));
			for (auto& anim : step.moreAnims) if (boundTo(anim.list)) anim.list = anims.at(boundTo(anim.list));
			for (auto& sound : step.sounds) if (boundTo(sound.list)) sound.list = sounds.at(boundTo(sound.list));
		}
		if (boundTo(sequence->sounds)) sequence->sounds = sounds.at(boundTo(sequence->sounds));
		for (auto& spot : sequence->cameraSpots) if (spot) spot = copier.spot(spot.get());
		if (CKCamera* old = original->camera ? original->camera->dyncast<CKCamera>() : nullptr) {
			CKCamera* camera = copier.clone(old, -1);
			if (camera->ogFogData) camera->ogFogData = (CKCameraFogDatas*)copier.shared((CKObject*)old->ogFogData.get());
			sequence->camera = camera;
		}
		if (sequence->icon) sequence->icon = copier.shared(sequence->icon.get());
		// Sparks have other numbers in every level. Both kinds use the same ones
		for (size_t i = 0; i < sequence->particles.size(); ++i)
			if (auto& effect = sequence->particles[i]) effect = !foreign ? copier.shared(effect.get()) : here && here->particles[i] ? Copier{ ui, kenv, kenv, to, to }.shared(here->particles[i].get()) : copier.noEffect(effect.get());
		group->addHook(sequence);
		return sequence;
	}

	// The largest fight decides. With a gate, one more brings the key
	int soldiersNeeded(KEnvironment& kenv)
	{
		int most = FIGHT_SOLDIERS;
		for (CKObject* object : kenv.levelObjects.getClassType<CKGrpFightZone>().objects)
			if (auto* zone = object->cast<CKGrpFightZone>(); isAdded(kenv, zone)) most = std::max(most, enemiesAtOnce(zone) + archersAtOnce(kenv, zone) + (gateOf(kenv, zone) ? 1 : 0));
		return most;
	}

	int flyingNeeded(KEnvironment& kenv)
	{
		int most = 1;
		for (CKObject* object : kenv.levelObjects.getClassType<CKGrpFightZone>().objects)
			if (auto* zone = object->cast<CKGrpFightZone>(); isAdded(kenv, zone)) most = std::max(most, flyingAtOnce(zone));
		return most;
	}

	bool isArcher(CKObject* settings)
	{
		CKArEnemyCpnt* enemy = settings ? settings->dyncast<CKArEnemyCpnt>() : nullptr;
		return enemy && (enemy->settings2[ABILITIES] & SHOOT) != 0;
	}

	GameOG::CKArProjectile* addedArrow(KEnvironment& kenv)
	{
		for (CKObject* object : kenv.levelObjects.getClassType<GameOG::CKArProjectile>().objects)
			if (std::string_view(kenv.getObjectName(object)).starts_with(ARROW)) return object->cast<GameOG::CKArProjectile>();
		return nullptr;
	}

	// The arrow and the settings of archers go with the last archers. Other fights count the settings, so their numbers follow
	int removeUnusedArchers(KEnvironment& kenv)
	{
		CKGrpPoolSquad* pool = addedSoldiers(kenv);
		auto& zones = kenv.levelObjects.getClassType<CKGrpFightZone>().objects;
		for (CKObject* object : zones)
			if (isAdded(kenv, object) && archerKind(object->cast<CKGrpFightZone>()) != -1) return 0;
		std::vector<CKObject*> parts;
		for (size_t i = pool ? pool->components.size() : 0; i-- > 0;) {
			if (!isArcher(pool->components[i].get())) continue;
			CKArEnemyCpnt* settings = pool->components[i]->cast<CKArEnemyCpnt>();
			parts.push_back(settings);
			parts.push_back(settings->link2.get());
			pool->components.erase(pool->components.begin() + i);
			for (CKObject* object : zones)
				for (auto& entry : object->cast<CKGrpFightZone>()->fightData.pools)
					if (entry.pool.get() == pool && entry.componentIndex > i) --entry.componentIndex;
		}
		if (GameOG::CKArProjectile* arrow = addedArrow(kenv)) {
			parts.push_back(arrow);
			std::vector<CKObject*> nodes = { arrow->trailEffect.get(), arrow->trail.get() };
			for (auto& ref : arrow->nodes) nodes.push_back(ref.get());
			leaveClones(kenv, std::set<CKObject*>(nodes.begin(), nodes.end()));
			if (CTrailNodeFx* trail = arrow->trail ? arrow->trail->dyncast<CTrailNodeFx>() : nullptr)
				for (auto& part : trail->parts) parts.insert(parts.end(), { part.branch1.get(), part.branch2.get() });
			for (CKObject* object : nodes)
				if (CKSceneNode* node = object ? object->dyncast<CKSceneNode>() : nullptr) {
					nodeParts(node, parts);
					takeOut(node);
				}
			if (arrow->sounds) soundParts(arrow->sounds.get(), parts);
			std::erase_if(kenv.levelObjects.getFirst<CKSrvProjectiles>()->projectiles, [&](auto& ref) { return (CKObject*)ref.get() == arrow; });
		}
		std::sort(parts.begin(), parts.end());
		parts.erase(std::unique(parts.begin(), parts.end()), parts.end());
		std::erase(parts, nullptr);
		return parts.empty() ? 0 : destroy(kenv, parts);
	}

	int removeUnusedSoldiers(KEnvironment& kenv)
	{
		int left = removeUnusedArchers(kenv);
		for (const char* kind : { SMALL_ENEMIES, BRUTES, FLYING }) {
			CKGrpPoolSquad* pool = addedSoldiers(kenv, kind);
			bool used = false;
			for (CKObject* object : kenv.levelObjects.getClassType<CKGrpFightZone>().objects)
				for (auto& entry : object->cast<CKGrpFightZone>()->fightData.pools) used |= entry.pool.get() == pool;
			if (pool) left += removeSoldiers(kenv, pool, !used ? 0 : kind == BRUTES ? 1 : kind == FLYING ? flyingNeeded(kenv) : soldiersNeeded(kenv));
			if (kind == BRUTES && !used) left += removeSequence(kenv, BRUTE_SEQUENCE);
			if (kind == FLYING && !used) left += removeSequence(kenv, FLYING_SEQUENCE);
		}
		left += removeUnusedFlyingEffects(kenv);
		return left;
	}

	int removeFight(KEnvironment& kenv, CKGrpFightZone* zone)
	{
		const std::vector<CKObject*> parts = fightParts(kenv, zone);
		for (CKObject* part : parts)
			if (CKBundle* bundle = part->dyncast<CKBundle>()) dropBundle(kenv, bundle);
		std::erase_if(kenv.levelObjects.getFirst<CKGrpArEnemy>()->fights, [&](auto& fight) { return fight.zone.get() == zone; });
		if (zone->parentGroup) zone->parentGroup->removeGroup(zone);
		int left = destroy(kenv, parts);
		return left + removeUnusedSoldiers(kenv);
	}
}

std::string arthuritis::whyNoFights(KEnvironment& kenv)
{
	const int sector = sectorForFights(kenv);
	CKGrpArEnemy* group = kenv.levelObjects.getFirst<CKGrpArEnemy>();
	if (sector <= 0 || !group || !anySoldier(kenv) || !kenv.levelObjects.getFirst<CCloneManager>() || kenv.levelObjects.getClassType<CKGrpFightZone>().objects.empty()
		|| (int)group->branches.size() <= sector || (int)group->fightZoneGroups.size() <= sector || !group->branches[sector].get() || !group->fightZoneGroups[sector].get())
		return "Fights can only be added in a level that already has an enemy soldier.";
	if (fightPattern(kenv)) return "Not possible in level 2 yet.";
	return "";
}

CKGrpFightZone* arthuritis::addFight(EditorInterface& ui, const Vector3& place, KEnvironment& src, std::vector<CKObject*>* strangers)
{
	auto& kenv = ui.kenv;
	CKGrpFightZone* original = fightPattern(src);
	if (!original || !whyNoFights(kenv).empty()) return nullptr;
	CKGrpArEnemy *group = kenv.levelObjects.getFirst<CKGrpArEnemy>(), *oldGroup = src.levelObjects.getFirst<CKGrpArEnemy>();
	CKGrpSquadX2* oldSquad = original->childGroup->cast<CKGrpSquadX2>();
	const auto oldFight = std::find_if(oldGroup->fights.begin(), oldGroup->fights.end(), [&](auto& fight) { return fight.zone.get() == original; });
	CKGrpFightZone* like = kenv.levelObjects.getClassType<CKGrpFightZone>().objects[0]->cast<CKGrpFightZone>();
	if (oldFight == oldGroup->fights.end() || !like->childGroup) return nullptr;
	const int to = sectorAt(kenv, place) - 1;
	if (sectorOfFights(kenv) && sectorOfFights(kenv) != to + 1) return nullptr;	// the enemies are only there
	Copier copier{ ui, kenv, src, original->zoneSomething - 1, to };
	CKGrpPoolSquad* pool = soldiersForFights(copier, original->fightData.pools.at(0).pool.get(), group, place);
	if (!pool) return nullptr;

	EventClearer clearer;
	CKGrpFightZone* zone = copier.clone(original, -1, false);
	zone->virtualReflectMembers(clearer, &kenv);
	giveName(kenv, zone, freeName<CKGrpFightZone>(kenv, "new_fight_"));
	zone->childGroup = nullptr;
	zone->zoneSomething = to + 1;
	zone->zoneSize1 = Vector3(24.0f, 12.0f, 24.0f);
	zone->zoneSize2 = Vector3(40.0f, 16.0f, 40.0f);
	zone->fightData.pools.resize(1);
	zone->fightData.pools[0].pool = pool;
	zone->fightData.pools[0].componentIndex = 0;	// the only settings the new pool has
	zone->fightData.pools[0].numEnemies = (uint16_t)FIGHT_SOLDIERS;
	zone->fightData.spawnPoints.resize(1);
	zone->fightData.spawnPoints[0].flags = 0;	// like the ones for enemies with swords
	copyBundle(copier, original, zone, like);
	((CKGroup*)group->fightZoneGroups[to + 1].get())->addGroup(zone);

	CKGrpSquadX2* squad = copier.clone(oldSquad, -1, false);
	squad->virtualReflectMembers(clearer, &kenv);
	giveName(kenv, squad, freeName<CKGrpSquadX2>(kenv, "new_squad_"));
	squad->childGroup = nullptr;
	squad->childHook = nullptr;
	for (auto& phase : squad->phases) {
		phase.choreography = copier.clone(phase.choreography.get(), -1);
		for (auto& key : phase.choreography->keys) {
			key = copier.clone(key.get(), -1);
			for (size_t i = 0; i < key->slots.size(); ++i) key->slots[i].position = Vector3(i % 2 ? 1.5f : -1.5f, 0.0f, 0.0f);
		}
	}
	zone->addGroup(squad);
	zone->ogSquads.clear();
	zone->ogSquads.emplace_back((CKGrpSquad*)(CKObject*)squad);
	copyBundle(copier, oldSquad, squad, like->childGroup.get());

	auto fight = *oldFight;
	fight.zone = zone;
	for (auto& ref : fight.links) ref = nullptr;
	for (auto& ref : fight.moreLinks)
		if (ref) ref = copier.shared(ref.get());
	group->fights.push_back(std::move(fight));
	moveFight(zone, place);
	spreadPlaces(ui, zone);
	if (strangers) *strangers = copier.strangers();
	return zone;
}

namespace {
	CKGrpArEnemy::Fight* fightOf(KEnvironment& kenv, CKGrpFightZone* zone)
	{
		CKGrpArEnemy* group = kenv.levelObjects.getFirst<CKGrpArEnemy>();
		if (group)
			for (auto& fight : group->fights)
				if (fight.zone.get() == zone) return &fight;
		return nullptr;
	}
}

CKHkArFightDoor* arthuritis::gateOf(KEnvironment& kenv, CKGrpFightZone* zone)
{
	auto* fight = fightOf(kenv, zone);
	return fight && fight->links[GATE] ? fight->links[GATE]->dyncast<CKHkArFightDoor>() : nullptr;
}

static bool arrange(CKGrpFightZone* zone, int count, bool brute, int flying);

// Enemies come without an end until the gate is open. One enemy brings the key
void arthuritis::linkGate(KEnvironment& kenv, CKGrpFightZone* zone, CKHkArFightDoor* gate)
{
	auto* fight = fightOf(kenv, zone);
	CKGrpSquadX2* squad = zone->childGroup ? zone->childGroup->dyncast<CKGrpSquadX2>() : nullptr;
	if (!fight || !squad || zone->fightData.pools.empty() || zone->fightData.spawnPoints.empty()) return;
	if (!enemiesAtOnce(zone) && !hasBrute(zone)) arrange(zone, 1, false, flyingAtOnce(zone));
	fight->links[GATE] = gate;
	fight->links[MAIN_SQUAD] = squad;
	fight->flag1 = fight->flag2 = 1;	// 2: enemies can carry the key
	zone->fightData.pools[0].numEnemies = NO_LIMIT;
	auto& wave = zone->fightData.constrainedSpawnPoints.emplace_back();
	wave.position = zone->fightData.spawnPoints[0].position;
	wave.direction = zone->fightData.spawnPoints[0].direction;
	wave.flags = KEY_CARRIER;
	wave.poolIndex = 0;
	wave.numMembersToRespawn = 1;
	wave.isConstrained = 1;
	wave.squadGroup = squad;
	placesChanged(zone);
	chooseKeyCarrier(kenv, zone);
}

// Small enemies bring the keys. A brute that fights alone brings them itself, like in level 9: one brute for each padlock.
// There is only one body. So no brute may come without a key, or the next key would have to wait for it
bool arthuritis::chooseKeyCarrier(KEnvironment& kenv, CKGrpFightZone* zone, bool onlyCheck)
{
	CKGrpSquadX2* squad = zone->childGroup ? zone->childGroup->dyncast<CKGrpSquadX2>() : nullptr;
	if (!squad || !hasBrute(zone)) return true;
	const bool gate = gateOf(kenv, zone) != nullptr, alone = gate && enemiesAtOnce(zone) == 0;
	const float NEVER = 3600.0f;	// the game uses this number for it
	bool right = true;
	auto set = [&](auto& value, auto wanted) {
		if (value == wanted) return;
		right = false;
		if (!onlyCheck) value = wanted;
	};
	for (auto& wave : zone->fightData.constrainedSpawnPoints)
		if (wave.flags == KEY_CARRIER) set(wave.poolIndex, (decltype(wave.poolIndex))(alone ? BRUTE : SMALL));
	for (auto& times : squad->ogThings)
		if (times.size() > BRUTE)
			for (size_t i = 0; i < times[BRUTE].ogt3.size(); ++i)
				set(times[BRUTE].ogt3[i], alone ? NEVER : times[SMALL].ogt3[std::min(i, times[SMALL].ogt3.size() - 1)]);
	auto& total = zone->fightData.pools[BRUTE].numEnemies;
	if (alone || total == NO_LIMIT) set(total, alone ? NO_LIMIT : (uint16_t)1);
	return right;
}

static bool bringsAtOnce(KEnvironment& kenv, CKGrpFightZone* zone);
static bool hasOldPlaces(KEnvironment& kenv, CKGrpFightZone* zone);

int arthuritis::giveTargets(KEnvironment& kenv)
{
	int count = 0;
	for (int fid : { (int)CKHkCrumblyZone::FULL_ID, (int)CKHkArSoldier::FULL_ID })
		for (CKObject* thing : kenv.levelObjects.getClassType(fid).objects)
			if (isAdded(kenv, thing) && giveTarget(kenv, thing)) ++count;
	return count;
}

bool arthuritis::isComplete(KEnvironment& kenv, CKGrpFightZone* zone)
{
	if (!isAdded(kenv, zone)) return true;
	auto* fight = fightOf(kenv, zone);
	return (isWoken(kenv, zone) || !startOf(kenv, zone)) && !hasOldPlaces(kenv, zone) && fitCarrying(kenv, zone, true) && chooseKeyCarrier(kenv, zone, true) && (!hasBrute(zone) || !fight || fight->moreLinks[BRUTE_SEQUENCE]) && (flyingKind(zone) == -1 || !fight || fight->moreLinks[FLYING_SEQUENCE]);
}

bool arthuritis::repairFight(EditorInterface& ui, CKGrpFightZone* zone)
{
	auto& kenv = ui.kenv;
	if (hasOldPlaces(kenv, zone)) spreadPlaces(ui, zone);
	if (!isWoken(kenv, zone) || bringsAtOnce(kenv, zone)) wakeSquad(kenv, zone);
	fitCarrying(kenv, zone);
	chooseKeyCarrier(kenv, zone);
	if (auto* fight = fightOf(kenv, zone); fight && hasBrute(zone) && !fight->moreLinks[BRUTE_SEQUENCE]) fight->moreLinks[BRUTE_SEQUENCE] = sequenceForFights(ui, kenv, BRUTE_SEQUENCE);
	return isComplete(kenv, zone);
}

void arthuritis::unlinkGate(KEnvironment& kenv, CKHkArFightDoor* gate)
{
	CKGrpArEnemy* group = kenv.levelObjects.getFirst<CKGrpArEnemy>();
	if (!group) return;
	for (auto& fight : group->fights) {
		if (fight.links[GATE].get() != gate) continue;
		fight.links[GATE] = nullptr;
		fight.links[MAIN_SQUAD] = nullptr;
		if (CKGrpFightZone* zone = fight.zone.get(); zone && isAdded(kenv, zone)) {
			std::erase_if(zone->fightData.constrainedSpawnPoints, [](auto& wave) { return wave.flags == KEY_CARRIER; });
			chooseKeyCarrier(kenv, zone);
			if (!zone->fightData.pools.empty()) zone->fightData.pools[0].numEnemies = (uint16_t)enemiesAtOnce(zone);
		}
	}
}

void arthuritis::setPadlocks(EditorInterface& ui, CKHkArFightDoor* gate, int count)
{
	std::vector<CKObject*> parts;
	while (gate->gatePadlocks > std::max(count, 1)) {
		const int last = gate->gatePadlocks - 1;
		CKSceneNode* padlock = boundTo(gate->gateNodes[last]);
		gate->gateNodes.erase(gate->gateNodes.begin() + last);
		gate->gatePadlocks = (uint8_t)last;
		if (!padlock) continue;
		nodeParts(padlock, parts);
		takeOut(padlock);
	}
	if (parts.empty()) return;
	destroy(ui.kenv, parts);
	ui.progeocache.clear();
}

CKHkArFightDoor* arthuritis::addGate(EditorInterface& ui, CKGrpFightZone* zone, int padlocks, const Vector3& place, KEnvironment& src)
{
	auto& kenv = ui.kenv;
	if (!fightOf(kenv, zone) || gateOf(kenv, zone)) return nullptr;
	CKHkArFightDoor* original = nullptr;
	for (CKObject* object : src.levelObjects.getClassType<CKHkArFightDoor>().objects)
		if (CKHkArFightDoor* gate = object->cast<CKHkArFightDoor>(); !original && whyNotCopied(src, gate).empty()) original = gate;
	CKHook* copy = original ? copyThing(ui, original, place, &src) : nullptr;
	if (!copy) return nullptr;
	CKHkArFightDoor* gate = copy->cast<CKHkArFightDoor>();
	setPadlocks(ui, gate, padlocks);
	linkGate(kenv, zone, gate);
	fitSoldiers(ui, src);
	return gate;
}

static const char* const START_NAME = "Fight starts", * const OVER_NAME = "Fight over";

// Nothing in the trigger names the fight, because the fight mode is for all enemies. So the zone has to be inside of it
CKDetectorEvent* arthuritis::startOf(KEnvironment& kenv, CKGrpFightZone* zone)
{
	for (CKObject* object : kenv.levelObjects.getClassType<CKTrigger>().objects) {
		CKTrigger* rule = object->cast<CKTrigger>();
		if (!std::string_view(kenv.getObjectName(rule)).starts_with(START_NAME) || !canBeRemoved(kenv, rule)) continue;
		for (auto& act : rule->actions) {
			CKDetectorEvent* start = act.event == 0x1101 && act.target.bound && act.target.get() ? act.target.get()->dyncast<CKDetectorEvent>() : nullptr;
			if (!start || !isAdded(kenv, start) || !start->dbGeometry) continue;
			Vector3 middle;
			if (auto* box = std::get_if<AABoundingBox>(&start->dbGeometry->mgShape)) middle = (box->lowCorner + box->highCorner) * 0.5f;
			else if (auto* ball = std::get_if<BoundingSphere>(&start->dbGeometry->mgShape)) middle = ball->center;
			else continue;
			const Vector3 way = middle - zone->zonePos1;
			if (std::abs(way.x) <= zone->zoneSize1.x * 0.5f && std::abs(way.y) <= zone->zoneSize1.y * 0.5f && std::abs(way.z) <= zone->zoneSize1.z * 0.5f) return start;
		}
	}
	return nullptr;
}

static bool hasCommand(CKTrigger* rule, CKObject* target, uint16_t event, bool zero)
{
	return std::any_of(rule->actions.begin(), rule->actions.end(), [&](auto& act) {
		auto* number = std::get_if<uint32_t>(&act.value);
		return act.event == event && act.target.bound && act.target.get() == target && number && (*number == 0) == zero;
	});
}

static void addMissing(CKTrigger* rule, CKObject* target, uint16_t event, uint32_t value)
{
	if (hasCommand(rule, target, event, value == 0)) return;
	auto& act = rule->actions.emplace_back();
	act.target = target;
	act.event = event;
	act.value = value;
}

// The state, and the state after leaving the border and coming back (the game goes back to it, 0 without this).
// Not 0D02 (all at once): at the start the game has not chosen spawn places yet, so they would stand around the sword. See facts/spawn-places.md
static void addWaking(CKTrigger* rule, CKObject* squad)
{
	addMissing(rule, squad, 0x0D00, 1);
	addMissing(rule, squad, 0x0D0D, 1);
	std::erase_if(rule->actions, [&](auto& act) {
		auto* number = std::get_if<uint32_t>(&act.value);
		return act.event == 0x0D02 && act.target.bound && act.target.get() == squad && number && *number == 0;
	});
}

// The trigger "Fight starts" of a fight
static CKTrigger* startRule(KEnvironment& kenv, CKGrpFightZone* zone)
{
	CKDetectorEvent* start = arthuritis::startOf(kenv, zone);
	if (!start) return nullptr;
	for (CKObject* object : kenv.levelObjects.getClassType<CKTrigger>().objects) {
		CKTrigger* rule = object->cast<CKTrigger>();
		if (std::string_view(kenv.getObjectName(rule)).starts_with(START_NAME) && std::any_of(rule->actions.begin(), rule->actions.end(), [&](auto& act) { return act.target.bound && act.target.get() == start; })) return rule;
	}
	return nullptr;
}

static bool bringsAtOnce(KEnvironment& kenv, CKGrpFightZone* zone)
{
	CKTrigger* rule = startRule(kenv, zone);
	return rule && hasCommand(rule, zone->childGroup.get(), 0x0D02, true);
}

// Made before spawn places could be moved
static bool hasOldPlaces(KEnvironment& kenv, CKGrpFightZone* zone)
{
	for (CKGroup* child = zone->childGroup.get(); child; child = child->nextGroup.get())
		if (CKGrpSquadX2* squad = child->dyncast<CKGrpSquadX2>(); squad && squad->ogBytes.size() != zone->fightData.spawnPoints.size()) return true;
	return bringsAtOnce(kenv, zone);
}

bool arthuritis::isWoken(KEnvironment& kenv, CKGrpFightZone* zone)
{
	bool now = false, later = false;
	for (CKObject* object : kenv.levelObjects.getClassType<CKTrigger>().objects) {
		now |= hasCommand(object->cast<CKTrigger>(), zone->childGroup.get(), 0x0D00, false);
		later |= hasCommand(object->cast<CKTrigger>(), zone->childGroup.get(), 0x0D0D, false);
	}
	return now && later;
}

bool arthuritis::wakeSquad(KEnvironment& kenv, CKGrpFightZone* zone)
{
	CKDetectorEvent* start = startOf(kenv, zone);
	CKObject* squad = zone->childGroup.get();
	if (!start || !squad) return false;
	CKTrigger* first = startRule(kenv, zone);
	for (CKObject* object : kenv.levelObjects.getClassType<CKTrigger>().objects) {
		CKTrigger* rule = object->cast<CKTrigger>();
		if (canBeRemoved(kenv, rule) && hasCommand(rule, squad, 0x0D00, true)) addMissing(rule, squad, 0x0D0D, 0);	// "Gate open, no more enemies"
	}
	if (!first) return false;
	addWaking(first, squad);
	for (auto& data : zone->ckgfzUnk44.enx2.datas)
		if (auto* node = data.get() ? std::get_if<CKComparedData::CmpDataEventNode>(&data->cmpdatValue) : nullptr)
			if (CKTrigger* rule = node->cmpdatT2Trigger.get(); rule && std::string_view(kenv.getObjectName(rule)).starts_with(OVER_NAME)) addMissing(rule, squad, 0x0D0D, 0);
	return true;
}

// Everything a fight with a locked gate needs to run. The user can change all of it
void arthuritis::triggersForGate(EditorInterface& ui, CKGrpFightZone* zone, CKHkArFightDoor* gate, CKDetectorEvent* start)
{
	auto& kenv = ui.kenv;
	const int sector = sectorForFights(kenv);
	CKObject* squad = zone->childGroup.get();
	auto command = [](CKTrigger* rule, CKObject* target, uint16_t event, auto value) {
		auto& act = rule->actions.emplace_back();
		act.target = target;
		act.event = event;
		act.value = value;
	};
	auto trigger = [&](CKObject* sender, const char* slot, const char* name) {
		CKTrigger* rule = newRule(ui, sender, slot, sector);
		if (rule) kenv.setObjectName(rule, name);
		return rule;
	};
	if (CKTrigger* rule = start ? trigger(start, "deOnEnter", gate ? "Fight starts, gate closes" : START_NAME) : nullptr) {
		command(rule, kenv.levelObjects.getFirst<CKGrpArEnemy>(), 0x1305, (uint8_t)1);
		if (gate) command(rule, gate, 0x0996, (uint8_t)0);
		if (gate) command(rule, zone, 0x0D01, (uint32_t)0);
		addWaking(rule, squad);
		command(rule, start, 0x1101, (uint8_t)0);
	}
	if (!gate) {
		if (CKTrigger* rule = trigger(zone, "ckgfzUnk44", OVER_NAME)) {
			command(rule, kenv.levelObjects.getFirst<CKGrpArEnemy>(), 0x1305, (uint8_t)0);
			command(rule, squad, 0x0D0D, (uint32_t)0);
		}
		triggersForCage(ui, zone);
		triggersForArchers(ui, zone);
		return;
	}
	if (CKTrigger* rule = trigger(gate, "gateEvent1", "Padlock open, next key")) command(rule, zone, 0x0D01, (uint32_t)0);
	if (CKTrigger* rule = trigger(gate, "gateEvent9", "Gate open, no more enemies")) {
		command(rule, squad, 0x0D00, (uint32_t)0);
		command(rule, squad, 0x0D0D, (uint32_t)0);
	}
	triggersForCage(ui, zone);
	triggersForArchers(ui, zone);
}

// ---- The cage. See facts/hero-cage.md ----

static const uint16_t FIGHT_MODE = 0x1305, CAGE_COMES = 0x0997, CAGE_LEAVES = 0x0998, CAGE_SHOWS = 0x099A;
static const int CAPTURE_SHAKES[] = { 6, 8 };	// links of a fight: the controller shakes when a small enemy or a brute catches a hero

CKHkArHeroCage* arthuritis::cageOf(KEnvironment& kenv, CKGrpFightZone* zone)
{
	auto* fight = fightOf(kenv, zone);
	return fight && fight->links[CAGE] ? fight->links[CAGE]->dyncast<CKHkArHeroCage>() : nullptr;
}

static CKGrpFightZone* fightWithCage(KEnvironment& kenv, CKHkArHeroCage* cage)
{
	if (CKGrpArEnemy* group = cage ? kenv.levelObjects.getFirst<CKGrpArEnemy>() : nullptr)
		for (auto& fight : group->fights)
			if (fight.links[CAGE].get() == cage) return fight.zone.get();
	return nullptr;
}

CKHkArHeroCage* arthuritis::addCage(EditorInterface& ui, CKGrpFightZone* zone, const Vector3& place, KEnvironment& src)
{
	auto& kenv = ui.kenv;
	if (!isAdded(kenv, zone) || !fightOf(kenv, zone) || cageOf(kenv, zone)) return nullptr;
	CKHkArHeroCage* original = nullptr;
	for (CKObject* object : src.levelObjects.getClassType<CKHkArHeroCage>().objects)
		if (CKHkArHeroCage* cage = object->cast<CKHkArHeroCage>(); !original && whyNotCopied(src, cage).empty()) original = cage;
	CKHook* copy = original ? copyThing(ui, original, place, &src) : nullptr;
	if (!copy) return nullptr;
	CKHkArHeroCage* cage = copy->cast<CKHkArHeroCage>();
	auto* fight = fightOf(kenv, zone);
	fight->links[CAGE] = cage;
	// Numbers that nearly all fights with a cage have
	fight->times = { 1.5f, 3.5f, 2.0f, 10.0f, 0.0f, 0.75f, 0.0f, 0.75f };
	fight->flag1 = 1;
	CKObject* shake = nullptr;
	for (auto& other : src.levelObjects.getFirst<CKGrpArEnemy>()->fights)
		if (!shake && other.links[CAGE] && other.links[CAPTURE_SHAKES[0]]) shake = other.links[CAPTURE_SHAKES[0]].get();
	if (shake) {
		Copier copier{ ui, kenv, src, 0, sectorForFights(kenv) - 1 };
		CKObject* mine = copier.shared(shake);
		giveName(kenv, mine, "new_capture");
		for (int link : CAPTURE_SHAKES) fight->links[link] = mine;
	}
	fitCarrying(kenv, zone);
	return cage;
}

static void unlinkCage(KEnvironment& kenv, CKHkArHeroCage* cage)
{
	CKGrpFightZone* zone = fightWithCage(kenv, cage);
	auto* fight = zone ? fightOf(kenv, zone) : nullptr;
	if (!fight) return;
	fight->links[CAGE] = nullptr;
	fight->flag1 = fight->links[GATE] ? 1 : 0;
	CKObject* shake = fight->links[CAPTURE_SHAKES[0]].get();
	if (shake && isAdded(kenv, shake)) {
		for (int link : CAPTURE_SHAKES) fight->links[link] = nullptr;
		destroy(kenv, { shake });
	}
	arthuritis::fitCarrying(kenv, zone);
}

// Not on a spawn place, not at the gate or behind it, and on a floor where enemies can walk
bool arthuritis::goodForCage(EditorInterface& ui, CKGrpFightZone* zone, const Vector3& place)
{
	const Vector3 middle = middleOf(zone);
	auto near2 = [&](const Vector3& other, float distance) { return Vector3(other.x - place.x, 0.0f, other.z - place.z).len3() < distance; };
	if (std::any_of(zone->fightData.spawnPoints.begin(), zone->fightData.spawnPoints.end(), [&](auto& spot) { return near2(spot.position, 3.0f); })) return false;
	if (auto* gate = gateOf(ui.kenv, zone)) {
		const Vector3 at = gate->node->getGlobalMatrix().getTranslationVector(), way(at.x - middle.x, 0.0f, at.z - middle.z);
		const float distance = way.len3();
		if (near2(at, 5.0f) || (distance > 3.0f && (place - middle).dot(way) / distance > distance - 3.0f)) return false;
	}
	return std::abs(place.y - middle.y) < 2.0f && canWalkFrom(ui, place);
}

bool arthuritis::placeForCage(EditorInterface& ui, CKGrpFightZone* zone, Vector3& place)
{
	const Vector3 middle = middleOf(zone);
	const bool alongX = std::abs(ui.camera.direction.x) > std::abs(ui.camera.direction.z);
	const Vector3 away = alongX ? Vector3(ui.camera.direction.x < 0.0f ? -1.0f : 1.0f, 0.0f, 0.0f) : Vector3(0.0f, 0.0f, ui.camera.direction.z < 0.0f ? -1.0f : 1.0f);
	const Vector3 side(away.z, 0.0f, -away.x);
	for (float distance : { 6.5f, 5.0f })
		for (const Vector3& way : { side - away, side * -1.0f - away, side + away, away - side }) {
			place = middle + way * distance;
			if (float height; floorAt(ui, place + Vector3(0.0f, 1.0f, 0.0f), nullptr, height)) place.y = height;
			else continue;
			if (goodForCage(ui, zone, place)) return true;
		}
	return false;
}

void arthuritis::moveCage(EditorInterface& ui, CKGrpFightZone* zone, const Vector3& way)
{
	CKHkArHeroCage* cage = cageOf(ui.kenv, zone);
	if (!cage || !isAdded(ui.kenv, cage) || way.len3() < 1e-5f) return;
	Matrix place = cage->node->getGlobalMatrix();
	place.setTranslation(place.getTranslationVector() + way);
	stickToFloor(ui, cage->node.get(), place);
	ui.moveHook(cage, place);
}

// The trigger "Fight over" of a fight without a gate
static CKTrigger* overRule(KEnvironment& kenv, CKGrpFightZone* zone)
{
	for (auto& data : zone->ckgfzUnk44.enx2.datas)
		if (auto* node = data.get() ? std::get_if<CKComparedData::CmpDataEventNode>(&data->cmpdatValue) : nullptr)
			if (CKTrigger* rule = node->cmpdatT2Trigger.get(); rule && std::string_view(kenv.getObjectName(rule)).starts_with(OVER_NAME)) return rule;
	return nullptr;
}

// Conditions of a trigger that ask for a state of this object
static std::vector<CKComparator*> questionsAbout(CKTrigger* rule, CKObject* object)
{
	std::vector<CKComparator*> list;
	std::vector<CKObject*> parts;
	conditionParts(rule->condition.get(), parts);
	for (CKObject* part : parts)
		if (CKComparator* is = part->dyncast<CKComparator>(); is && is->leftCmpData)
			if (auto* state = is->leftCmpData->getDataType() == 0 ? std::get_if<0>(&is->leftCmpData->cmpdatValue) : nullptr; state && state->cmpdatT0Ref.get() == object) list.push_back(is);
	return list;
}

void arthuritis::triggersForCage(EditorInterface& ui, CKGrpFightZone* zone)
{
	auto& kenv = ui.kenv;
	CKHkArHeroCage* cage = cageOf(kenv, zone);
	CKObject *squad = zone->childGroup.get(), *enemies = kenv.levelObjects.getFirst<CKGrpArEnemy>();
	if (!cage || !squad) return;
	const int sector = sectorForFights(kenv);
	auto command = [](CKTrigger* rule, CKObject* target, uint16_t event, auto value) {
		if (std::any_of(rule->actions.begin(), rule->actions.end(), [&](auto& act) { return act.event == event && act.target.bound && act.target.get() == target; })) return;
		auto& act = rule->actions.emplace_back();
		act.target = target;
		act.event = event;
		act.value = value;
	};
	auto onlyIf = [&](CKTrigger* rule, CKObject* object, uint32_t second, uint32_t kind, const char* french, auto value) {
		CKComparator* is = addCondition(ui, rule, object, State{ 0, second, kind, french, "" });
		if (kind == 0) is->rightCmpData->cmpdatValue.emplace<1>().value.emplace<0>((uint8_t)value);
		if (!value) giveName(kenv, is->rightCmpData.get(), kind == 0 ? "Faux" : "0");
	};
	auto cageEmpty = [&](CKTrigger* rule, bool empty = true) { onlyIf(rule, cage, 162, 0, "Un h\xC3\xA9ros est-il DANS la cage ?", empty ? 0 : 1); };
	auto noMoreCome = [&](CKTrigger* rule) { onlyIf(rule, squad, 0, 0, "No Spawn est l'\xC3\xA9tat courant", 1); };
	auto nobodyLeft = [&](CKTrigger* rule) { onlyIf(rule, squad, 2, 1, "Nombre d'ennemi total", 0); };
	auto end = [&](CKTrigger* rule) {
		command(rule, enemies, FIGHT_MODE, (uint8_t)0);
		command(rule, cage, CAGE_LEAVES, (uint8_t)0);
		command(rule, squad, 0x0D0D, (uint32_t)0);
	};
	// Null if there is one with this name already
	auto trigger = [&](CKObject* sender, const char* slot, const char* name) -> CKTrigger* {
		EventNode* event = nodeOf(kenv, sender, slot);
		if (!event) return nullptr;
		for (auto& data : event->enx2.datas)
			if (auto* node = data.get() ? std::get_if<CKComparedData::CmpDataEventNode>(&data->cmpdatValue) : nullptr)
				if (CKTrigger* rule = node->cmpdatT2Trigger.get(); rule && std::string_view(kenv.getObjectName(rule)).starts_with(name)) return nullptr;
		CKTrigger* rule = newRule(ui, sender, slot, sector);
		if (rule) kenv.setObjectName(rule, name);
		return rule;
	};

	if (CKTrigger* start = startRule(kenv, zone)) {
		command(start, cage, CAGE_SHOWS, (uint8_t)0);
		command(start, cage, CAGE_COMES, (uint8_t)0);
	}
	if (CKHkArFightDoor* gate = gateOf(kenv, zone)) {
		// Enemies come without an end, so the fight itself never reports that it is over
		if (CKTrigger* rule = trigger(zone, "ckgfzUnk42", "Last enemy beaten, cage leaves")) {
			noMoreCome(rule);
			nobodyLeft(rule);
			cageEmpty(rule);
			end(rule);
		}
		if (CKTrigger* rule = trigger(gate, "gateEvent9", "Gate open, nobody left")) {
			nobodyLeft(rule);
			cageEmpty(rule);
			end(rule);
		}
	}
	else {
		if (CKTrigger* rule = overRule(kenv, zone)) {
			if (questionsAbout(rule, cage).empty()) cageEmpty(rule);
			end(rule);
		}
		// The squad remembers it for later: in state 0 no enemies come
		if (CKTrigger* rule = trigger(zone, "ckgfzUnk44", "Last enemy beaten, hero in the cage")) {
			cageEmpty(rule, false);
			command(rule, squad, 0x0D00, (uint32_t)0);
			command(rule, squad, 0x0D0D, (uint32_t)0);
		}
	}
	// The cage reports this also when it arrives, but then the squad is not in state 0
	if (CKTrigger* rule = trigger(cage, "cageEvent6", "Hero saved, fight over")) {
		noMoreCome(rule);
		nobodyLeft(rule);
		end(rule);
	}
}

void arthuritis::moveFight(CKGrpFightZone* zone, const Vector3& place)
{
	const Vector3 way = place - middleOf(zone);
	zone->zonePos1 = place + Vector3(0.0f, zone->zoneSize1.y * 0.5f - 2.0f, 0.0f);
	zone->zonePos2 = place + Vector3(0.0f, zone->zoneSize2.y * 0.5f - 2.0f, 0.0f);
	for (auto& spot : zone->fightData.spawnPoints) spot.position += way;
	for (auto& wave : zone->fightData.constrainedSpawnPoints) wave.position += way;
	for (CKGroup* child = zone->childGroup.get(); child; child = child->nextGroup.get())
		if (CKGrpSquadX2* squad = child->dyncast<CKGrpSquadX2>())
			for (auto& phase : squad->phases) {
				if (child != zone->childGroup.get()) {	// archers stay as far away as they are
					phase.mat._41 += way.x;
					phase.mat._42 += way.y;
					phase.mat._43 += way.z;
					continue;
				}
				for (int i = 0; i < 3; ++i)
					for (int j = 0; j < 3; ++j) phase.mat.m[i][j] = i == j ? 1.0f : 0.0f;
				phase.mat._41 = place.x;
				phase.mat._42 = place.y;
				phase.mat._43 = place.z;
			}
}

Vector3 arthuritis::middleOf(CKGrpFightZone* zone)
{
	CKGrpSquadX2* squad = zone->childGroup ? zone->childGroup->dyncast<CKGrpSquadX2>() : nullptr;
	return squad && !squad->phases.empty() ? squad->phases[0].mat.getTranslationVector() : zone->zonePos1;
}

// ---- Spawn places. See facts/spawn-places.md ----

// The game reads one yes or no for each place from every squad. Enemies look at the middle. Key carriers come at the first place on the floor
void arthuritis::placesChanged(CKGrpFightZone* zone)
{
	auto& spots = zone->fightData.spawnPoints;
	const Vector3 middle = middleOf(zone);
	for (auto& spot : spots) {
		const Vector3 way(middle.x - spot.position.x, 0.0f, middle.z - spot.position.z);
		spot.direction = way.len3() > 0.1f ? way.normal() : Vector3(0.0f, 0.0f, 1.0f);
	}
	for (CKGroup* child = zone->childGroup.get(); child; child = child->nextGroup.get())
		if (CKGrpSquadX2* squad = child->dyncast<CKGrpSquadX2>()) {
			const size_t normal = arthuritis::normalPlaces(zone);
			squad->ogBytes.resize(spots.size(), 1);
			if (normal == spots.size()) continue;
			for (size_t i = 0; i < spots.size(); ++i) squad->ogBytes[i] = (i < normal) == (child == zone->childGroup.get());
		}
	auto onFloor = std::find_if(spots.begin(), spots.end(), [](auto& spot) { return !dropsFromAbove(spot.flags); });
	for (auto& wave : zone->fightData.constrainedSpawnPoints)
		if (wave.flags == KEY_CARRIER) {
			wave.position = onFloor != spots.end() ? onFloor->position : middle;
			wave.direction = onFloor != spots.end() ? onFloor->direction : Vector3(0.0f, 0.0f, 1.0f);
		}
}

bool arthuritis::dropsFromAbove(uint8_t flags) { return flags >> 3 == 2; }

bool arthuritis::placeOnFloor(EditorInterface& ui, Vector3& place, bool above)
{
	const float up = above ? DROP_HEIGHT : 0.0f;
	float height;
	if (!floorAt(ui, place, nullptr, height) || place.y - height > up + 4.0f) return false;
	place.y = height + up;
	return true;
}

void arthuritis::placesToFloor(EditorInterface& ui, CKGrpFightZone* zone)
{
	auto& spots = zone->fightData.spawnPoints;
	for (int i = 0; i < normalPlaces(zone); ++i) placeOnFloor(ui, spots[i].position, dropsFromAbove(spots[i].flags));
	if (CKGrpSquadX2* archers = archersOf(ui.kenv, zone)) {
		Vector3 place = archers->phases[0].mat.getTranslationVector();
		if (float height; floorAt(ui, place + Vector3(0.0f, 0.5f, 0.0f), nullptr, height)) {
			place.y = height;
			moveArchers(ui.kenv, zone, place);
		}
	}
	placesChanged(zone);
}

bool arthuritis::canWalkFrom(EditorInterface& ui, const Vector3& place)
{
	float height;
	return floorAt(ui, place, nullptr, height) && hasWalkingMap(ui.kenv, Vector3(place.x, height, place.z));
}

void arthuritis::setDropsFromAbove(EditorInterface& ui, CKGrpFightZone* zone, int number, bool above)
{
	auto& spot = zone->fightData.spawnPoints[number];
	if (dropsFromAbove(spot.flags) == above) return;
	spot.flags = (spot.flags & 7) | (above ? 2 << 3 : 0);
	float height;
	if (floorAt(ui, spot.position, nullptr, height)) spot.position.y = height + (above ? DROP_HEIGHT : 0.0f);
	else spot.position.y += above ? DROP_HEIGHT : -DROP_HEIGHT;
	placesChanged(zone);
}

int arthuritis::addSpawnPlace(CKGrpFightZone* zone, const Vector3& place)
{
	auto& spots = zone->fightData.spawnPoints;
	if (spots.size() >= MOST_PLACES) return -1;
	const int number = normalPlaces(zone);
	const uint8_t flags = spots[0].flags & 7;
	auto& spot = *spots.emplace(spots.begin() + number);
	spot.position = place;
	spot.flags = flags;
	placesChanged(zone);
	return number;
}

bool arthuritis::removeSpawnPlace(CKGrpFightZone* zone, int number)
{
	auto& spots = zone->fightData.spawnPoints;
	if (normalPlaces(zone) < 2 || number < 0 || number >= normalPlaces(zone)) return false;
	spots.erase(spots.begin() + number);
	placesChanged(zone);
	return true;
}

// Four places around the sword, as far away as enemies can walk from
void arthuritis::spreadPlaces(EditorInterface& ui, CKGrpFightZone* zone)
{
	auto& spots = zone->fightData.spawnPoints;
	const Vector3 middle = middleOf(zone);
	const std::vector ofArchers(spots.begin() + normalPlaces(zone), spots.end());
	spots.clear();
	for (const Vector3& side : { Vector3(0.0f, 0.0f, -1.0f), Vector3(1.0f, 0.0f, 0.0f), Vector3(-1.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f) })
		for (float distance : { 10.0f, 8.0f, 6.0f, 4.0f }) {
			Vector3 place = middle + side * distance;
			float height;
			if (!floorAt(ui, place, nullptr, height) || std::abs(height - middle.y) > 2.0f) continue;
			place.y = height;
			if (!hasWalkingMap(ui.kenv, place)) continue;
			spots.emplace_back().position = place;
			break;
		}
	if (spots.empty()) spots.emplace_back().position = middle + Vector3(0.0f, 0.0f, -4.0f);
	spots.insert(spots.end(), ofArchers.begin(), ofArchers.end());
	if (auto* gate = gateOf(ui.kenv, zone)) notBehindGate(zone, gate->node->getGlobalMatrix().getTranslationVector());
	placesChanged(zone);
}

// Enemies must not appear on the other side of the gate
void arthuritis::notBehindGate(CKGrpFightZone* zone, const Vector3& gate)
{
	auto& spots = zone->fightData.spawnPoints;
	const Vector3 middle = middleOf(zone), way(gate.x - middle.x, 0.0f, gate.z - middle.z);
	const float distance = way.len3();
	if (distance < 3.0f) return;
	const std::vector ofArchers(spots.begin() + normalPlaces(zone), spots.end());	// they stand where the user wants
	spots.resize(normalPlaces(zone));
	auto behind = [&](auto& spot) { return (spot.position - middle).dot(way) / distance > distance - 2.0f; };
	if (std::all_of(spots.begin(), spots.end(), behind)) {
		spots.resize(1);
		spots[0].position = middle;
	}
	else std::erase_if(spots, behind);
	spots.insert(spots.end(), ofArchers.begin(), ofArchers.end());
	placesChanged(zone);
}

static Vector3 placeInFormation(int number, int count)
{
	if (count <= 3) return Vector3((number - (count - 1) * 0.5f) * 3.0f, 0.0f, 0.0f);	// a line
	const float angle = number * 6.2831853f / count, radius = 0.6f * count;	// a ring
	return Vector3(std::cos(angle) * radius, 0.0f, std::sin(angle) * radius);
}

int arthuritis::enemiesAtOnce(CKGrpFightZone* zone)
{
	CKGrpSquadX2* squad = zone->childGroup ? zone->childGroup->dyncast<CKGrpSquadX2>() : nullptr;
	if (!squad || squad->phases.empty()) return 0;
	CKChoreography* moves = squad->phases.back().choreography.get();
	if (!moves || moves->keys.empty()) return 0;
	auto& places = moves->keys[0]->slots;
	return (int)std::count_if(places.begin(), places.end(), [](auto& place) { return (place.enemyGroup & 0xFF) == SMALL; });
}

// The places of the squad: the brute in the middle, the small ones around it, the flying ones behind it and a metre higher
static bool arrange(CKGrpFightZone* zone, int count, bool brute, int flying)
{
	const int flyers = arthuritis::flyingKind(zone);
	if (flyers == -1) flying = 0;
	CKGrpSquadX2* squad = zone->childGroup ? zone->childGroup->dyncast<CKGrpSquadX2>() : nullptr;
	if (!squad || squad->phases.empty() || zone->fightData.spawnPoints.empty()) return false;
	for (auto& phase : squad->phases)
		for (auto& key : phase.choreography->keys)
			if (key->slots.empty()) return false;
	for (auto& phase : squad->phases)
		for (auto& key : phase.choreography->keys) {
			key->slots.resize(count + (brute ? 1 : 0) + flying, key->slots[0]);
			for (int i = 0; i < count; ++i) {
				auto& place = key->slots[i];
				place.enemyGroup = SMALL;
				place.position = placeInFormation(i, count);
				if (brute && count <= 3) place.position.z = 4.0f;
			}
			if (brute) {
				key->slots[count].enemyGroup = BRUTE;
				key->slots[count].position = Vector3(0.0f, 0.0f, 0.0f);
			}
			for (int i = 0; i < flying; ++i) {
				auto& place = key->slots[count + (brute ? 1 : 0) + i];
				place.enemyGroup = (int16_t)flyers;
				place.position = Vector3((i - (flying - 1) * 0.5f) * 3.0f, 1.0f, -5.5f);
			}
		}
	const Matrix& at = squad->phases[0].mat;
	arthuritis::moveFight(zone, Vector3(at._41, at._42, at._43));
	auto& total = zone->fightData.pools[SMALL].numEnemies;
	if (total != NO_LIMIT) total = count ? std::max(total, (uint16_t)count) : 0;
	return true;
}

// The pools of a new fight: small ones, then the brute, the flying ones and the archers if there are any
bool arthuritis::hasBrute(CKGrpFightZone* zone)
{
	auto& pools = zone->fightData.pools;
	CKHook* first = pools.size() > BRUTE && pools[BRUTE].pool ? pools[BRUTE].pool->childHook.get() : nullptr;
	return first && first->isSubclassOf<CKHkArSoldier>() && first->cast<CKHkArSoldier>()->kind == 2;
}

// Every squad needs one line of respawn times for each kind, and the archers their number
static void fitKinds(KEnvironment& kenv, CKGrpFightZone* zone)
{
	const size_t kinds = zone->fightData.pools.size();
	CKGrpSquadX2* archers = arthuritis::archersOf(kenv, zone);
	for (CKGroup* child = zone->childGroup.get(); child; child = child->nextGroup.get())
		if (CKGrpSquadX2* squad = child->dyncast<CKGrpSquadX2>())
			for (auto& times : squad->ogThings) {
				if (!times.empty()) times.assign(kinds, std::vector(times.begin(), times.begin() + 1)[0]);
				if (squad == archers)
					for (auto& line : times) std::fill(line.ogt3.begin(), line.ogt3.end(), ARCHER_RESPAWN);
			}
	if (const int kind = arthuritis::archerKind(zone); archers && kind != -1)
		for (auto& phase : archers->phases)
			for (auto& key : phase.choreography->keys)
				for (auto& place : key->slots) place.enemyGroup = (int16_t)kind;
	arthuritis::chooseKeyCarrier(kenv, zone);
}

// Small ones or the brute bring the keys, flying ones cannot
int arthuritis::fewestAtOnce(KEnvironment& kenv, CKGrpFightZone* zone)
{
	return hasBrute(zone) || (flyingAtOnce(zone) && !gateOf(kenv, zone)) ? 0 : 1;
}

int arthuritis::flyingKind(CKGrpFightZone* zone)
{
	auto& pools = zone->fightData.pools;
	for (size_t i = 0; i < pools.size(); ++i)
		if (CKHook* first = pools[i].pool ? pools[i].pool->childHook.get() : nullptr; first && first->isSubclassOf<CKHkArSoldier>() && first->cast<CKHkArSoldier>()->kind == 1) return (int)i;
	return -1;
}

int arthuritis::flyingAtOnce(CKGrpFightZone* zone)
{
	const int kind = flyingKind(zone);
	CKGrpSquadX2* squad = zone->childGroup ? zone->childGroup->dyncast<CKGrpSquadX2>() : nullptr;
	if (kind == -1 || !squad || squad->phases.empty() || !squad->phases.back().choreography || squad->phases.back().choreography->keys.empty()) return 0;
	auto& places = squad->phases.back().choreography->keys[0]->slots;
	return (int)std::count_if(places.begin(), places.end(), [&](auto& place) { return (place.enemyGroup & 0xFF) == kind; });
}

bool arthuritis::canHaveBrute(KEnvironment& kenv)
{
	CKGrpPoolSquad* pool;
	int sector;
	return originalBrute(kenv, pool, sector) != nullptr;
}

bool arthuritis::setBrute(EditorInterface& ui, CKGrpFightZone* zone, bool brute)
{
	auto& kenv = ui.kenv;
	CKGrpSquadX2* squad = zone->childGroup ? zone->childGroup->dyncast<CKGrpSquadX2>() : nullptr;
	auto& pools = zone->fightData.pools;
	if (!squad || !isAdded(kenv, zone) || pools.empty()) return false;
	if (hasBrute(zone) == brute) return true;
	const int small = enemiesAtOnce(zone), flying = flyingAtOnce(zone);
	if (brute) {
		CKGrpPoolSquad* pool = bruteForFights(ui);
		if (!pool) return false;
		auto& entry = *pools.emplace(pools.begin() + BRUTE);
		entry.pool = pool;
		entry.componentIndex = 0;
		entry.numEnemies = 1;
	}
	else pools.erase(pools.begin() + BRUTE);
	fitKinds(kenv, zone);
	const bool done = arrange(zone, std::max(small, brute || (flying && !gateOf(kenv, zone)) ? 0 : 1), brute, flying);
	if (auto* fight = fightOf(kenv, zone)) fight->moreLinks[BRUTE_SEQUENCE] = brute ? sequenceForFights(ui, kenv, BRUTE_SEQUENCE) : nullptr;
	for (auto& wave : zone->fightData.constrainedSpawnPoints) if (!brute) wave.poolIndex = SMALL;
	chooseKeyCarrier(kenv, zone);
	fitCarrying(kenv, zone);
	return removeUnusedSoldiers(kenv) == 0 && done;
}

// The game brings as many enemies as the formation of the squad has places: see facts/how-enemies-appear.md
bool arthuritis::setEnemiesAtOnce(EditorInterface& ui, CKGrpFightZone* zone, int count, KEnvironment& src)
{
	auto& kenv = ui.kenv;
	CKGrpSquadX2* squad = zone->childGroup ? zone->childGroup->dyncast<CKGrpSquadX2>() : nullptr;
	if (!squad || !isAdded(kenv, zone) || zone->fightData.spawnPoints.empty() || zone->fightData.pools.empty()) return false;
	count = std::clamp(count, fewestAtOnce(kenv, zone), MOST_AT_ONCE);
	if (count != enemiesAtOnce(zone) && !arrange(zone, count, hasBrute(zone), flyingAtOnce(zone))) return false;
	chooseKeyCarrier(kenv, zone);
	return fitSoldiers(ui, src);
}

// The stages of an enemy: life points, seconds between attacks. Before the last stage the eyes are red. See facts/enemy-strength.md
namespace {
	struct Stage { uint8_t life; float pause; };
	struct Strength { std::vector<Stage> stages; float firstPause; };
	const Strength& strengthNumber(int number, bool brute)
	{
		static const Strength brutes[STRENGTHS] = {
			{ { { 80, 3.0f }, { 120, 3.5f } }, 2.0f },			// not in the game
			{ { { 150, 2.5f }, { 255, 3.0f } }, 2.0f },			// levels 3 to 10. The original settings are used
			{ { { 200, 1.5f }, { 255, 2.0f } }, 1.25f },		// not in the game
			{ { { 255, 0.75f }, { 255, 1.5f } }, 0.5f },		// a little slower than in level 12
		};
		if (brute) return brutes[number];
		static const Strength all[STRENGTHS] = {
			{ { { 30, 2.75f } }, 2.5f },						// level 2, the first ones
			{ { { 40, 2.75f }, { 30, 3.25f } }, 2.5f },			// levels 2, 9, 13
			{ { { 48, 1.5f }, { 36, 2.0f } }, 1.25f },			// levels 5 to 12
			{ { { 80, 0.75f }, { 60, 1.0f } }, 0.5f },			// not in the game
		};
		return all[number];
	}

	int strengthOf(CKArEnemyCpnt* settings, bool brute)
	{
		for (int i = 0; i < STRENGTHS; ++i) {
			auto& stages = strengthNumber(i, brute).stages;
			if (std::equal(stages.begin(), stages.end(), settings->effects.begin(), settings->effects.end(), [](const Stage& a, const CKArEnemyCpnt::Effect& b) { return a.life == b.colors[0]; })) return i;
		}
		return -1;
	}
}

static bool carries(CKArEnemyCpnt* settings) { return (settings->settings2[ABILITIES] & CARRY) != 0; }

static void setCarries(CKArEnemyCpnt* settings, bool carry)
{
	if (carry) settings->settings2[ABILITIES] |= CARRY;
	else settings->settings2[ABILITIES] &= ~CARRY;
}

// Fights share the settings of their enemies. So there is one with this ability, and one without
bool arthuritis::fitCarrying(KEnvironment& kenv, CKGrpFightZone* zone, bool onlyCheck)
{
	if (!isAdded(kenv, zone)) return true;
	const bool wanted = cageOf(kenv, zone) != nullptr;
	bool right = true;
	for (size_t kind = 0; kind < zone->fightData.pools.size(); ++kind) {
		auto& entry = zone->fightData.pools[kind];
		CKGrpPoolSquad* pool = entry.pool.get();
		CKArEnemyCpnt* now = pool && isAdded(kenv, pool) && entry.componentIndex < pool->components.size() ? pool->components[entry.componentIndex]->dyncast<CKArEnemyCpnt>() : nullptr;
		if (!now || isArcher(now) || (int)kind == flyingKind(zone) || carries(now) == wanted) continue;	// flying ones never do
		const bool big = kind == BRUTE && hasBrute(zone);
		right = false;
		if (onlyCheck) continue;
		const int strength = ::strengthOf(now, big);
		size_t other = 0;
		for (; other < pool->components.size(); ++other)
			if (auto* settings = pool->components[other]->dyncast<CKArEnemyCpnt>(); settings && !isArcher(settings) && strength >= 0 && ::strengthOf(settings, big) == strength && carries(settings) == wanted) break;
		if (other == pool->components.size()) {
			CKArEnemyCpnt* copy = kenv.cloneObject<CKObject>(now, -1)->cast<CKArEnemyCpnt>();
			giveName(kenv, copy, kenv.getObjectName(now));
			setCarries(copy, wanted);
			pool->components.emplace_back(copy);
		}
		entry.componentIndex = (uint8_t)other;
	}
	return right;
}

int arthuritis::strengthOf(CKGrpFightZone* zone, bool brute)
{
	if (zone->fightData.pools.empty() || (brute && !hasBrute(zone))) return -1;
	auto& entry = zone->fightData.pools[brute];
	CKGrpPoolSquad* pool = entry.pool.get();
	if (!pool || entry.componentIndex >= pool->components.size()) return -1;
	CKArEnemyCpnt* settings = pool->components[entry.componentIndex]->dyncast<CKArEnemyCpnt>();
	return settings ? ::strengthOf(settings, brute) : -1;
}

// Every strength has its settings, made when a fight uses it for the first time. They go with the last fight
bool arthuritis::setStrength(KEnvironment& kenv, CKGrpFightZone* zone, int strength, bool brute)
{
	if (strength < 0 || strength >= STRENGTHS || !isAdded(kenv, zone) || zone->fightData.pools.empty() || (brute && !hasBrute(zone))) return false;
	auto& entry = zone->fightData.pools[brute];
	CKGrpPoolSquad* pool = entry.pool.get();
	if (!pool || !isAdded(kenv, pool) || pool->components.empty()) return false;
	const bool carry = cageOf(kenv, zone) != nullptr;
	for (size_t i = 0; i < pool->components.size(); ++i)
		if (auto* settings = pool->components[i]->dyncast<CKArEnemyCpnt>(); settings && !isArcher(settings) && ::strengthOf(settings, brute) == strength && carries(settings) == carry) {
			entry.componentIndex = (uint8_t)i;
			return true;
		}
	CKArEnemyCpnt* first = pool->components[0]->dyncast<CKArEnemyCpnt>();
	if (!first || first->effects.empty()) return false;
	CKArEnemyCpnt* copy = kenv.cloneObject<CKObject>(first, -1)->cast<CKArEnemyCpnt>();
	giveName(kenv, copy, kenv.getObjectName(first));
	const Strength& wanted = strengthNumber(strength, brute);
	copy->effects.clear();
	for (size_t i = 0; i < wanted.stages.size(); ++i) {
		const bool red = i + 1 < wanted.stages.size();
		auto& stage = copy->effects.emplace_back(red ? first->effects.front() : first->effects.back());
		for (auto& attack : stage.steps) attack.b = wanted.stages[i].pause;
		stage.colors[0] = wanted.stages[i].life;
		if (first->effects.size() > 1) continue;	// it has red and yellow eyes already
		stage.colors = red ? std::array<uint8_t, 9>{ wanted.stages[i].life, 255, 0, 0, 255, 200, 65, 0, 255 } : std::array<uint8_t, 9>{ wanted.stages[i].life, 255, 255, 0, 255, 0, 0, 0, 255 };
		stage.numbers = red ? std::array<float, 3>{ 0.85f, 3.0f, 1.0f } : std::array<float, 3>{ 1.0f, 4.0f, 1.5f };
	}
	std::memcpy(&copy->settings2[133], &wanted.firstPause, 4);
	setCarries(copy, carry);
	pool->components.emplace_back(copy);
	entry.componentIndex = (uint8_t)(pool->components.size() - 1);
	return true;
}

// ---- Flying seides. See facts/how-to-add-flying-seides.md ----

bool arthuritis::setFlying(EditorInterface& ui, CKGrpFightZone* zone, int count, KEnvironment& src)
{
	auto& kenv = ui.kenv;
	auto* fight = fightOf(kenv, zone);
	CKGrpArEnemy* group = kenv.levelObjects.getFirst<CKGrpArEnemy>();
	auto& pools = zone->fightData.pools;
	if (!fight || !isAdded(kenv, zone) || pools.empty()) return false;
	count = std::clamp(count, 0, MOST_FLYING);
	const int small = enemiesAtOnce(zone);
	const bool brute = hasBrute(zone);
	int kind = flyingKind(zone);
	if (count == 0) {
		if (kind == -1) return true;
		pools.erase(pools.begin() + kind);
		fight->moreLinks[FLYING_SEQUENCE] = nullptr;
		fitKinds(kenv, zone);
		const bool done = arrange(zone, std::max(small, brute ? 0 : 1), brute, 0);
		return removeUnusedSoldiers(kenv) == 0 && done;
	}
	CKGrpPoolSquad* original = nullptr;
	int from = 0;
	for (CKObject* object : src.levelObjects.getClassType<CKGrpPoolSquad>().objects) {
		CKGrpPoolSquad* pool = object->cast<CKGrpPoolSquad>();
		CKHkArSoldier* first = pool->childHook ? pool->childHook->dyncast<CKHkArSoldier>() : nullptr;
		if (original || !first || first->kind != 1 || pool->components.empty()) continue;
		for (int sector = (int)first->looks.size() - 1; sector > 0; --sector)
			if (first->looks[sector].get()) from = sector;
		if (from) original = pool;
	}
	if (!original) return false;
	const Vector3 place = middleOf(zone);
	Copier copier{ ui, kenv, src, from - 1, sectorForFights(kenv) - 1 };
	CKGrpPoolSquad* pool = soldiersForFights(copier, original, group, place, FLYING, count);
	CKHkArSequenceMgr* sequence = pool ? sequenceForFights(ui, src, FLYING_SEQUENCE) : nullptr;
	if (!sequence) {
		removeUnusedSoldiers(kenv);
		return false;
	}
	fightOf(kenv, zone)->moreLinks[FLYING_SEQUENCE] = sequence;
	if (kind == -1) {
		kind = brute ? 2 : 1;
		auto& entry = *pools.emplace(pools.begin() + kind);
		entry.pool = pool;
		entry.componentIndex = 0;
		entry.numEnemies = (uint16_t)count;
	}
	pools[kind].numEnemies = std::max(pools[kind].numEnemies, (uint16_t)count);
	fitKinds(kenv, zone);
	if (!arrange(zone, small, brute, count)) return false;
	const int needed = flyingNeeded(kenv), now = countSoldiers(pool);
	if (now > needed) return removeSoldiers(kenv, pool, needed) + removeUnusedFlyingEffects(kenv) == 0;
	return now == needed || growSoldiers(copier, original, pool, pool->childHook->cast<CKHkArSoldier>(), needed, place);
}

// ---- Archers. See facts/how-to-add-archers.md ----

CKGrpSquadX2* arthuritis::archersOf(KEnvironment& kenv, CKGrpFightZone* zone)
{
	if (zone && zone->childGroup)
		for (CKGroup* child = zone->childGroup->nextGroup.get(); child; child = child->nextGroup.get())
			if (CKGrpSquadX2* squad = child->dyncast<CKGrpSquadX2>(); squad && !squad->phases.empty() && isAdded(kenv, squad)) return squad;
	return nullptr;
}

int arthuritis::archersAtOnce(KEnvironment& kenv, CKGrpFightZone* zone)
{
	CKGrpSquadX2* squad = archersOf(kenv, zone);
	return squad && !squad->phases.back().choreography->keys.empty() ? (int)squad->phases.back().choreography->keys[0]->slots.size() : 0;
}

int arthuritis::archerKind(CKGrpFightZone* zone)
{
	auto& pools = zone->fightData.pools;
	for (size_t i = 0; i < pools.size(); ++i)
		if (CKGrpPoolSquad* pool = pools[i].pool.get(); pool && pools[i].componentIndex < pool->components.size() && isArcher(pool->components[pools[i].componentIndex].get())) return (int)i;
	return -1;
}

int arthuritis::normalPlaces(CKGrpFightZone* zone)
{
	// Only new fights have a small enemy first and archers behind it
	const bool archers = archerKind(zone) > SMALL && zone->childGroup && zone->childGroup->nextGroup && !zone->childGroup->nextGroup->nextGroup;
	return (int)zone->fightData.spawnPoints.size() - (archers ? 1 : 0);
}

std::string arthuritis::whyNoArchers(KEnvironment& kenv, CKGrpFightZone* zone)
{
	if (!isAdded(kenv, zone) || archersOf(kenv, zone)) return "";
	if (zone->fightData.spawnPoints.size() >= MOST_PLACES) return "Remove a spawn place first. Archers need one of their own.";
	return "";
}

// They drop in right above their place, so they also reach a ledge that nobody can walk to
void arthuritis::moveArchers(KEnvironment& kenv, CKGrpFightZone* zone, const Vector3& place)
{
	CKGrpSquadX2* squad = archersOf(kenv, zone);
	if (!squad) return;
	for (auto& phase : squad->phases) {
		phase.mat._41 = place.x;
		phase.mat._42 = place.y;
		phase.mat._43 = place.z;
	}
	if (archerKind(zone) != -1) zone->fightData.spawnPoints.back().position = place + Vector3(0.0f, DROP_HEIGHT, 0.0f);
	placesChanged(zone);
}

namespace {
	// Three arrows can fly at the same time, for all new archers together
	GameOG::CKArProjectile* arrowForArchers(EditorInterface& ui, KEnvironment& src, CKArEnemyCpnt* original)
	{
		auto& kenv = ui.kenv;
		if (GameOG::CKArProjectile* arrow = addedArrow(kenv)) return arrow;
		CKSrvProjectiles* service = kenv.levelObjects.getFirst<CKSrvProjectiles>();
		GameOG::CKArProjectileLink* link = original->link2 ? original->link2->dyncast<GameOG::CKArProjectileLink>() : nullptr;
		GameOG::CKArProjectile* old = link && link->projectile ? link->projectile->dyncast<GameOG::CKArProjectile>() : nullptr;
		if (!service || !old || old->hitEffect || std::any_of(old->explosions.begin(), old->explosions.end(), [](auto& ref) { return (bool)ref; })) return nullptr;
		CTrailNodeFx* oldTrail = old->trail ? old->trail->dyncast<CTrailNodeFx>() : nullptr;
		CNode* oldEffect = old->trailEffect ? old->trailEffect->dyncast<CNode>() : nullptr;
		if (!oldTrail || !oldEffect || !simpleEffect(oldEffect)) return nullptr;
		Copier copier{ ui, kenv, src, -1, -1 };
		auto common = [&](CNode* node) -> CNode* {
			CKSceneNode* made = copier.effect(node);
			CNode* copy = made ? made->cast<CNode>() : nullptr;
			if (!copy) return nullptr;
			// A borrowed model becomes its own
			for (CKAnyGeometry *from = node->geometry.get(), *to = copy->geometry.get(); from && to; from = from->nextGeo.get(), to = to->nextGeo.get()) to->clump = lender(from)->clump;
			commonTextures(copier, node);
			return copy;
		};
		CNode *effect = common(oldEffect), *trailNode = common(oldTrail);
		if (!effect || !trailNode) return nullptr;
		GameOG::CKArProjectile* arrow = copier.clone(old, -1, false);
		giveName(kenv, arrow, std::string(ARROW) + "01");
		arrow->trailEffect = effect;
		arrow->trail = trailNode;
		for (auto& part : trailNode->cast<CTrailNodeFx>()->parts)
			for (auto* spot : { &part.branch1, &part.branch2 })
				if (spot->get()) {
					CSGHotSpot* place = copier.clone(spot->get()->cast<CSGHotSpot>(), -1);
					*spot = place;
				}
		for (size_t i = 0; i < old->nodes.size(); ++i) {
			CNode* node = common(old->nodes[i].get());
			if (node && !node->geometry) joinClones(copier, old->nodes[i].get(), node);
			arrow->nodes[i] = node;
		}
		// The places of the trail hang on the arrows
		for (auto& part : trailNode->cast<CTrailNodeFx>()->parts)
			for (auto* spot : { &part.branch1, &part.branch2 })
				if (CSGHotSpot* place = spot->get() ? spot->get()->cast<CSGHotSpot>() : nullptr) {
					CKSceneNode* on = boundTo(place->csghsUnk0);	// mostly empty: the game sets it later
					if (!on) continue;
					const auto it = copier.nodes.find(on);
					place->csghsUnk0 = it != copier.nodes.end() ? it->second : copier.foreign ? nullptr : on;
				}
		if (old->sounds) arrow->sounds = copier.sounds(old->sounds.get());
		service->projectiles.emplace_back((CKProjectileTypeBase*)arrow);
		return arrow;
	}

	// The settings of an archer, with the parts that the small enemies here use already. -1: not possible
	int settingsForArchers(EditorInterface& ui, CKGrpPoolSquad* pool, bool often, KEnvironment& src)
	{
		auto& kenv = ui.kenv;
		CKGrpFightZone* pattern = fightPattern(src);
		CKGrpPoolSquad* oldPool = pattern ? pattern->fightData.pools.at(0).pool.get() : nullptr;
		if (!oldPool || (int)oldPool->components.size() <= ARCHER_SETTINGS[often]) return -1;
		CKArEnemyCpnt* original = oldPool->components[ARCHER_SETTINGS[often]]->dyncast<CKArEnemyCpnt>();
		CKArEnemyCpnt* sword = pool->components.empty() ? nullptr : pool->components[0]->dyncast<CKArEnemyCpnt>();
		if (!isArcher(original) || !sword) return -1;
		for (size_t i = 0; i < pool->components.size(); ++i)
			if (isArcher(pool->components[i].get()) && pool->components[i]->cast<CKArEnemyCpnt>()->effects.at(0).steps.at(0).b == original->effects.at(0).steps.at(0).b) return (int)i;
		GameOG::CKArProjectile* arrow = arrowForArchers(ui, src, original);
		if (!arrow) return -1;
		Copier copier{ ui, kenv, src, -1, -1 };
		CKArEnemyCpnt* settings = copier.clone(original, -1);
		settings->link1 = sword->link1;
		settings->sets = sword->sets;
		settings->links3 = sword->links3;
		settings->link4 = sword->link4;
		settings->link5 = sword->link5;
		settings->shakes = sword->shakes;
		settings->links6 = sword->links6;
		CKObject* link = copier.shared(original->link2.get());
		link->cast<GameOG::CKArProjectileLink>()->projectile = arrow;
		settings->link2 = link;
		pool->components.emplace_back(settings);
		return (int)pool->components.size() - 1;
	}

	// On the floor, away from the others: beside the cage and the gate there is no room for them
	Vector3 placeForArchers(EditorInterface& ui, CKGrpFightZone* zone)
	{
		const Vector3 middle = middleOf(zone);
		CKHkArHeroCage* cage = cageOf(ui.kenv, zone);
		const Vector3 cageAt = cage ? cage->node->getGlobalMatrix().getTranslationVector() : Vector3(1e6f, 0.0f, 0.0f);
		for (float distance : { 10.0f, 8.0f, 6.0f, 4.0f })
			for (int i = 0; i < 8; ++i) {
				const float angle = (i * 45.0f + 22.5f) * 3.14159265f / 180.0f;
				Vector3 place = middle + Vector3(std::cos(angle), 0.0f, std::sin(angle)) * distance;
				float height;
				if (!floorAt(ui, place + Vector3(0.0f, 1.0f, 0.0f), nullptr, height)) continue;
				place.y = height;
				if (goodForCage(ui, zone, place) && Vector3(place.x - cageAt.x, 0.0f, place.z - cageAt.z).len3() > 5.0f) return place;
			}
		return middle;
	}

	std::vector<CKObject*> archerParts(CKGrpSquadX2* squad)
	{
		std::vector<CKObject*> parts = { squad, squad->bundle.get() };
		for (auto& phase : squad->phases)
			if (CKChoreography* moves = phase.choreography.get(); moves && std::find(parts.begin(), parts.end(), moves) == parts.end()) {
				parts.push_back(moves);
				for (auto& key : moves->keys) parts.push_back(key.get());
			}
		std::erase(parts, nullptr);
		return parts;
	}

	int removeArchers(KEnvironment& kenv, CKGrpFightZone* zone)
	{
		CKGrpSquadX2* squad = archersOf(kenv, zone);
		if (!squad) return 0;
		auto& data = zone->fightData;
		if (const int kind = archerKind(zone); kind != -1) {
			data.spawnPoints.resize(normalPlaces(zone));
			data.pools.erase(data.pools.begin() + kind);
		}
		const std::vector<CKObject*> parts = archerParts(squad);
		dropBundle(kenv, squad->bundle.get());
		zone->removeGroup(squad);
		std::erase_if(zone->ogSquads, [&](auto& ref) { return (CKObject*)ref.get() == squad; });
		int left = destroy(kenv, parts);
		fitKinds(kenv, zone);
		placesChanged(zone);
		return left + removeUnusedSoldiers(kenv);
	}
}

bool arthuritis::shootOften(CKGrpFightZone* zone)
{
	const int kind = archerKind(zone);
	if (kind == -1) return false;
	auto& entry = zone->fightData.pools[kind];
	return entry.pool->components[entry.componentIndex]->cast<CKArEnemyCpnt>()->effects.at(0).steps.at(0).b < 6.0f;
}

bool arthuritis::setShootOften(EditorInterface& ui, CKGrpFightZone* zone, bool often, KEnvironment& src)
{
	const int kind = archerKind(zone);
	if (kind == -1 || !isAdded(ui.kenv, zone)) return false;
	auto& entry = zone->fightData.pools[kind];
	const int settings = settingsForArchers(ui, entry.pool.get(), often, src);
	if (settings == -1) return false;
	entry.componentIndex = (uint8_t)settings;
	return true;
}

bool arthuritis::setArchers(EditorInterface& ui, CKGrpFightZone* zone, int count, KEnvironment& src)
{
	auto& kenv = ui.kenv;
	CKGrpSquadX2* main = zone->childGroup ? zone->childGroup->dyncast<CKGrpSquadX2>() : nullptr;
	CKGrpPoolSquad* pool = addedSoldiers(kenv);
	if (!main || !pool || !isAdded(kenv, zone) || !whyNoArchers(kenv, zone).empty()) return false;
	count = std::clamp(count, 0, MOST_ARCHERS);
	CKGrpSquadX2* squad = archersOf(kenv, zone);
	if (count == 0) return !squad || (planRemoval(ui, squad).reason.empty() && removeThing(ui, squad) == 0);
	if (!squad) {
		const int settings = settingsForArchers(ui, pool, false, src);
		if (settings == -1) return false;
		const Vector3 place = placeForArchers(ui, zone);
		auto& entry = zone->fightData.pools.emplace_back();
		entry.pool = pool;
		entry.componentIndex = (uint8_t)settings;
		entry.numEnemies = (uint16_t)count;
		Copier copier{ ui, kenv, kenv, 0, sectorForFights(kenv) - 1 };
		squad = copier.clone(main, -1, false);
		EventClearer clearer;
		squad->virtualReflectMembers(clearer, &kenv);
		giveName(kenv, squad, freeName<CKGrpSquadX2>(kenv, ARCHERS));
		squad->childGroup = nullptr;
		squad->childHook = nullptr;
		for (auto& phase : squad->phases) {
			phase.choreography = copier.clone(phase.choreography.get(), -1);
			for (auto& key : phase.choreography->keys) key = copier.clone(key.get(), -1);
		}
		// The first squad stays the first: it is the one of the sword
		CKGroup* last = main;
		while (last->nextGroup) last = last->nextGroup.get();
		last->nextGroup = squad;
		squad->nextGroup = nullptr;
		squad->parentGroup = zone;
		zone->ogSquads.emplace_back((CKGrpSquad*)(CKObject*)squad);
		copyBundle(copier, main, squad, main);
		zone->fightData.spawnPoints.emplace_back().flags = FROM_ABOVE;
		moveArchers(kenv, zone, place);
	}
	for (auto& phase : squad->phases)
		for (auto& key : phase.choreography->keys) {
			if (key->slots.empty()) return false;
			key->slots.resize(count, key->slots[0]);
			for (int i = 0; i < count; ++i) key->slots[i].position = Vector3((i - (count - 1) * 0.5f) * 1.5f, 0.0f, 0.0f);
		}
	fitKinds(kenv, zone);
	auto& total = zone->fightData.pools[archerKind(zone)].numEnemies;
	total = std::max(total, (uint16_t)count);
	triggersForArchers(ui, zone);
	return fitSoldiers(ui, src);
}

// Archers start and stop with the others, and the fight is only over when they are beaten too
void arthuritis::triggersForArchers(EditorInterface& ui, CKGrpFightZone* zone)
{
	auto& kenv = ui.kenv;
	CKGrpSquadX2* squad = archersOf(kenv, zone);
	if (!squad) return;
	CKObject* main = zone->childGroup.get();
	for (CKObject* object : std::vector<CKObject*>(kenv.levelObjects.getClassType<CKTrigger>().objects)) {
		CKTrigger* rule = object->cast<CKTrigger>();
		if (!isAddedRule(kenv, rule)) continue;
		for (uint16_t event : { 0x0D00, 0x0D0D })
			for (uint32_t state : { 0u, 1u })
				if (hasCommand(rule, main, event, state == 0)) addMissing(rule, squad, event, state);
		if (!rule->condition || !questionsAbout(rule, squad).empty()) continue;
		for (CKComparator* question : questionsAbout(rule, main))
			if (auto* state = std::get_if<0>(&question->leftCmpData->cmpdatValue); state->cmpdatT0Unk1 == 0 && state->cmpdatT0Unk2 == 2) {
				addCondition(ui, rule, squad, State{ 0, 2, 1, "Nombre d'ennemi total", "" });	// = 0
				break;
			}
	}
}

bool arthuritis::fitSoldiers(EditorInterface& ui, KEnvironment& src)
{
	auto& kenv = ui.kenv;
	CKGrpPoolSquad* pool = addedSoldiers(kenv);
	CKGrpFightZone* original = fightPattern(src);
	if (!pool || !original) return false;
	const int wanted = soldiersNeeded(kenv);
	if (countSoldiers(pool) > wanted) return removeSoldiers(kenv, pool, wanted) == 0;
	if (countSoldiers(pool) == wanted) return true;
	CKHkArSoldier* like = pool->childHook ? pool->childHook->cast<CKHkArSoldier>() : anySoldier(kenv);
	Copier copier{ ui, kenv, src, original->zoneSomething - 1, sectorForFights(kenv) - 1 };
	return growSoldiers(copier, original->fightData.pools.at(0).pool.get(), pool, like, wanted, like->homePosition);
}

int arthuritis::destroyObjects(KEnvironment& kenv, const std::vector<CKObject*>& objects) { return destroy(kenv, objects); }

// An invisible area that notices heroes, made like the ones of the game: see facts/detectors-in-the-game.md
CKDetectorEvent* arthuritis::addZone(EditorInterface& ui, bool ball, const Vector3& middle, int sector)
{
	auto& kenv = ui.kenv;
	if (sector < 0 && (sector = sectorAt(kenv, middle)) <= 0) return nullptr;
	auto& lists = kenv.levelObjects.getClassType<CKSectorDetector>().objects;
	CKDetectedMovable* who = whoCanBeNoticed(kenv).empty() ? nullptr : whoCanBeNoticed(kenv)[0].second;
	if (sector >= (int)lists.size() || !who) return nullptr;
	const std::string name = freeName<CKDetectorEvent>(kenv, "new_zone_");
	CMultiGeometry* shape = kenv.createAndInitObject<CMultiGeometry>();
	if (ball) shape->mgShape.emplace<BoundingSphere>(middle, 2.0f);
	else shape->mgShape.emplace<AABoundingBox>(middle + Vector3(2.0f, 1.5f, 2.0f), middle - Vector3(2.0f, 1.5f, 2.0f));
	CKDetectorEvent* zone = kenv.createAndInitObject<CKDetectorEvent>();
	zone->dbFlags = 0x71;
	zone->dbGeometry = shape;
	zone->dbMovable = who;
	zone->dbSectorIndex = sector;
	lists[sector]->cast<CKSectorDetector>()->sdDetectors.emplace_back(zone);
	giveName(kenv, shape, name);
	giveName(kenv, zone, name);
	return zone;
}

// The hero that is played comes first
std::vector<std::pair<std::string, CKDetectedMovable*>> arthuritis::whoCanBeNoticed(KEnvironment& kenv)
{
	std::vector<std::pair<std::string, CKDetectedMovable*>> list;
	for (CKObject* object : kenv.levelObjects.getClassType<CKDetectedMovable>().objects) {
		CKDetectedMovable* who = object->cast<CKDetectedMovable>();
		std::string word;
		if (who->dtmovMovables.size() == 3) word = "any of the heroes";
		else if (who->dtmovMovables.size() == 1 && who->dtmovMovables[0].dtmovSceneNode.bound && who->dtmovMovables[0].dtmovSceneNode.get()) {
			const std::string name = kenv.getObjectName(who->dtmovMovables[0].dtmovSceneNode.get());
			if (name.starts_with("Movable")) word = "the hero that is played";
			else if (name.find("her_arthur") != std::string::npos) word = "Arthur";
			else if (name.find("her_selenia") != std::string::npos) word = "Selenia";
			else if (name.find("her_betameche") != std::string::npos) word = "Betameche";
		}
		if (word.empty()) continue;	// a block of a puzzle, or nobody
		if (word == "the hero that is played") list.insert(list.begin(), { word, who });
		else list.push_back({ word, who });
	}
	return list;
}

bool arthuritis::canBeRemoved(const KEnvironment& kenv, CKObject* object)
{
	if (CKHkArLightRay* ray = object ? object->dyncast<CKHkArLightRay>() : nullptr) return isAdded(kenv, ray) && !ray->lightOwner;	// others go with their mirror
	if (object && object->isSubclassOf<CKSceneNode>()) return isNewScenery(kenv, object) || isTerrain(kenv, object);
	if (object && (object->isSubclassOf<CKDetectorEvent>() || object->isSubclassOf<CKGrpFightZone>())) return isAdded(kenv, object);
	if (CKGrpSquadX2* squad = object ? object->dyncast<CKGrpSquadX2>() : nullptr)	// archers. The first squad goes with its fight
		return isAdded(kenv, squad) && squad->parentGroup && squad->parentGroup->isSubclassOf<CKGrpFightZone>() && squad->parentGroup->childGroup.get() != squad;
	return object && (object->isSubclassOf<CKHkArReceptacle>() || object->isSubclassOf<CKHkArFixedMirror>() || object->isSubclassOf<CKHkArTurningMirror>() || object->isSubclassOf<CKHkArHeroCage>() || object->isSubclassOf<CKHkCrumblyZone>() || object->isSubclassOf<CKHkDynamicObject>() || object->isSubclassOf<CKHkMovableCharacter>() || object->isSubclassOf<CKHkPressionStone>() || object->isSubclassOf<CKHkDoor>() || object->isSubclassOf<CKHkArLedge>() || object->isSubclassOf<CKHkArPushStack>() || object->isSubclassOf<CKHkArBar>() || object->isSubclassOf<CKHkPlatform>() || object->isSubclassOf<CKHkArBridge>() || object->isSubclassOf<CKHkArFightDoor>() || object->isSubclassOf<CKBeaconKluster>() ? isAdded(kenv, object) : isAddedRule(kenv, object));
}

Removal arthuritis::planRemoval(EditorInterface& ui, CKObject* object)
{
	auto& kenv = ui.kenv;
	Removal plan;
	plan.object = object;
	if (!canBeRemoved(kenv, object)) {
		plan.reason = "Only things and triggers that you added can be removed so far.";
		return plan;
	}
	if (object->isSubclassOf<CKSceneNode>()) return plan;	// no trigger can use a fence or a ground
	if (object->isSubclassOf<CKBeaconKluster>()) return plan;	// nothing can link to a marker
	CKHook* hook = object->dyncast<CKHook>();
	CKGrpFightZone* fight = object->dyncast<CKGrpFightZone>();
	CKGrpSquadX2* archers = object->dyncast<CKGrpSquadX2>();
	std::vector<CKObject*> list = hook ? partsOf(hook) : fight ? fightParts(kenv, fight) : archers ? archerParts(archers) : std::vector<CKObject*>{ object };
	CKDetectorEvent* zone = object->dyncast<CKDetectorEvent>();
	CKHkArFightDoor* gate = object->dyncast<CKHkArFightDoor>();
	CKHkArHeroCage* cage = object->dyncast<CKHkArHeroCage>();
	CKGrpFightZone* itsFight = fightWithCage(kenv, cage);
	CKTrigger* stays = itsFight ? overRule(kenv, itsFight) : nullptr;	// it only loses the question about the cage
	const std::set<CKObject*> parts(list.begin(), list.end());
	std::set<CKObject*> events;
	for (CKHook* part : hook ? withRays(hook) : std::vector<CKHook*>())
		for (auto& [slot, node] : eventNodes(kenv, part))
			for (auto& data : node->enx2.datas)
				if (data.get()) events.insert(data.get());
	if (fight || archers)
		for (CKObject* part : list)
			if (part->isSubclassOf<CKGroup>())
				for (auto& [slot, node] : eventNodes(kenv, part))
					for (auto& data : node->enx2.datas)
						if (data.get()) events.insert(data.get());
	if (zone)
		for (auto& [slot, node] : eventNodes(kenv, zone))
			for (auto& data : node->enx2.datas)
				if (data.get()) events.insert(data.get());
	for (CKObject* other : kenv.levelObjects.getClassType<CKTrigger>().objects) {
		CKTrigger* rule = other->cast<CKTrigger>();
		if (rule == object) continue;
		bool waits = false, happens = false;
		forEachData(rule->condition.get(), [&](CKComparedData* data) {
			if (events.count(data)) waits = happens = true;
			if (auto* state = std::get_if<0>(&data->cmpdatValue); data->getDataType() == 0 && state && state->cmpdatT0Ref && parts.count(state->cmpdatT0Ref.get())) waits = true;
			if (auto* constant = std::get_if<1>(&data->cmpdatValue))
				if (auto* ref = std::get_if<3>(&constant->value); ref && ref->bound && ref->get() && parts.count(ref->get())) waits = true;
		});
		if (waits && !isAddedRule(kenv, rule)) {
			plan.reason = "The trigger \"" + names().of(rule) + "\" of the game waits for it. Change that trigger first, so that it waits for something else.";
			return plan;
		}
		// A trigger that only asks if archers are left keeps its other conditions
		if (waits && archers && !happens) {
			std::vector<CKObject*> all;
			conditionParts(rule->condition.get(), all);
			if (questionsAbout(rule, archers).size() < (size_t)std::count_if(all.begin(), all.end(), [](CKObject* part) { return part->isSubclassOf<CKComparator>(); })) waits = false;
		}
		if (waits && rule != stays) plan.rules.push_back(rule);
		else if (const int count = (int)std::count_if(rule->actions.begin(), rule->actions.end(), [&](auto& act) { return commandFor(act, parts); }))
			plan.commands.push_back({ rule, count });
	}
	// Anything else, for example set in one of the old windows
	for (int category : { 2, 4, 6, 7, 8, 12 })
		for (auto& type : kenv.levelObjects.categories[category].type)
			for (CKObject* other : type.objects) {
		if (parts.count(other) || other->isSubclassOf<CKComparedData>() || (zone && other->isSubclassOf<CKSectorDetector>()) || ((fight || gate || cage) && other->isSubclassOf<CKGrpArEnemy>()) || (archers && (other == archers->parentGroup.get() || (other->isSubclassOf<CKGrpSquadX2>() && other->cast<CKGrpSquadX2>()->parentGroup.get() == archers->parentGroup.get())))) continue;
				UseFinder finder(parts);
				if (CKHook* h = other->dyncast<CKHook>()) h->virtualReflectMembers(finder, &kenv);
				else if (CKGroup* g = other->dyncast<CKGroup>()) g->virtualReflectMembers(finder, &kenv);
				else if (CKComponent* c = other->dyncast<CKComponent>()) c->virtualReflectMembers(finder, &kenv);
				else if (CKReflectableLogic* l = other->dyncast<CKReflectableLogic>()) l->virtualReflectMembers(finder, &kenv);
				if (finder.found) {
					plan.reason = "\"" + nameOfAny(ui, other) + "\" uses it. Change that first.";
					return plan;
				}
			}
	// The gate and the cage go with their fight
	auto along = [&](CKObject* thing) {
		const Removal more = planRemoval(ui, thing);
		if (!more.reason.empty()) {
			plan.reason = more.reason;
			return false;
		}
		for (CKTrigger* rule : more.rules) {
			std::erase_if(plan.commands, [&](auto& command) { return command.first == rule; });
			if (std::find(plan.rules.begin(), plan.rules.end(), rule) == plan.rules.end()) plan.rules.push_back(rule);
		}
		for (auto& [rule, count] : more.commands) {
			if (std::find(plan.rules.begin(), plan.rules.end(), rule) != plan.rules.end()) continue;
			const auto it = std::find_if(plan.commands.begin(), plan.commands.end(), [&](auto& command) { return command.first == rule; });
			if (it != plan.commands.end()) it->second += count;
			else plan.commands.push_back({ rule, count });
		}
		return true;
	};
	std::vector<CKObject*> cageParts;
	if (CKHkArHeroCage* itsCage = fight ? cageOf(kenv, fight) : nullptr; itsCage && canBeRemoved(kenv, itsCage)) {
		if (!along(itsCage)) return plan;
		plan.cage = itsCage;
		cageParts = partsOf(itsCage);
	}
	if (CKHkArFightDoor* locked = fight ? gateOf(kenv, fight) : nullptr; locked && canBeRemoved(kenv, locked)) {
		if (!along(locked)) return plan;
		plan.gate = locked;
		// The zone that starts it, and its trigger, if they do nothing else
		const std::vector<CKObject*> gateParts = partsOf(locked);
		std::set<CKObject*> own(gateParts.begin(), gateParts.end());
		own.insert(cageParts.begin(), cageParts.end());
		own.insert(parts.begin(), parts.end());
		own.insert(kenv.levelObjects.getFirst<CKGrpArEnemy>());
		for (CKObject* other : kenv.levelObjects.getClassType<CKDetectorEvent>().objects) {
			if (plan.start || !isAdded(kenv, other)) continue;
			const Removal start = planRemoval(ui, other);
			if (!start.reason.empty() || start.rules.size() != 1 || !start.commands.empty()) continue;
			CKTrigger* rule = start.rules[0];
			const bool ours = std::any_of(plan.commands.begin(), plan.commands.end(), [&](auto& command) { return command.first == rule; });
			std::set<CKObject*> allowed = own;
			allowed.insert(other);
			if (!ours || !std::all_of(rule->actions.begin(), rule->actions.end(), [&](auto& act) { return act.target.bound && allowed.count(act.target.get()); })) continue;
			plan.start = other->cast<CKDetectorEvent>();
			std::erase_if(plan.commands, [&](auto& command) { return command.first == rule; });
			if (std::find(plan.rules.begin(), plan.rules.end(), rule) == plan.rules.end()) plan.rules.push_back(rule);
		}
	}
	else if (CKDetectorEvent* start = fight ? startOf(kenv, fight) : nullptr) {
		const Removal more = planRemoval(ui, start);
		if (more.reason.empty() && more.rules.size() == 1 && more.commands.empty()) {	// otherwise it does something else too
			plan.start = start;
			std::erase_if(plan.commands, [&](auto& command) { return command.first == more.rules[0]; });
			if (std::find(plan.rules.begin(), plan.rules.end(), more.rules[0]) == plan.rules.end()) plan.rules.push_back(more.rules[0]);
		}
	}
	return plan;
}

static const char* const NEW_CONDITION = "new_condition";
static const char* const NEW_ALL = "new_all";

const std::vector<State>& arthuritis::statesOf(CKObject* object)
{
	static std::map<uint32_t, std::vector<State>> all;
	static const std::vector<State> none;
	if (all.empty()) {
		auto [ptr, size] = GetResourceContent("States_Arthur.tsv");
		std::istringstream file(std::string((const char*)ptr, size));
		for (std::string line; std::getline(file, line);) {
			if (!line.empty() && line.back() == '\r') line.pop_back();
			if (line.empty() || line[0] == '#') continue;
			std::vector<std::string> parts;
			std::istringstream cells(line);
			for (std::string cell; std::getline(cells, cell, '\t');) parts.push_back(cell);
			unsigned category, type, first, second;
			if (parts.size() < 5 || sscanf_s(parts[0].c_str(), "%u,%u", &category, &type) != 2 || sscanf_s(parts[1].c_str(), "%u/%u", &first, &second) != 2) continue;
			all[category | type << 6].push_back({ first, second, (uint32_t)atoi(parts[2].c_str()), parts[3], parts[4] });
		}
	}
	const auto it = object ? all.find(object->getClassFullID()) : all.end();
	return it != all.end() ? it->second : none;
}

CKComparator* arthuritis::addCondition(EditorInterface& ui, CKTrigger* rule, CKObject* object, const State& state)
{
	auto& kenv = ui.kenv;
	CKComparator* is = kenv.createObject<CKComparator>(-1);
	CKComparedData* left = kenv.createObject<CKComparedData>(-1);
	CKComparedData* right = kenv.createObject<CKComparedData>(-1);
	left->cmpdatType = 0 << 2 | state.kind;
	auto& property = left->cmpdatValue.emplace<0>();
	property.cmpdatT0Ref = object;
	property.cmpdatT0Unk1 = state.first;
	property.cmpdatT0Unk2 = state.second;
	property.cmpdatT0Unk3 = state.kind;
	right->cmpdatType = 1 << 2 | state.kind;
	auto& value = right->cmpdatValue.emplace<1>().value;
	if (state.kind == 0) value.emplace<0>((uint8_t)1);
	else if (state.kind == 1) value.emplace<1>(0u);
	else value.emplace<2>(0.0f);
	is->condNodeType = 4 << 1;	// "is"
	is->leftCmpData = left;
	is->rightCmpData = right;

	CKConditionNode* top = rule->condition.get();
	CKCombiner* all = top ? top->dyncast<CKCombiner>() : nullptr;
	if (!top)
		rule->condition = is;
	else {
		if (!all || all->condNodeType >> 1 != 0) {	// 0: all of these
			CKCombiner* above = kenv.createObject<CKCombiner>(-1);
			above->condNodeType = 0;
			above->condNodeChildren.emplace_back(top);
			rule->condition = above;
			giveName(kenv, above, NEW_ALL);
			all = above;
		}
		all->condNodeChildren.emplace_back(is);
	}
	giveName(kenv, left, shortOriginal(kenv, object) + " :: " + state.french);
	giveName(kenv, right, state.kind == 0 ? "Vrai" : "0");
	giveName(kenv, is, NEW_CONDITION);
	return is;
}

bool arthuritis::canRemoveCondition(const KEnvironment& kenv, CKTrigger* rule, CKComparator* condition)
{
	// The game crashes if a trigger has no condition at all
	std::vector<CKObject*> parts;
	conditionParts(rule->condition.get(), parts);
	if (std::count_if(parts.begin(), parts.end(), [](CKObject* part) { return part->isSubclassOf<CKComparator>(); }) < 2) return false;
	return isAddedRule(kenv, rule) || shortOriginal(kenv, condition) == NEW_CONDITION;
}

void arthuritis::removeCondition(EditorInterface& ui, CKTrigger* rule, CKComparator* condition)
{
	auto& kenv = ui.kenv;
	if (!canRemoveCondition(kenv, rule, condition)) return;
	std::vector<CKObject*> parts;
	conditionParts(condition, parts);
	// Out of the tree. An "all of these" that was added here goes when it has only one line left
	auto clean = [&](CKConditionNode* node, auto& self) -> CKConditionNode* {
		if (node == condition) return nullptr;
		CKCombiner* comb = node ? node->dyncast<CKCombiner>() : nullptr;
		if (!comb) return node;
		std::vector<CKConditionNode*> children;
		for (auto& child : comb->condNodeChildren)
			if (CKConditionNode* kept = self(child.get(), self)) children.push_back(kept);
		if ((shortOriginal(kenv, comb) == NEW_ALL || isAddedRule(kenv, rule)) && children.size() < 2) {
			parts.push_back(comb);
			return children.empty() ? nullptr : children[0];
		}
		comb->condNodeChildren.clear();
		for (CKConditionNode* child : children) comb->condNodeChildren.emplace_back(child);
		return comb;
	};
	rule->condition = clean(rule->condition.get(), clean);
	const std::set<CKObject*> all(parts.begin(), parts.end());
	for (int category : { 2, 4, 12 })
		for (auto& type : kenv.levelObjects.categories[category].type)
			for (CKObject* object : type.objects)
				for (auto& [slot, node] : eventNodes(kenv, object))
					std::erase_if(node->enx2.datas, [&](auto& ref) { return ref.get() && all.count(ref.get()); });
	destroy(kenv, parts);
}

// A camera leaves its group
static void unhookCamera(KEnvironment& kenv, CKHook* camera)
{
	CKGroup* cameras = groupOf(camera, kenv.levelObjects.getFirst<CKGroupRoot>());
	if (!cameras) return;
	auto out = [&](kobjref<CKHook>& first, kobjref<CKHook> CKHook::* next) {
		for (kobjref<CKHook>* ref = &first; ref->get(); ref = &(ref->get()->*next))
			if (ref->get() == camera) {
				*ref = (camera->*next).get();
				break;
			}
	};
	out(cameras->childHook, &CKHook::next);
	if (cameras->bundle) {
		out(cameras->bundle->activeHook, &CKHook::x2nextLife);
		out(cameras->bundle->inactiveHook, &CKHook::x2nextLife);
	}
}

// A camera without an area crashes the game when it closes the level. See facts/crash-when-quitting-a-level.md
int arthuritis::repairCameras(EditorInterface& ui)
{
	auto& kenv = ui.kenv;
	if (!kenv.levelLoaded || kenv.version != KEnvironment::KVERSION_ARTHUR) return 0;
	std::set<CKObject*> lost;
	for (CKObject* object : kenv.levelObjects.getClassType<CKHkArCameraBeacon>().objects)
		if (!object->cast<CKHkArCameraBeacon>()->beaconArea && isAdded(kenv, object)) lost.insert(object);
	if (lost.empty()) return 0;
	std::set<CKSceneNode*> used;
	for (CKHook* hook : hooksOfGame(kenv))
		for (CKSceneNode* node : looseNodes(hook)) used.insert(node);
	// The model that still holds the camera is a leftover too, if nothing uses it
	std::set<CKSceneNode*> models;
	auto letGo = [&](KObjectList& list) {
		for (CKObject* object : list.getClassType<CSGAnchor>().objects) {
			CSGAnchor* anchor = object->cast<CSGAnchor>();
			if (!lost.count(anchor->cameraBeacon.get())) continue;
			anchor->cameraBeacon = nullptr;
			bool needed = false;
			CKSceneNode* top = anchor;
			for (CKSceneNode* node = anchor; node && !node->isSubclassOf<CSGSectorRoot>(); node = node->parent.get()) {
				needed = needed || used.count(node);
				top = node;
			}
			if (!needed && top != anchor && top->parent) models.insert(top);
		}
	};
	letGo(kenv.levelObjects);
	for (auto& sector : kenv.sectorObjects) letGo(sector);
	std::vector<CKObject*> parts(lost.begin(), lost.end());
	for (CKObject* camera : lost) unhookCamera(kenv, camera->cast<CKHook>());
	for (CKSceneNode* model : models) {
		nodeParts(model, parts);
		takeOut(model);
	}
	const int left = destroy(kenv, parts);
	ui.progeocache.clear();
	return (int)lost.size() - std::min(left, (int)lost.size());
}

int arthuritis::removeThing(EditorInterface& ui, CKObject* object)
{
	auto& kenv = ui.kenv;
	Removal plan = planRemoval(ui, object);
	if (!plan.reason.empty()) return 0;
	if (object->isSubclassOf<CKSceneNode>()) return isTerrain(kenv, object) ? removeTerrain(ui, object) : removeScenery(ui, object);
	if (plan.cage) {
		const int left = (plan.start ? removeThing(ui, plan.start) : 0) + removeThing(ui, plan.cage);
		return left + removeThing(ui, object);	// without its cage now
	}
	if (CKHkArHeroCage* cage = object->dyncast<CKHkArHeroCage>())
		if (CKGrpFightZone* zone = fightWithCage(kenv, cage))
			if (CKTrigger* rule = overRule(kenv, zone))
				for (CKComparator* question : questionsAbout(rule, cage)) removeCondition(ui, rule, question);
	if (plan.gate) {
		const int left = (plan.start ? removeThing(ui, plan.start) : 0) + removeThing(ui, plan.gate);
		return left + removeThing(ui, object);	// without its gate now
	}
	if (plan.start) {
		const int left = removeThing(ui, plan.start);
		return left + removeThing(ui, object);
	}
	if (object->isSubclassOf<CKBeaconKluster>()) {
		CKSrvBeacon* service = kenv.levelObjects.getFirst<CKSrvBeacon>();
		const int sector = kenv.getObjectSector(object) + 1;
		auto& klusters = service->beaconSectors[sector].beaconKlusters;
		const auto it = std::find_if(klusters.begin(), klusters.end(), [&](auto& ref) { return ref.get() == object; });
		if (it == klusters.end()) return 1;
		const int index = (int)(it - klusters.begin());
		for (int handler = 0; handler < (int)klusters[index]->bings.size(); ++handler)
			while (!klusters[index]->bings[handler].beacons.empty())
				service->removeBeacon(sector, index, handler, (int)klusters[index]->bings[handler].beacons.size() - 1);
		service->cleanEmptyKlusters(kenv, sector);
		return 0;
	}
	int left = 0;
	for (CKTrigger* rule : plan.rules) left += removeRule(kenv, rule);
	if (CKTrigger* rule = object->dyncast<CKTrigger>())
		return left + removeRule(kenv, rule);
	if (CKDetectorEvent* zone = object->dyncast<CKDetectorEvent>()) {
		const std::set<CKObject*> self = { zone };
		for (auto& [rule, count] : plan.commands)
			std::erase_if(rule->actions, [&](auto& act) { return commandFor(act, self); });
		for (CKObject* list : kenv.levelObjects.getClassType<CKSectorDetector>().objects)
			std::erase_if(list->cast<CKSectorDetector>()->sdDetectors, [&](auto& ref) { return ref.get() == zone; });
		return left + destroy(kenv, { zone, zone->dbGeometry.get() });
	}

	if (CKGrpSquadX2* archers = object->dyncast<CKGrpSquadX2>()) {
		const std::set<CKObject*> self = { archers };
		for (auto& [rule, count] : plan.commands)
			std::erase_if(rule->actions, [&](auto& act) { return commandFor(act, self); });
		for (CKObject* other : std::vector<CKObject*>(kenv.levelObjects.getClassType<CKTrigger>().objects))
			for (CKComparator* question : questionsAbout(other->cast<CKTrigger>(), archers)) removeCondition(ui, other->cast<CKTrigger>(), question);
		left += removeArchers(kenv, archers->parentGroup->cast<CKGrpFightZone>());
		ui.progeocache.clear();
		return left;
	}

	if (CKGrpFightZone* fight = object->dyncast<CKGrpFightZone>()) {
		const std::vector<CKObject*> parts = fightParts(kenv, fight);
		const std::set<CKObject*> all(parts.begin(), parts.end());
		for (auto& [rule, count] : plan.commands)
			std::erase_if(rule->actions, [&](auto& act) { return commandFor(act, all); });
		left += removeFight(kenv, fight);
		ui.progeocache.clear();
		return left;
	}

	CKHook* hook = object->cast<CKHook>();
	if (!strcmp(shortOriginal(kenv, hook).c_str(), "test_plate")) closeHoleOfTestPlate(ui);
	const std::vector<CKObject*> parts = partsOf(hook);
	const std::set<CKObject*> all(parts.begin(), parts.end());
	for (auto& [rule, count] : plan.commands)
		std::erase_if(rule->actions, [&](auto& act) { return commandFor(act, all); });

	if (CKHkArFightDoor* gate = hook->dyncast<CKHkArFightDoor>()) unlinkGate(kenv, gate);
	if (CKHkArHeroCage* cage = hook->dyncast<CKHkArHeroCage>()) unlinkCage(kenv, cage);
	if (hook->isSubclassOf<CKHkArFightDoor>() || hook->isSubclassOf<CKHkArHeroCage>()) {
		for (CKHook* camera : withRays(hook)) {
			if (!camera->isSubclassOf<CKHkArCameraBeacon>()) continue;
			unhookCamera(kenv, camera);
		}
	}

	// Out of the two chains of its group
	CKGroup* group = groupOf(hook, kenv.levelObjects.getFirst<CKGroupRoot>());
	auto unchain = [&](kobjref<CKHook>& first, kobjref<CKHook> CKHook::* next) {
		for (CKHook* part : withRays(hook))
			for (kobjref<CKHook>* ref = &first; ref->get(); ref = &(ref->get()->*next))
				if (ref->get() == part) {
					*ref = (part->*next).get();
					break;
				}
	};
	if (group) {
		unchain(group->childHook, &CKHook::next);
		if (group->bundle) {
			unchain(group->bundle->activeHook, &CKHook::x2nextLife);
			unchain(group->bundle->inactiveHook, &CKHook::x2nextLife);
		}
	}
	for (auto& sector : kenv.sectorObjects)
		if (CKMeshKluster* kluster = sector.getFirst<CKMeshKluster>())
			std::erase_if(kluster->grounds, [&](auto& ref) { return all.count(ref.get()) != 0; });
	for (CKSceneNode* node : looseNodes(hook)) takeOut(node);
	if ((hook->isSubclassOf<CKHkCrumblyZone>() || hook->isSubclassOf<CKHkMovableCharacter>()) && sphereOf(hook)) takeOut(sphereOf(hook)->cast<CKSceneNode>());
	const bool light = lightOf(hook) != nullptr, locked = hook->isSubclassOf<CKHkArFightDoor>();
	if (sphereOf(hook)) removeCollisions(kenv, all);
	std::set<CKObject*> settings;	// they go too if nothing else uses them
	if (CKHkArLedge* ledge = hook->dyncast<CKHkArLedge>())
		for (auto& ref : ledge->ledgeEffects) settings.insert(ref.get());
	if (CKHkArTurningMirror* mirror = hook->dyncast<CKHkArTurningMirror>())
		for (auto& ref : mirror->turnEffects) settings.insert(ref.get());
	if (CKHkDoor* door = hook->dyncast<CKHkDoor>()) settings.insert(door->pfxData.get());
	if (CKHkCrumblyZone* breakable = hook->dyncast<CKHkCrumblyZone>()) settings.insert(breakable->ogProjectileAcc.get());
	left += destroy(kenv, parts);
	std::vector<CKObject*> unused;
	for (CKObject* object : settings)
		if (object && object->getRefCount() == 0) unused.push_back(object);
	left += destroy(kenv, unused);
	if (light) left += removeUnusedLights(kenv);
	if (locked) left += removeUnusedGates(kenv);
	left -= repairCameras(ui);	// if another model still held one of its cameras
	if (CKGrpArPushStack* blocks = group ? group->dyncast<CKGrpArPushStack>() : nullptr) left += removeEmptyGroup(kenv, blocks);
	ui.progeocache.clear();	// it finds models by their address, which can be used again
	ui.gndmdlcache.clear();
	return left;
}

void arthuritis::closeHoleOfTestPlate(EditorInterface& ui)
{
	auto& kenv = ui.kenv;
	const Vector3* hole = nullptr;
	if (kenv.sectorObjects.empty()) return;
	CGround* ground = testFloor(kenv, hole);
	if (!ground) return;
	ground->triangles.push_back({ { 81, 83, 82 } });
	ground->triangles.push_back({ { 82, 83, 84 } });
	// The visible hole shrinks to a point
	for (CKObject* object : kenv.sectorObjects.at(firstOwnSector(kenv) - 1).getClassType<CKGeometry>().objects) {
		CKGeometry* geo = object->cast<CKGeometry>();
		if (!shortOriginal(kenv, geo).starts_with("Test floor") || !geo->clump || !geo->clump->atomic.geometry) continue;
		RwGeometry& model = *geo->clump->atomic.geometry;
		if (model.verts.size() != 445) continue;
		Vector3 middle(0.0f, 0.0f, 0.0f);
		for (int i = 441; i < 445; ++i) middle += model.verts[i] * 0.25f;
		for (int i = 441; i < 445; ++i) model.verts[i] = middle;
		for (auto& set : model.texSets) {
			float u = 0.0f, v = 0.0f;
			for (int i = 441; i < 445; ++i) { u += set[i][0] * 0.25f; v += set[i][1] * 0.25f; }
			for (int i = 441; i < 445; ++i) set[i] = { u, v };
		}
	}
	ui.progeocache.clear();
	ui.gndmdlcache.clear();
}

void arthuritis::hookMoved(EditorInterface& ui, CKHook* hook)
{
	const Vector3* hole = nullptr;
	if (!hook->isSubclassOf<CKHkPressionStone>() || shortOriginal(ui.kenv, hook) != "test_plate" || !testFloor(ui.kenv, hole)) return;
	const Vector3 middle = (hole[0] + hole[3]) * 0.5f, place = hook->node->getGlobalMatrix().getTranslationVector();
	if (std::abs(place.x - middle.x) < 0.05f && std::abs(place.z - middle.z) < 0.05f) return;
	closeHoleOfTestPlate(ui);
	// Without the hole it has to be a little above the floor
	if (float height; floorAt(ui, place, hook, height) && std::abs(place.y - height) < 0.09f) {
		Matrix higher = hook->node->getGlobalMatrix();
		higher._42 = height + PLATE_ABOVE_FLOOR;
		ui.moveHook(hook, higher);
	}
}

int arthuritis::repairBarriers(EditorInterface& ui)
{
	auto& kenv = ui.kenv;
	auto lost = [](CGround* ground) {
		return std::any_of(ground->vertices.begin(), ground->vertices.end(), [](const Vector3& p) { return !std::isfinite(p.x + p.y + p.z); });
	};
	auto model = [&](CKHook* hook) {
		std::string key;
		if (CNode* node = hook->node.bound && hook->node.get() ? hook->node->dyncast<CNode>() : nullptr)
			for (CKAnyGeometry* geo = node->geometry.get(); geo; geo = geo->nextGeo.get()) {
				// Copies have a number behind the name
				const std::string name = shortOriginal(kenv, geo);
				key += "|" + name.substr(0, name.find(".kif"));
			}
		return key;
	};
	auto place = [](CKHook* hook) {
		Matrix matrix = hook->node->getGlobalMatrix();
		for (int i = 0; i < 4; ++i) matrix.m[i][3] = i == 3 ? 1.0f : 0.0f;
		return matrix;
	};
	int repaired = 0;
	const auto hooks = hooksOfGame(kenv);
	for (CKHook* hook : hooks) {
		CKHkDoor* gate = hook->dyncast<CKHkDoor>();
		CGround* wall = gate && isAdded(kenv, gate) ? boundTo(gate->ckhdGround) : nullptr;
		if (!wall || wall->isSubclassOf<CDynamicGround>() || !lost(wall)) continue;
		for (CKHook* other : hooks) {
			CKHkDoor* like = other->dyncast<CKHkDoor>();
			CGround* good = like && like != gate ? boundTo(like->ckhdGround) : nullptr;
			if (!good || good->isSubclassOf<CDynamicGround>() || good->vertices.size() != wall->vertices.size() || lost(good) || model(like) != model(gate)) continue;
			const Matrix move = place(like).getInverse4x4() * place(gate);
			wall->editing = std::nullopt;
			wall->aabb = AABoundingBox();
			for (size_t i = 0; i < wall->vertices.size(); ++i) {
				wall->vertices[i] = good->vertices[i].transform(move);
				wall->aabb.mergePoint(wall->vertices[i]);
			}
			const float taller = Vector3(move._21, move._22, move._23).len3();
			wall->finiteWalls = good->finiteWalls;
			for (auto& part : wall->finiteWalls)
				for (float& height : part.heights) height *= taller;
			++repaired;
			break;
		}
	}
	if (repaired) ui.gndmdlcache.clear();
	return repaired;
}
