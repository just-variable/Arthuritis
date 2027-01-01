#include "NewSector.h"
#include "AddThings.h"
#include "WalkingMap.h"

#include "EditorInterface.h"
#include "KEnvironment.h"
#include "CoreClasses/CKDictionary.h"
#include "CoreClasses/CKGeometry.h"
#include "CoreClasses/CKGraphical.h"
#include "CoreClasses/CKGroup.h"
#include "CoreClasses/CKHook.h"
#include "CoreClasses/CKLogic.h"
#include "CoreClasses/CKManager.h"
#include "CoreClasses/CKNode.h"
#include "CoreClasses/CKService.h"
#include "GameClasses/CKGameOG.h"
#include "GameClasses/CKGameX2.h"

#include <fmt/format.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <set>
#include <string_view>
#include <utility>
#include <vector>

using EditorUI::EditorInterface;

namespace {
	// The tunnel between sectors 6 and 7 of level 3: nearly flat, and it leads straight through a wall of 15 metres with a bend in it.
	// Its first door is at low z. All places are the ones of the original
	const char *TUNNEL_ZONE = "S00_Zone_06_l03_sector_commun.kif", *TUNNEL_NAME = "new_tunnel_";
	const Vector3 FIRST_DOOR(84.9f, 16.0f, 150.0f);		// its middle
	const float LENGTH = 15.0f, DOOR_HALF = 1.4f, DOOR_DEPTH = 0.2f;
	const float LEFT = 4.0f, RIGHT = 16.0f;				// how far the tunnel reaches to both sides of the door
	const AABoundingBox TUNNEL_BOX(Vector3(101.0f, 22.0f, 166.0f), Vector3(81.0f, 15.0f, 149.0f));
	const float LARGEST = 120.0f, SMALLEST = 40.0f, HEAD_ROOM = 12.0f;	// of a new floor
	const float MARGIN = 80.0f;							// the tunnel is drawn when the camera is this far away or closer

	// Where a hero is noticed. first: for the sector at the first door
	struct Zone { const char* name; bool first, safety; AABoundingBox box; };
	const Zone ZONES[] = {
		{ "load", true, false, AABoundingBox(Vector3(99.3f, 19.3f, 156.9f), Vector3(95.3f, 15.3f, 152.9f)) },
		{ "load", false, false, AABoundingBox(Vector3(99.3f, 19.7f, 162.1f), Vector3(95.3f, 15.7f, 158.1f)) },
		{ "wait for", true, true, AABoundingBox(Vector3(89.7f, 20.3f, 156.3f), Vector3(86.9f, 15.5f, 152.8f)) },
		{ "wait for", false, true, AABoundingBox(Vector3(89.7f, 20.0f, 162.2f), Vector3(86.9f, 15.4f, 158.2f)) } };
	const uint16_t LOAD = 0x1200, WAIT_FOR = 0x1201;

	// From the original tunnel to the new one: quarter turns around the first door, then moved to the edge of the floor
	struct Placement {
		int turns;		// 0: it leads to high z, 1: high x, 2: low z, 3: low x
		Vector3 door;

		Vector3 way(const Vector3& v) const
		{
			switch (turns) {
			case 1: return Vector3(v.z, v.y, -v.x);
			case 2: return Vector3(-v.x, v.y, -v.z);
			case 3: return Vector3(-v.z, v.y, v.x);
			}
			return v;
		}
		Vector3 point(const Vector3& v) const { return door + way(v - FIRST_DOOR); }
		AABoundingBox box(const AABoundingBox& b) const
		{
			const Vector3 p = point(b.lowCorner), q = point(b.highCorner);
			return AABoundingBox(Vector3(std::max(p.x, q.x), std::max(p.y, q.y), std::max(p.z, q.z)), Vector3(std::min(p.x, q.x), std::min(p.y, q.y), std::min(p.z, q.z)));
		}
	};

	struct Plan {
		std::string reason;		// why it is not possible
		int last = 0;			// the sector it is added to
		CGround* floor = nullptr;
		Placement place;
		float scale = 1.0f;		// the size of the new floor, compared with the old one
		Vector3 middle, oldMiddle;

		Vector3 moved(const Vector3& v) const { return middle + (v - oldMiddle) * scale; }
	};

	const size_t BACKGROUNDS_AT = 12, BACKGROUND = 24;	// where the number of backgrounds is, and how long one is

	std::vector<uint8_t>& rawBytes(CKObject* object) { return dynamic_cast<CKUnknown*>(object)->mem; }
	uint32_t number32(const std::vector<uint8_t>& bytes, size_t at)
	{
		uint32_t value;
		memcpy(&value, bytes.data() + at, 4);
		return value;
	}

	// Has this level the lists for its sectors that we know?
	bool knownLists(KEnvironment& kenv)
	{
		const size_t places = kenv.numSectors + 1;
		auto& objects = kenv.levelObjects;
		auto& managers = objects.getClassType(13, 26).objects;
		CKUnknown* manager = managers.size() == 1 ? dynamic_cast<CKUnknown*>(managers[0]) : nullptr;
		if (!manager || manager->mem.size() != BACKGROUNDS_AT + 1 + BACKGROUND * places || manager->mem[BACKGROUNDS_AT] != places) return false;
		for (CKObject* object : objects.getClassType(13, 47).objects) {
			CKUnknown* pool = dynamic_cast<CKUnknown*>(object);
			if (!pool || pool->mem.size() < 8 + 8 * places || number32(pool->mem, 0) != places || number32(pool->mem, 4 + 4 * places) != places) return false;
		}
		auto *animations = objects.getFirst<CAnimationManager>();
		auto *enemies = objects.getFirst<GameOG::CKGrpArEnemy>();
		return animations && animations->arSectors.size() == places && objects.getClassType<CKSector>().objects.size() == places && objects.getClassType<CKSectorDetector>().objects.size() == places
			&& objects.getFirst<CKSrvBeacon>()->beaconSectors.size() == places && enemies && enemies->branches.size() == places && enemies->fightZoneGroups.size() == places;
	}

	CZoneNode* originalTunnel(KEnvironment& kenv)
	{
		for (CKObject* object : kenv.levelObjects.getClassType<CZoneNode>().objects)
			if (std::string_view(kenv.getObjectName(object)).starts_with(TUNNEL_ZONE)) return object->cast<CZoneNode>();
		return nullptr;
	}

	bool overlap(const AABoundingBox& a, const AABoundingBox& b)
	{
		return a.lowCorner.x < b.highCorner.x && b.lowCorner.x < a.highCorner.x && a.lowCorner.z < b.highCorner.z && b.lowCorner.z < a.highCorner.z;
	}

	// Is there something of the far background straight above this place? Outside of the sky the picture would be empty
	bool underSky(CKSceneNode* node, const Matrix& above, const Vector3& place, bool withNext = true)
	{
		for (; node; node = withNext ? node->next.get() : nullptr) {
			const Matrix global = node->transform * above;
			if (CNode* model = node->dyncast<CNode>())
				for (CKAnyGeometry* geo = model->geometry.get(); geo; geo = geo->nextGeo.get()) {
					CKAnyGeometry* owner = geo->duplicateGeo ? geo->duplicateGeo.get() : geo;
					RwGeometry* shape = owner->clump ? owner->clump->atomic.geometry.get() : nullptr;
					if (!shape) continue;
					for (auto& triangle : shape->tris) {
						if (std::max({ triangle.indices[0], triangle.indices[1], triangle.indices[2] }) >= shape->verts.size()) continue;
						const Vector3 a = shape->verts[triangle.indices[0]].transform(global), b = shape->verts[triangle.indices[1]].transform(global), c = shape->verts[triangle.indices[2]].transform(global);
						const float area = (b.x - a.x) * (c.z - a.z) - (c.x - a.x) * (b.z - a.z);
						if (std::abs(area) < 1e-6f) continue;
						const float u = ((place.x - a.x) * (c.z - a.z) - (c.x - a.x) * (place.z - a.z)) / area, v = ((b.x - a.x) * (place.z - a.z) - (place.x - a.x) * (b.z - a.z)) / area;
						if (u >= 0.0f && v >= 0.0f && u + v <= 1.0f && a.y + u * (b.y - a.y) + v * (c.y - a.y) > place.y) return true;
					}
				}
			if (CSGBranch* branch = node->dyncast<CSGBranch>(); branch && branch->child && underSky(branch->child.get(), global, place)) return true;
		}
		return false;
	}

	std::vector<CGround*> originalGrounds(KEnvironment& kenv)
	{
		std::vector<CGround*> grounds;
		for (CKObject* object : kenv.levelObjects.getClassType<CGround>().objects) {
			CGround* ground = object->cast<CGround>();
			const auto &low = ground->aabb.lowCorner, &high = ground->aabb.highCorner, &from = TUNNEL_BOX.lowCorner, &to = TUNNEL_BOX.highCorner;
			if (low.x > from.x && low.y > from.y && low.z > from.z && high.x < to.x && high.y < to.y && high.z < to.z) grounds.push_back(ground);
		}
		return grounds;
	}

	Plan planSector(EditorInterface& ui)
	{
		auto& kenv = ui.kenv;
		Plan plan;
		plan.last = kenv.version == KEnvironment::KVERSION_ARTHUR && kenv.levelLoaded ? (int)kenv.numSectors : 0;
		plan.floor = plan.last > 0 ? arthuritis::flatFloor(kenv, plan.last) : nullptr;
		if (!plan.floor) {
			plan.reason = "The last sector of this level has no big flat floor to connect to.";
			return plan;
		}
		if (!originalTunnel(kenv) || originalGrounds(kenv).size() != 2) {
			plan.reason = "This level has no tunnel that can be copied. It works in copies of level 3.";
			return plan;
		}
		if (!knownLists(kenv)) {
			plan.reason = "The lists of sectors in this level are not as expected, so nothing was changed.";
			return plan;
		}
		if (kenv.numSectors >= 20) {
			plan.reason = "This level has enough sectors.";
			return plan;
		}
		// The edge the camera looks at
		const Vector3 look = ui.camera.direction;
		const Vector3 &low = plan.floor->aabb.lowCorner, &high = plan.floor->aabb.highCorner;
		const bool alongX = std::abs(look.x) > std::abs(look.z);
		plan.place.turns = alongX ? (look.x > 0.0f ? 1 : 3) : (look.z > 0.0f ? 0 : 2);
		const Vector3 out = plan.place.way(Vector3(0.0f, 0.0f, 1.0f)), right = plan.place.way(Vector3(1.0f, 0.0f, 0.0f));
		const float edge = plan.place.turns == 0 ? high.z : plan.place.turns == 1 ? high.x : plan.place.turns == 2 ? low.z : low.x;
		// Where the line of sight crosses the edge
		const float from = alongX ? ui.camera.position.x : ui.camera.position.z, step = alongX ? look.x : look.z;
		const float distance = std::max(0.0f, (edge - from) / step);
		float side = alongX ? ui.camera.position.z + look.z * distance : ui.camera.position.x + look.x * distance;
		const float sign = alongX ? right.z : right.x;	// the tunnel is longer to its right
		const float start = alongX ? low.z : low.x, end = alongX ? high.z : high.x;
		side = std::clamp(std::round(side), start + (sign > 0.0f ? LEFT : RIGHT), end - (sign > 0.0f ? RIGHT : LEFT));
		plan.place.door = alongX ? Vector3(edge, low.y, side) : Vector3(side, low.y, edge);

		// The new floor has the shape of the old one. It gets as big as the sky allows, and moves to the side if that helps
		const AABoundingBox old = plan.floor->aabb, tunnel = plan.place.box(TUNNEL_BOX);
		const Vector3 through = plan.place.door + out * LENGTH;
		CSGBkgRootNode* sky = kenv.levelObjects.getFirst<CSGBkgRootNode>();
		const Matrix above = sky && sky->parent ? sky->parent->getGlobalMatrix() : Matrix::getIdentity();
		const float whole = std::max(old.highCorner.x - old.lowCorner.x, old.highCorner.z - old.lowCorner.z);
		bool otherFloor = false;
		plan.scale = 0.0f;
		for (float size = std::min(LARGEST, whole); size >= SMALLEST && plan.scale == 0.0f; size -= 10.0f)
			for (float shift = 0.0f; shift <= size * 0.5f - 10.0f && plan.scale == 0.0f; shift += 5.0f)
				for (float side : { shift, -shift }) {
					const float half = size * 0.5f;
					const Vector3 middle = through + out * half + right * side;
					const AABoundingBox box(middle + Vector3(half, 0.0f, half), middle - Vector3(half, 0.0f, half));
					bool fits = true;
					for (float x : { -half, 0.0f, half })
						for (float z : { -half, 0.0f, half }) fits = fits && (!sky || underSky(sky, above, middle + Vector3(x, HEAD_ROOM, z), false));
					if (!fits) continue;
					bool free = true;
					for (int sector = arthuritis::firstOwnSector(kenv); sector < plan.last; ++sector)
						if (CGround* other = arthuritis::flatFloor(kenv, sector); other && (overlap(other->aabb, box) || overlap(other->aabb, tunnel))) free = false;
					if (!free) { otherFloor = true; continue; }
					plan.scale = size / whole;
					plan.middle = middle;
					break;
				}
		plan.oldMiddle = (old.lowCorner + old.highCorner) * 0.5f;
		if (plan.scale == 0.0f) plan.reason = otherFloor ? "There is another floor in that direction. Look in another direction." : "There is not enough room below the sky of this level. Look in another direction.";
		return plan;
	}

	// Takes the part between two points out of the walls that run along that line
	bool openWall(CGround* ground, const Vector3& a, const Vector3& b)
	{
		std::vector<CGround::InfiniteWall> walls;
		bool opened = false;
		auto corner = [&](const Vector3& place) {
			ground->vertices.push_back(place);
			return (uint16_t)(ground->vertices.size() - 1);
		};
		for (auto& wall : ground->infiniteWalls) {
			const Vector3 p = ground->vertices[wall.baseIndices[0]], q = ground->vertices[wall.baseIndices[1]], way = q - p;
			const float length = way.len3();
			auto along = [&](const Vector3& v) { return (v - p).dot(way) / length; };
			auto away = [&](const Vector3& v) { return (v - p - way * (along(v) / length)).len3(); };
			if (length < 0.01f || away(a) > 0.05f || away(b) > 0.05f) { walls.push_back(wall); continue; }
			const auto [from, to] = std::minmax({ along(a), along(b) });
			if (to <= 0.01f || from >= length - 0.01f) { walls.push_back(wall); continue; }
			opened = true;
			if (from > 0.01f) walls.push_back({ { wall.baseIndices[0], corner(p + way * (from / length)) } });
			if (to < length - 0.01f) walls.push_back({ { corner(p + way * (to / length)), wall.baseIndices[1] } });
		}
		ground->infiniteWalls = std::move(walls);
		return opened;
	}

	// A copy of the floor without holes and doors in its walls
	CGround* newFloor(KEnvironment& kenv, CGround* old, const Plan& plan, int to, CKSector* sector)
	{
		CGround* ground = kenv.cloneObject(old, to);
		ground->editing = std::nullopt;
		ground->x2sectorObj = sector;
		std::set<std::pair<uint16_t, uint16_t>> edges;
		size_t used = 0;
		for (auto& triangle : ground->triangles)
			for (int i = 0; i < 3; ++i) {
				edges.insert({ triangle.indices[i], triangle.indices[(i + 1) % 3] });
				used = std::max(used, (size_t)triangle.indices[i] + 1);
			}
		ground->vertices.resize(used);	// the corners of doors are behind them
		ground->aabb = AABoundingBox();
		for (Vector3& vertex : ground->vertices) {
			vertex = plan.moved(vertex);
			ground->aabb.mergePoint(vertex);
		}
		ground->infiniteWalls.clear();
		ground->finiteWalls.clear();
		for (auto [a, b] : edges) {
			const Vector3 &p = ground->vertices[a], &q = ground->vertices[b], &low = ground->aabb.lowCorner, &high = ground->aabb.highCorner;
			auto both = [](float x, float y, float edge) { return std::abs(x - edge) < 0.01f && std::abs(y - edge) < 0.01f; };
			if (!edges.count({ b, a }) && (both(p.x, q.x, low.x) || both(p.x, q.x, high.x) || both(p.z, q.z, low.z) || both(p.z, q.z, high.z)))
				ground->infiniteWalls.push_back({ { a, b } });
		}
		return ground;
	}

	void copyModels(KEnvironment& kenv, CNode* old, CNode* copy, int to, const char* name)
	{
		copy->geometry = nullptr;
		CKAnyGeometry* last = nullptr;
		for (CKAnyGeometry* geo = old->geometry.get(); geo; geo = geo->nextGeo.get()) {
			CKAnyGeometry* newGeo = static_cast<CKAnyGeometry*>(kenv.cloneObject<CKObject>(geo, to));
			CMaterial* material = kenv.cloneObject(geo->material.get(), to);
			material->geometry = newGeo;
			newGeo->material = material;
			newGeo->nextGeo = nullptr;
			arthuritis::nameNew(kenv, newGeo, name);
			arthuritis::nameNew(kenv, material, name);
			(last ? last->nextGeo : copy->geometry) = newGeo;
			last = newGeo;
		}
	}

	// Everything the game expects of a sector, see facts/adding-a-sector.md. Most of it is copied from the last one, without what is in it
	CKSector* emptySector(KEnvironment& kenv)
	{
		const int old = (int)kenv.numSectors - 1, to = old + 1, number = to + 1;
		auto& objects = kenv.sectorObjects.emplace_back();
		kenv.sectorObjNames.emplace_back();
		for (size_t c = 0; c < objects.categories.size(); ++c) {
			auto& types = objects.categories[c].type;
			types.resize(kenv.levelObjects.categories[c].type.size());
			for (size_t t = 0; t < types.size(); ++t) {
				auto& shared = kenv.levelObjects.categories[c].type[t];
				size_t start = shared.objects.size();
				if (shared.instantiation != KInstantiation::SectorShared)
					for (int s = 0; s < to; ++s) start += kenv.sectorObjects[s].categories[c].type[t].objects.size();
				types[t].startId = (uint16_t)start;
			}
		}
		kenv.numSectors++;
		auto& before = kenv.sectorObjects[old];

		CTextureDictionary* textures = kenv.createObject<CTextureDictionary>(to);
		textures->piDict.nativeVersionPlatform = before.getFirst<CTextureDictionary>()->piDict.nativeVersionPlatform;
		CKSoundDictionary* sounds = kenv.createObject<CKSoundDictionary>(to);
		sounds->inactive = number;

		CSGSectorRoot* root = kenv.cloneObject(before.getFirst<CSGSectorRoot>(), to);
		root->next = nullptr;
		root->child = nullptr;
		root->geometry = nullptr;
		root->sectorNum = number;
		root->texDictionary = textures;
		CSGBkgRootNode* background = kenv.cloneObject(before.getFirst<CSGBkgRootNode>(), to);
		background->next = nullptr;
		background->child = nullptr;
		background->geometry = nullptr;
		root->insertChild(background);
		GameOG::CKGrpArEnemy* enemies = kenv.levelObjects.getFirst<GameOG::CKGrpArEnemy>();
		CSGBranch* branch = nullptr;
		if (enemies && !enemies->branches.empty()) {
			branch = kenv.cloneObject(enemies->branches.back().get(), to);
			branch->child = nullptr;
			branch->parent = root;
			branch->next = nullptr;
			background->next = branch;		// the background is always the first
			arthuritis::nameNew(kenv, branch, fmt::format("Branch Root Enemy secteur {:02}", number));
		}
		arthuritis::nameNew(kenv, root, fmt::format("Secteur {:02}", number));
		arthuritis::nameNew(kenv, background, fmt::format("Noeud Background Secteur {:02}", number));

		CKMeshKluster* meshes = kenv.createObject<CKMeshKluster>(to);
		for (auto& ground : before.getFirst<CKMeshKluster>()->grounds)	// the moving ones of the common part
			if (ground && ground->isSubclassOf<CDynamicGround>() && kenv.getObjectSector(ground.get()) == -1) meshes->grounds.push_back(ground);
		CSectorAnimation* animations = kenv.createObject<CSectorAnimation>(to);
		arthuritis::nameNew(kenv, animations, fmt::format("CSectorAnimation_{:03}", to));

		CKSector* sector = kenv.createObject<CKSector>(-1);
		sector->sgRoot = root;
		sector->strId = number;
		sector->unk1 = 2;
		sector->soundDictionary = sounds;
		sector->meshKluster = meshes;
		sector->x2sectorDetector = kenv.createAndInitObject<CKSectorDetector>();
		arthuritis::nameNew(kenv, sector, fmt::format("Secteur {:02}", number));

		// One place for each sector
		kenv.levelObjects.getFirst<CKLevel>()->sectors.emplace_back(sector);
		kenv.levelObjects.getFirst<CKSrvBeacon>()->beaconSectors.emplace_back();
		kenv.levelObjects.getFirst<CKSoundManager>()->ksndmgrSndDicts.push_back(CKSoundDictionary::FULL_ID | ((uint32_t)number << 17));
		kenv.levelObjects.getFirst<CAnimationManager>()->arSectors.emplace_back() = animations;
		// These two are raw bytes. Every sector has exactly one background, so the number of the new one is the next
		auto& backgrounds = rawBytes(kenv.levelObjects.getClassType(13, 26).objects[0]);
		std::vector<uint8_t> setting(backgrounds.end() - BACKGROUND, backgrounds.end());
		const uint32_t next = number32(setting, 0) + (1 << 17);
		memcpy(setting.data(), &next, 4);
		backgrounds[BACKGROUNDS_AT]++;
		backgrounds.insert(backgrounds.end(), setting.begin(), setting.end());
		for (CKObject* object : kenv.levelObjects.getClassType(13, 47).objects) {
			auto& pool = rawBytes(object);
			const uint32_t count = number32(pool, 0), more = count + 1;
			const size_t list = 4 + 4 * (size_t)count;	// movements, then ways to fade
			for (size_t start : { list, (size_t)0 }) {
				const size_t end = start + 4 + 4 * (size_t)count;
				const std::vector<uint8_t> last(pool.begin() + end - 4, pool.begin() + end);
				pool.insert(pool.begin() + end, last.begin(), last.end());
				memcpy(pool.data() + start, &more, 4);
			}
		}
		for (int type : { 25, 32 })
			for (CKObject* object : kenv.levelObjects.getClassType(2, type).objects)
				if (auto* enemy = object->dyncast<GameOG::CKHkArEnemy>()) enemy->looks.emplace_back();
		if (enemies && branch && !enemies->fightZoneGroups.empty()) {
			auto* like = enemies->fightZoneGroups.back().get();
			auto* zones = kenv.cloneObject(like, -1);
			zones->unk2 = number;
			zones->childGroup = nullptr;
			zones->childHook = nullptr;
			CKBundle* bundle = kenv.cloneObject(like->bundle.get(), -1);
			bundle->x2Group = zones;
			bundle->activeHook = nullptr;
			bundle->inactiveHook = nullptr;
			like->bundle->next = bundle;	// the copy already points to the one that came next
			zones->bundle = bundle;
			for (CKGroup* group = enemies->childGroup.get(); group; group = group->nextGroup.get())	// the new ones come first
				if (group->nextGroup.get() == like) {
					group->nextGroup = zones;
					zones->nextGroup = like;
					break;
				}
			enemies->fightZoneGroups.emplace_back(zones);
			enemies->branches.emplace_back() = branch;
			arthuritis::nameNew(kenv, bundle, fmt::format("Bundle de groupe {:02}", number));
			arthuritis::nameNew(kenv, zones, fmt::format("Zone(s) secteur {:02}", number));
		}
		return sector;
	}

	void addTunnel(EditorInterface& ui, const Plan& plan, CKSector* first, CKSector* second)
	{
		auto& kenv = ui.kenv;
		const Placement& place = plan.place;
		const std::string name = TUNNEL_NAME + fmt::format("{:02}_{:02}", (int)first->strId, (int)second->strId);

		// Models. The box says from where they are seen
		CZoneNode* original = originalTunnel(kenv);
		CZoneNode* zone = kenv.cloneObject(original, -1);
		arthuritis::nameNew(kenv, zone, name);
		CMultiGeometryBasic* shape = kenv.cloneObject(original->zoneGeos[0].get(), -1);
		AABoundingBox view = place.box(TUNNEL_BOX);
		view.lowCorner -= Vector3(MARGIN, MARGIN, MARGIN);
		view.highCorner += Vector3(MARGIN, MARGIN, MARGIN);
		shape->mgShape = view;
		arthuritis::nameNew(kenv, shape, name + "_view");
		zone->zoneGeos.clear();
		zone->zoneGeos.emplace_back(shape);
		zone->arNumTypeA = 1;
		zone->arNumTypeB = 0;
		zone->child = nullptr;
		zone->next = original->next;
		original->next = zone;
		CKSceneNode* last = nullptr;
		for (CKSceneNode* part = original->child.get(); part; part = part->next.get()) {
			CSpawnNode* old = part->dyncast<CSpawnNode>();
			if (!old) continue;
			CSpawnNode* copy = kenv.cloneObject(old, -1);
			arthuritis::nameNew(kenv, copy, name);
			copy->parent = zone;
			copy->next = nullptr;
			copy->child = nullptr;
			copyModels(kenv, old, copy, -1, name.c_str());
			for (int row = 0; row < 3; ++row) {
				const Vector3 axis = place.way(Vector3(old->transform.m[row][0], old->transform.m[row][1], old->transform.m[row][2]));
				copy->transform.m[row][0] = axis.x;
				copy->transform.m[row][1] = axis.y;
				copy->transform.m[row][2] = axis.z;
			}
			copy->transform.setTranslation(place.point(old->transform.getTranslationVector()));
			copy->spawnVec = place.point(old->spawnVec);
			copy->ogBBox = place.box(old->ogBBox);
			(last ? last->next : zone->child) = copy;
			last = copy;
		}

		// Floor and walls
		CKMeshKluster* meshes = kenv.levelObjects.getFirst<CKMeshKluster>();
		CKSector* common = kenv.levelObjects.getClassType<CKSector>().objects.at(0)->cast<CKSector>();
		for (CGround* old : originalGrounds(kenv)) {
			CGround* ground = kenv.cloneObject(old, -1);
			ground->editing = std::nullopt;
			ground->aabb = AABoundingBox();
			for (Vector3& vertex : ground->vertices) {
				// The doors are exactly at the edges of the floors
				const bool door = std::abs(vertex.x - FIRST_DOOR.x) < 1.6f && vertex.y < 16.5f;
				const bool begin = door && std::abs(vertex.z - FIRST_DOOR.z) < DOOR_DEPTH, end = door && std::abs(vertex.z - FIRST_DOOR.z - LENGTH) < DOOR_DEPTH;
				if (begin || end) vertex = Vector3(vertex.x, FIRST_DOOR.y, FIRST_DOOR.z + (end ? LENGTH : 0.0f));
				vertex = place.point(vertex);
				ground->aabb.mergePoint(vertex);
			}
			arthuritis::nameNew(kenv, ground, name);
			meshes->grounds.emplace_back(ground);
			for (const Vector3& corner : { ground->aabb.lowCorner, ground->aabb.highCorner }) {
				meshes->aabb.mergePoint(corner);
				common->boundaries.mergePoint(corner);
			}
		}

		// Zones and triggers, like the ones of the game
		for (const Zone& like : ZONES) {
			CKSector* sector = like.first ? first : second;
			const std::string title = fmt::format("{}, {} sector {}", name, like.name, (int)sector->strId);
			CKDetectorEvent* zoneEvent = arthuritis::addZone(ui, false, Vector3(0.0f, 0.0f, 0.0f), 0);
			if (!zoneEvent) continue;
			zoneEvent->dbGeometry->mgShape = place.box(like.box);
			arthuritis::nameNew(kenv, zoneEvent->dbGeometry.get(), title);
			arthuritis::nameNew(kenv, zoneEvent, title);
			if (CKTrigger* rule = arthuritis::newRule(ui, zoneEvent, "deOnEnter", 0)) {
				arthuritis::nameNew(kenv, rule, title);
				auto& act = rule->actions.emplace_back();
				act.target = sector;
				act.event = like.safety ? WAIT_FOR : LOAD;
				act.value = (uint8_t)0;
			}
		}
	}
}

std::string arthuritis::whyNoNewSector(EditorInterface& ui) { return planSector(ui).reason; }

int arthuritis::addSector(EditorInterface& ui)
{
	const Plan plan = planSector(ui);
	if (!plan.reason.empty()) return 0;
	auto& kenv = ui.kenv;
	CSGSectorRoot* oldRoot = kenv.sectorObjects[plan.last - 1].getFirst<CSGSectorRoot>();
	CKSector* first = kenv.levelObjects.getClassType<CKSector>().objects.at(plan.last)->cast<CKSector>();
	CKSector* second = emptySector(kenv);
	const int to = plan.last, number = plan.last + 1;
	const std::string name = fmt::format("new_floor_{:02}", number);

	CGround* ground = newFloor(kenv, plan.floor, plan, to, second);
	nameNew(kenv, ground, name);
	CKMeshKluster* meshes = second->meshKluster.get();
	meshes->grounds.emplace_back(ground);
	meshes->aabb = ground->aabb;
	meshes->aabb.lowCorner.y -= 1.0f;
	meshes->aabb.highCorner.y += 40.0f;
	second->boundaries = meshes->aabb;

	CSGSectorRoot* root = second->sgRoot->cast<CSGSectorRoot>();
	copyModels(kenv, oldRoot, root, to, name.c_str());
	for (CKAnyGeometry* geo = root->geometry.get(); geo; geo = geo->nextGeo.get())
		if (geo->clump && geo->clump->atomic.geometry) {
			// The original can share its model with the copy
			auto clump = std::make_shared<RwMiniClump>(*geo->clump);
			clump->atomic.geometry = std::make_shared<RwGeometry>(*clump->atomic.geometry);
			for (Vector3& vertex : clump->atomic.geometry->verts) vertex = plan.moved(vertex);
			clump->atomic.geometry->spherePos = plan.moved(clump->atomic.geometry->spherePos);
			clump->atomic.geometry->sphereRadius *= plan.scale;
			for (auto& set : clump->atomic.geometry->texSets)	// the picture keeps its size
				for (auto& corner : set) corner = { corner[0] * plan.scale, corner[1] * plan.scale };
			// A little darker or brighter than the one before, to see where one is
			for (uint32_t& color : clump->atomic.geometry->colors) {
				uint8_t* part = (uint8_t*)&color;
				if (number % 2) part[0] = (uint8_t)(part[0] * 3 / 4), part[2] = (uint8_t)std::min(255, part[2] * 5 / 4);
				else part[0] = (uint8_t)std::min(255, part[0] * 4 / 3), part[2] = (uint8_t)(part[2] * 4 / 5);
			}
			geo->clump = clump;
		}

	const Vector3 side = plan.place.way(Vector3(DOOR_HALF, 0.0f, 0.0f)), through = plan.place.way(Vector3(0.0f, 0.0f, LENGTH)), shift = plan.place.way(Vector3(-0.15f, 0.0f, 0.0f));
	openWall(plan.floor, plan.place.door - side, plan.place.door + side);
	openWall(ground, plan.place.door + through + shift - side, plan.place.door + through + shift + side);
	addTunnel(ui, plan, first, second);

	// So that the other heroes follow
	const Vector3 out = plan.place.way(Vector3(0.0f, 0.0f, 1.0f));
	const Vector3 inOld = plan.place.door - out * 3.0f, inNew = plan.place.door + through + out * 3.0f;
	if (!hasWalkingMap(kenv, inOld + Vector3(0.0f, 0.1f, 0.0f))) makeWalkingMap(ui, inOld);
	makeWalkingMap(ui, inNew);
	makeTunnelMap(ui, plan.place.door, plan.place.door + through, out);

	ui.progeocache.clear();
	ui.gndmdlcache.clear();
	ui.prepareLevelGfx();
	ui.shownSectors.resize(kenv.numSectors + 1, true);
	ui.shownSectors[number] = true;
	return number;
}
