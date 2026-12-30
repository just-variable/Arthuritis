#include "AddThings.h"
#include "Logic.h"
#include "Names.h"
#include "Describe.h"
#include "Lift.h"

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
#include <cstring>
#include <map>
#include <memory>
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
using GameX2::CKHkPlatform;

namespace {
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
		}
		return hooks;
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
	bool simpleNode(CKSceneNode* node, bool animated = false)
	{
		if (node && node->getClassFullID() == CSGBranch::FULL_ID) {
			for (CKSceneNode* child = node->cast<CSGBranch>()->child.get(); child; child = child->next.get())
				if (!simpleNode(child, animated)) return false;
			return true;
		}
		if (CAnimatedNode* moved = node && animated ? node->dyncast<CAnimatedNode>() : nullptr) {
			CKArAnimController* controller = moved->ogBlender ? moved->ogBlender->dyncast<CKArAnimController>() : nullptr;
			if (moved->branchs || !controller || controller->acNode.get() != moved || controller->acNext) return false;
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
			if (!simpleNode(child, animated)) return false;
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
		int from, to;	// index of the sector files, -1 is the level file
		std::map<CKSceneNode*, CKSceneNode*> nodes;

		template <class T> T* clone(T* original, int sector, bool named = true)
		{
			T* copy = kenv.cloneObject<CKObject>(original, sector)->template cast<T>();
			if (named) giveName(kenv, copy, shortOriginal(kenv, original));
			return copy;
		}

		void textures(CKAnyGeometry* geo)
		{
			if (from == to || from < 0) return;
			BytesFile file;
			lender(geo)->clump->serialize(&file);
			auto& source = kenv.sectorObjects[from].getFirst<CTextureDictionary>()->piDict;
			auto& target = kenv.sectorObjects[to].getFirst<CTextureDictionary>()->piDict;
			for (auto& texture : source.textures) {
				const std::string& name = texture.texture.name;
				if (name.empty() || target.findTexture(name) != (size_t)-1) continue;
				if (std::search(file.bytes.begin(), file.bytes.end(), name.c_str(), name.c_str() + name.size() + 1) != file.bytes.end())
					target.textures.push_back(texture);
			}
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
			if (CAnimatedNode* moved = copy->dyncast<CAnimatedNode>()) {
				CKArAnimController* controller = clone(moved->ogBlender->cast<CKArAnimController>(), to);
				controller->acNode = moved;
				moved->ogBlender = controller;
			}
			CKSceneNode* lastChild = nullptr;
			for (CKSceneNode* child = branch->child.get(); child; child = child->next.get()) {
				CKSceneNode* newChild = node(child, copy);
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

		// Things the level file has: they do not belong to a sector
		CKObject* shared(CKObject* original)
		{
			if (CKUnknown* old = dynamic_cast<CKUnknown*>(original)) {
				CKUnknown* copy = static_cast<CKUnknown*>(kenv.createObject(original->getClassFullID(), -1));
				copy->mem = old->mem;
				giveName(kenv, copy, shortOriginal(kenv, original));
				return copy;
			}
			CKObject* copy = kenv.cloneObject<CKObject>(original, -1);
			giveName(kenv, copy, shortOriginal(kenv, original));
			return copy;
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
				if (index == 0xFFFFFFFF || (index >> 24) == 0 || (int)(index >> 24) == to + 1) continue;	// empty, shared or already there
				auto& anim = packs.at(index >> 24)->anims.at(index & 0xFFFFFF);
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
			if (from == to || !wave || kenv.getObjectSector(wave) == -1) return wave;
			auto* source = kenv.sectorObjects[kenv.getObjectSector(wave)].getFirst<CKSoundDictionary>();
			auto* target = kenv.sectorObjects[to].getFirst<CKSoundDictionary>();
			for (auto& sound : target->sounds)	// copied before
				if (sound.waveObj && !strcmp(kenv.getObjectName(sound.waveObj.get()), kenv.getObjectName(wave))) return sound.waveObj.get();
			for (size_t i = 0; i < source->sounds.size(); ++i)
				if (source->sounds[i].waveObj.get() == wave) {
					CKObject* copy = kenv.createObject(wave->getClassFullID(), to);
					static_cast<CKUnknown*>(copy)->mem = static_cast<CKUnknown*>(wave)->mem;
					giveName(kenv, copy, kenv.getObjectName(wave));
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
	};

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

	// Heroes and the bar notice each other through these pairs, always one for the way there with one more below it
	void copyCollisions(KEnvironment& kenv, CKHkArBar* original, CKHkArBar* bar, CKObject* oldSphere, CKBoundingSphere* sphere)
	{
		CKSrvCollision* service = kenv.levelObjects.getFirst<CKSrvCollision>();
		std::map<int, int> added;
		const int count = (int)service->collisionTests.size();
		for (int i = 0; i < count; ++i) {
			const CKSrvCollision::CollisionTest test = service->collisionTests[i];
			if (test.shapeNode1.get() != oldSphere && test.shapeNode2.get() != oldSphere) continue;
			auto handler = [&](uint16_t number) -> CKObject* {
				CKObject* object = number == 0xFFFF ? nullptr : service->collidingLifes.at(number).get();
				return object == original ? bar : object;
			};
			auto shape = [&](const kobjref<CKObject>& ref) { return ref.get() == oldSphere ? (CKBoundingShape*)sphere : ref->cast<CKBoundingShape>(); };
			const int index = service->addCollision(handler(test.lifeIndex1), shape(test.shapeNode1), handler(test.lifeIndex2), shape(test.shapeNode2));
			service->collisionTests[index].priority = test.priority;
			added[i] = index;
			if (test.aa[2] != 0xFFFF && added.count(test.aa[2])) service->setParent(index, added.at(test.aa[2]));
		}
	}

	void removeCollisions(KEnvironment& kenv, const std::set<CKObject*>& parts)
	{
		CKSrvCollision* service = kenv.levelObjects.getFirst<CKSrvCollision>();
		if (!service) return;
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

std::string arthuritis::whyNotCopied(EditorInterface& ui, CKHook* hook)
{
	CKSceneNode* node = hook->node.bound ? hook->node.get() : nullptr;
	CKHkArBar* bar = hook->dyncast<CKHkArBar>();
	if (!simpleNode(node, bar != nullptr)) return "special model";
	std::vector<CKSceneNode*> nodes = { node };
	if (bar) {
		for (CKSceneNode* loose : bar->looseNodes()) {
			if (!simpleNode(loose, true) || !loose->parent || !loose->parent->isSubclassOf<CSGSectorRoot>()) return "special bar";
			nodes.push_back(loose);
		}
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
		for (CKObject* object : ui.kenv.levelObjects.getClassType<CKHkArPushStack>().objects)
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
		modelsOf(ui.kenv, node, models);
		if (models.empty()) return "invisible";
		for (auto& type : ui.kenv.levelObjects.categories[2].type)
			for (CKObject* object : type.objects)
				if (CKHook* other = object->dyncast<CKHook>(); other && other != hook && other->node.bound && other->node.get() && isPartOf(other->node.get(), node)) return "carries something else";
		if (CKHkArBridge* bridge = hook->dyncast<CKHkArBridge>()) {
			bool whole = bridge->bridgeWall.bound && boundTo(bridge->bridgeWall);
			for (auto& drawer : bridge->bridgeDrawers) whole &= boundTo(drawer.groundA) && boundTo(drawer.groundB) && inside(boundTo(drawer.model));
			for (auto& part : bridge->bridgeParts) whole &= boundTo(part.ground) && inside(boundTo(part.model));
			if (!whole) return "special bridge";
		}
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

std::vector<CKHook*> arthuritis::thingsToCopy(EditorInterface& ui)
{
	std::vector<CKHook*> list;
	std::set<std::string> seen;
	auto hooks = hooksOfGame(ui.kenv);
	std::stable_partition(hooks.begin(), hooks.end(), [&](CKHook* hook) { return !isAdded(ui.kenv, hook); });
	for (CKHook* hook : hooks) {
		if (!whyNotCopied(ui, hook).empty()) continue;
		// Same type and same model: one is enough
		CNode* node = hook->node->dyncast<CNode>();
		std::string key = std::to_string(hook->getClassFullID());
		if (CKHkArLedge* ledge = hook->dyncast<CKHkArLedge>()) {
			node = ledge->ledgeModel->dyncast<CNode>();
			for (int i = 0; i < 4; ++i) key += fmt::format("|{}", ledge->ledgeNumbers[i]);
		}
		if (CKHkArBar* bar = hook->dyncast<CKHkArBar>())
			for (float number : bar->barNumbers) key += fmt::format("|{}", number);
		if (!node) continue;
		std::set<std::string> models;	// their order is not always the same
		if (hook->isSubclassOf<CKHkPlatform>()) modelsOf(ui.kenv, node, models);
		if (CKHkArBridge* bridge = hook->dyncast<CKHkArBridge>()) key += fmt::format("|{}", bridge->bridgeDrawers.size());
		for (CKAnyGeometry* geo = node->geometry.get(); geo; geo = geo->nextGeo.get()) models.insert(shortOriginal(ui.kenv, geo));
		if (CKHkArBar* bar = hook->dyncast<CKHkArBar>())
			for (CKAnyGeometry* geo = bar->barWeight->cast<CNode>()->geometry.get(); geo; geo = geo->nextGeo.get()) models.insert(shortOriginal(ui.kenv, geo));
		for (auto& model : models) key += "|" + model;
		if (seen.insert(key).second) list.push_back(hook);
	}
	std::stable_partition(list.begin(), list.end(), [](CKHook* hook) { return hook->isSubclassOf<CKHkPressionStone>(); });
	return list;
}

bool arthuritis::isAdded(const KEnvironment& kenv, CKObject* object)
{
	const char* name = object ? kenv.getObjectName(object) : "";
	return !strncmp(name, "new_", 4) || !strncmp(name, "test_", 5);
}

CKHook* arthuritis::copyThing(EditorInterface& ui, CKHook* original, const Vector3& place)
{
	auto& kenv = ui.kenv;
	const int to = sectorForNewThings(kenv) - 1;
	if (to < 0 || !whyNotCopied(ui, original).empty())
		return nullptr;
	CKGroup* group = groupOf(original, kenv.levelObjects.getFirst<CKGroupRoot>());
	auto& sector = kenv.sectorObjects[to];
	CSGSectorRoot* root = sector.getFirst<CSGSectorRoot>();
	if (!group || !root || !root->child || !sector.getFirst<CKMeshKluster>() || !sector.getFirst<CTextureDictionary>() || !sector.getFirst<CKSoundDictionary>())
		return nullptr;

	CKSceneNode* oldNode = original->node.get();
	Copier copier{ ui, kenv, ui.sectorOfNode(oldNode) - 1, to };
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
	if (CKHkPressionStone* old = original->dyncast<CKHkPressionStone>()) {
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
		copyCollisions(kenv, old, bar, old->barSphere.get(), sphere);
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
	}
	giveName(kenv, hook, name);
	group->addHook(hook);
	if (copier.from != to)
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
	if (hook->isSubclassOf<CKHkArPushStack>()) after = Matrix::getIdentity();
	if (CKHkPlatform* old = original->dyncast<CKHkPlatform>()) {
		// The turn it has when it stands still. The model of the original can be in the middle of a movement
		const float x = old->ckhpUnk5[0], y = old->ckhpUnk5[1], z = old->ckhpUnk5[2], w = old->ckhpUnk5[3];
		const float turn[3][3] = { { 1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w) }, { 2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w) }, { 2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y) } };
		after = Matrix::getIdentity();
		for (int i = 0; i < 3; ++i)
			for (int j = 0; j < 3; ++j) after.m[i][j] = turn[i][j];
	}
	after.setTranslation(place);
	ui.moveHook(hook, after);
	return hook;
}

bool arthuritis::floorAt(EditorInterface& ui, const Vector3& place, CKHook* ignore, float& height)
{
	const int sector = sectorForNewThings(ui.kenv);
	if (sector <= 0) return false;
	CKMeshKluster* kluster = ui.kenv.sectorObjects[sector - 1].getFirst<CKMeshKluster>();
	const auto own = ignore ? groundsOf(ignore) : std::vector<CGround*>();
	bool found = false;
	if (!kluster) return false;
	for (auto& ref : kluster->grounds) {
		CGround* ground = ref.get();
		if (!ground || ground->isSubclassOf<CDynamicGround>() || std::find(own.begin(), own.end(), ground) != own.end()) continue;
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
	if (!hook || hook->node.get() != node || !isAdded(ui.kenv, hook) || hook->isSubclassOf<CKHkArLedge>()) return;	// ledges are in the air
	if (hook->isSubclassOf<CKHkArPushStack>()) snapBlock(place);
	const Vector3 position = place.getTranslationVector();
	float height;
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
	const std::string name = freeName<CKTrigger>(kenv, "new_rule_");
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
	const int sector = sectorForNewThings(kenv);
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
		const char* name = kenv.getObjectName(object);
		return object->isSubclassOf<CKTrigger>() && (!strncmp(name, "new_rule_", 9) || !strncmp(name, "Test plate ", 11));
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
		if (CAnimatedNode* moved = node->dyncast<CAnimatedNode>(); moved && moved->ogBlender) parts.push_back(moved->ogBlender.get());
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
		if (CKHkArPushStack* block = hook->dyncast<CKHkArPushStack>())
			for (auto& ref : block->blockEffects)
				if (boundTo(ref)) nodes.push_back(boundTo(ref));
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
			for (const char* chain : { "next", "x2nextLife", "childHook" })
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
		for (CKObject* object : all) {
			if (object->getRefCount() == 0) kenv.removeObject(object);
			else ++left;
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

	CGround* testFloor(KEnvironment& kenv, const Vector3*& hole)
	{
		// 9 x 9 points and the four corners of the hole, 8 triangles around it
		for (CKObject* object : kenv.sectorObjects.back().getClassType<CGround>().objects) {
			CGround* ground = object->cast<CGround>();
			if (shortOriginal(kenv, ground) == "Ground statique test" && ground->vertices.size() == 85 && ground->triangles.size() == 134) {
				hole = &ground->vertices[81];
				return ground;
			}
		}
		return nullptr;
	}
}

bool arthuritis::canBeRemoved(const KEnvironment& kenv, CKObject* object)
{
	return object && (object->isSubclassOf<CKHkPressionStone>() || object->isSubclassOf<CKHkDoor>() || object->isSubclassOf<CKHkArLedge>() || object->isSubclassOf<CKHkArPushStack>() || object->isSubclassOf<CKHkArBar>() || object->isSubclassOf<CKHkPlatform>() || object->isSubclassOf<CKHkArBridge>() || object->isSubclassOf<CKBeaconKluster>() ? isAdded(kenv, object) : isAddedRule(kenv, object));
}

Removal arthuritis::planRemoval(EditorInterface& ui, CKObject* object)
{
	auto& kenv = ui.kenv;
	Removal plan;
	plan.object = object;
	if (!canBeRemoved(kenv, object)) {
		plan.reason = "Only things and rules that you added can be removed so far.";
		return plan;
	}
	if (object->isSubclassOf<CKBeaconKluster>()) return plan;	// nothing can link to a marker
	CKHook* hook = object->dyncast<CKHook>();
	std::vector<CKObject*> list = hook ? partsOf(hook) : std::vector<CKObject*>{ object };
	const std::set<CKObject*> parts(list.begin(), list.end());
	std::set<CKObject*> events;
	if (hook)
		for (auto& [slot, node] : eventNodes(kenv, hook))
			for (auto& data : node->enx2.datas)
				if (data.get()) events.insert(data.get());
	for (CKObject* other : kenv.levelObjects.getClassType<CKTrigger>().objects) {
		CKTrigger* rule = other->cast<CKTrigger>();
		if (rule == object) continue;
		bool waits = false;
		forEachData(rule->condition.get(), [&](CKComparedData* data) {
			if (events.count(data)) waits = true;
			if (auto* state = std::get_if<0>(&data->cmpdatValue); data->getDataType() == 0 && state && state->cmpdatT0Ref && parts.count(state->cmpdatT0Ref.get())) waits = true;
			if (auto* constant = std::get_if<1>(&data->cmpdatValue))
				if (auto* ref = std::get_if<3>(&constant->value); ref && ref->bound && ref->get() && parts.count(ref->get())) waits = true;
		});
		if (waits && !isAddedRule(kenv, rule)) {
			plan.reason = "The rule \"" + names().of(rule) + "\" of the game waits for it. Change that rule first, so that it waits for something else.";
			return plan;
		}
		if (waits) plan.rules.push_back(rule);
		else if (const int count = (int)std::count_if(rule->actions.begin(), rule->actions.end(), [&](auto& act) { return commandFor(act, parts); }))
			plan.commands.push_back({ rule, count });
	}
	// Anything else, for example set in one of the old windows
	for (int category : { 2, 4, 6, 7, 8, 12 })
		for (auto& type : kenv.levelObjects.categories[category].type)
			for (CKObject* other : type.objects) {
		if (parts.count(other) || other->isSubclassOf<CKComparedData>()) continue;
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
	return plan;
}

int arthuritis::removeThing(EditorInterface& ui, CKObject* object)
{
	auto& kenv = ui.kenv;
	const Removal plan = planRemoval(ui, object);
	if (!plan.reason.empty()) return 0;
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

	CKHook* hook = object->cast<CKHook>();
	if (!strcmp(shortOriginal(kenv, hook).c_str(), "test_plate")) closeHoleOfTestPlate(ui);
	const std::vector<CKObject*> parts = partsOf(hook);
	const std::set<CKObject*> all(parts.begin(), parts.end());
	for (auto& [rule, count] : plan.commands)
		std::erase_if(rule->actions, [&](auto& act) { return commandFor(act, all); });

	// Out of the two chains of its group
	CKGroup* group = groupOf(hook, kenv.levelObjects.getFirst<CKGroupRoot>());
	auto unchain = [&](kobjref<CKHook>& first, kobjref<CKHook> CKHook::* next) {
		for (kobjref<CKHook>* ref = &first; ref->get(); ref = &(ref->get()->*next))
			if (ref->get() == hook) {
				*ref = (hook->*next).get();
				return;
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
	if (hook->isSubclassOf<CKHkArBar>()) removeCollisions(kenv, all);
	left += destroy(kenv, parts);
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
	for (CKObject* object : kenv.sectorObjects.back().getClassType<CKGeometry>().objects) {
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
