#include "WalkingMap.h"
#include "AddThings.h"
#include "Fences.h"
#include "Terrain.h"

#include "EditorInterface.h"
#include "KEnvironment.h"
#include "CoreClasses/CKDictionary.h"
#include "CoreClasses/CKGraphical.h"
#include "CoreClasses/CKHook.h"
#include "CoreClasses/CKLogic.h"
#include "CoreClasses/CKNode.h"
#include "CoreClasses/CKService.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <map>
#include <set>
#include <vector>

using EditorUI::EditorInterface;

namespace {
	const uint8_t FREE = 1, WALL = 7;			// the values nearly all squares of the game have
	const int LARGEST = 64;						// squares per side. The largest map of the game has 90 x 74
	const float BELOW = 1.0f, ABOVE = 20.0f;	// a map is a box, blocks must stay in it while they fall or are stacked
	const float NEAR_FENCE = 0.35f;				// wide enough that nobody slips through between two squares
	const float NEAR_EDGE = 0.72f;				// the same on top of terrain
	const float HEAD_ROOM = 2.5f;				// heroes can walk below something this high
	const float STEP = 0.3f;					// a higher step is a wall
	const int TREE = 107, TREE_LIST = 100;		// category 12

	using Square = std::pair<int, int>;

	int32_t number(const CKUnknown* object, size_t at)
	{
		int32_t value;
		memcpy(&value, object->mem.data() + at, 4);
		return value;
	}

	// Every square of the search tree that the map crosses gets its number
	void listInTree(KEnvironment& kenv, CKObject* branch, uint16_t map, const std::array<int, 4>& box, std::array<float, 4> area, bool write, bool& fine)
	{
		if (area[0] >= area[2] || area[1] >= area[3] || (float)box[0] >= area[2] || (float)box[2] <= area[0] || (float)box[1] >= area[3] || (float)box[3] <= area[1])
			return;
		CKUnknown* part = branch && branch->getClassCategory() == 12 && (branch->getClassID() == TREE || branch->getClassID() == TREE_LIST) ? dynamic_cast<CKUnknown*>(branch) : nullptr;
		if (!part) {
			fine = false;
			return;
		}
		if (part->getClassID() == TREE_LIST) {
			if (part->mem.size() < 4 || part->mem.size() != 4 + 2 * (size_t)number(part, 0)) fine = false;
			else if (write) {
				const uint32_t count = number(part, 0) + 1;
				memcpy(part->mem.data(), &count, 4);
				part->mem.push_back(map & 255);
				part->mem.push_back(map >> 8);
			}
			return;
		}
		if (part->mem.size() != 24) {
			fine = false;
			return;
		}
		const float x = (float)number(part, 16), z = (float)number(part, 20);
		const std::array<std::array<float, 4>, 4> areas = { {
			{ area[0], area[1], std::min(area[2], x), std::min(area[3], z) },
			{ area[0], std::max(area[1], z), std::min(area[2], x), area[3] },
			{ std::max(area[0], x), area[1], area[2], std::min(area[3], z) },
			{ std::max(area[0], x), std::max(area[1], z), area[2], area[3] } } };
		for (int i = 0; i < 4; ++i)
			listInTree(kenv, kenv.getObjPnt((uint32_t)number(part, 4 * i)), map, box, areas[i], write, fine);
	}

	bool listMap(KEnvironment& kenv, CKSrvPathFinding* service, uint16_t map, const std::array<int, 4>& box, bool write)
	{
		const float x = (float)(int32_t)service->arQTBInts[0], z = (float)(int32_t)service->arQTBInts[1], far = std::numeric_limits<float>::infinity();
		const std::array<std::array<float, 4>, 4> areas = { { { -far, -far, x, z }, { -far, z, x, far }, { x, -far, far, z }, { x, z, far, far } } };
		bool fine = true;
		for (int i = 0; i < 4; ++i)
			listInTree(kenv, service->arQuadTreeBranches[i].get(), map, box, areas[i], write, fine);
		if (fine && write) {
			// The game does not search outside of this area
			const int middle[2] = { (int32_t)service->arQTBInts[0], (int32_t)service->arQTBInts[1] };
			for (int i = 0; i < 2; ++i)
				service->arQTBInts[2 + i] = (uint32_t)std::max({ (int32_t)service->arQTBInts[2 + i], middle[i] - box[i], box[2 + i] - middle[i] });
		}
		return fine;
	}

	// Is the middle of a square in a fence, or close to it? corners: like the walls of Fences.cpp, 2 is next to 0 and 3 is opposite
	bool inFence(const std::vector<Vector3>& corners, const Square& square)
	{
		if (corners.size() != 4) return false;
		const Vector3 start = corners[2], a = corners[0] - start, b = corners[1] - start, p = Vector3(square.first + 0.5f, start.y, square.second + 0.5f) - start;
		for (const Vector3& way : { a, b }) {
			const float length = way.len3(), along = p.dot(way) / std::max(length, 0.001f);
			if (along < -NEAR_FENCE || along > length + NEAR_FENCE) return false;
		}
		return true;
	}

	std::vector<Square> squaresOfFence(const std::vector<Vector3>& corners)
	{
		std::vector<Square> squares;
		if (corners.size() != 4) return squares;
		const auto [lowX, highX] = std::minmax({ corners[0].x, corners[1].x, corners[2].x, corners[3].x });
		const auto [lowZ, highZ] = std::minmax({ corners[0].z, corners[1].z, corners[2].z, corners[3].z });
		for (int x = (int)std::floor(lowX) - 1; x <= (int)std::floor(highX) + 1; ++x)
			for (int z = (int)std::floor(lowZ) - 1; z <= (int)std::floor(highZ) + 1; ++z)
				if (inFence(corners, { x, z })) squares.push_back({ x, z });
		return squares;
	}

	// The floor of a sector without the things that were added: they can be moved later. Sector 0: the tunnels
	std::map<Square, std::vector<float>> floorSquares(EditorInterface& ui, int sector)
	{
		std::map<Square, std::vector<float>> squares;
		CKMeshKluster* kluster = ui.kenv.getObjectList(sector - 1).getFirst<CKMeshKluster>();
		if (!kluster) return squares;
		const auto things = arthuritis::groundsOfAdded(ui.kenv);
		for (auto& ref : kluster->grounds) {
			CGround* ground = ref.get();
			if (sector == 0 && ground && !arthuritis::isAdded(ui.kenv, ground)) continue;
			if (!ground || ground->isSubclassOf<CDynamicGround>() || std::find(things.begin(), things.end(), ground) != things.end()) continue;
			for (auto& triangle : ground->triangles) {
				const Vector3 &a = ground->vertices[triangle.indices[0]], &b = ground->vertices[triangle.indices[1]], &c = ground->vertices[triangle.indices[2]];
				const float area = (b.x - a.x) * (c.z - a.z) - (c.x - a.x) * (b.z - a.z);
				if (std::abs(area) < 1e-6f) continue;	// a wall
				const auto [lowX, highX] = std::minmax({ a.x, b.x, c.x });
				const auto [lowZ, highZ] = std::minmax({ a.z, b.z, c.z });
				for (int x = (int)std::floor(lowX); x <= (int)std::floor(highX); ++x)
					for (int z = (int)std::floor(lowZ); z <= (int)std::floor(highZ); ++z) {
						const float px = x + 0.5f - a.x, pz = z + 0.5f - a.z;
						const float u = (px * (c.z - a.z) - (c.x - a.x) * pz) / area, v = ((b.x - a.x) * pz - px * (b.z - a.z)) / area;
						if (u < -1e-4f || v < -1e-4f || u + v > 1.0001f) continue;
						squares[{ x, z }].push_back(a.y + u * (b.y - a.y) + v * (c.y - a.y));
					}
			}
		}
		// No maps where a fence stands
		for (CGround* wall : things)
			if (arthuritis::isWallOfFence(ui.kenv, wall))
				for (const Square& square : squaresOfFence(wall->vertices))
					if (auto it = squares.find(square); it != squares.end())
						std::erase_if(it->second, [&](float y) { return y > wall->vertices[0].y + wall->param3 && y < wall->vertices[0].y; });
		return squares;
	}

	// A way between two maps, like the most usual ones of the game: strips of half a metre on both sides of the border
	void join(KEnvironment& kenv, CKPFGraphNode* from, CKPFGraphNode* to, const std::vector<std::pair<AABoundingBox, AABoundingBox>>& strips)
	{
		CKPFGraphTransition* way = kenv.createObject<CKPFGraphTransition>(-1);
		way->unk1 = 7;
		way->node = to;
		way->unk2 = 0x800F;
		way->x2UnkA = 0.5f;
		for (auto& [source, destination] : strips) {
			auto& door = way->doors.emplace_back();
			door.sourceBox = source;
			door.destinationBox = destination;
			door.unk = 1;
		}
		from->transitions.emplace_back(way);
	}
}

static void changeSquare(KEnvironment& kenv, const Square& square, float y, uint8_t from, uint8_t to)
{
	for (auto& map : kenv.levelObjects.getFirst<CKSrvPathFinding>()->nodes) {
		const auto &low = map->boundingBox.lowCorner, &high = map->boundingBox.highCorner;
		const float x = square.first + 0.5f, z = square.second + 0.5f;
		if (x < low.x || x >= high.x || z < low.z || z >= high.z || y < low.y || y > high.y) continue;
		const size_t at = (size_t)(z - low.z) * map->numCellsX + (size_t)(x - low.x);
		if (at < map->cells.size() && map->cells[at] == from) map->cells[at] = to;
	}
}

static bool floorUnder(EditorInterface& ui, const Square& square, float top, float& height)
{
	return arthuritis::floorAt(ui, Vector3(square.first + 0.5f, top, square.second + 0.5f), nullptr, height);
}

// The height of a ground there, and if it is too steep to walk
static bool heightOf(const CGround* ground, float x, float z, float& height, bool& steep)
{
	static const float steepest = std::cos(arthuritis::STEEPEST_WALK / 57.2957795f);
	bool found = false;
	const auto &low = ground->aabb.lowCorner, &high = ground->aabb.highCorner;
	if (x < low.x - 0.01f || x > high.x + 0.01f || z < low.z - 0.01f || z > high.z + 0.01f) return false;
	for (auto& triangle : ground->triangles) {
		const Vector3 &a = ground->vertices[triangle.indices[0]], &b = ground->vertices[triangle.indices[1]], &c = ground->vertices[triangle.indices[2]];
		const float area = (b.x - a.x) * (c.z - a.z) - (c.x - a.x) * (b.z - a.z);
		if (std::abs(area) < 1e-6f) continue;
		const float u = ((x - a.x) * (c.z - a.z) - (c.x - a.x) * (z - a.z)) / area, v = ((b.x - a.x) * (z - a.z) - (x - a.x) * (b.z - a.z)) / area;
		if (u < -1e-4f || v < -1e-4f || u + v > 1.0001f) continue;
		const float y = a.y + u * (b.y - a.y) + v * (c.y - a.y);
		if (found && y <= height) continue;
		const Vector3 up = (b - a).cross(c - a);
		found = true;
		height = y;
		steep = std::abs(up.y) < up.len3() * steepest;
	}
	return found;
}

static bool hasMaps(KEnvironment& kenv) { return kenv.version == KEnvironment::KVERSION_ARTHUR && kenv.levelObjects.getFirst<CKSrvPathFinding>(); }

// Walls for all fences and terrain. Some of them can share a square
static void addedOnMap(EditorInterface& ui)
{
	auto& kenv = ui.kenv;
	float height;
	std::map<std::string, std::vector<CGround*>> terrain;	// by the name of the piece
	for (CGround* ground : arthuritis::groundsOfAdded(kenv)) {
		if (arthuritis::isWallOfFence(kenv, ground)) {
			for (const Square& square : squaresOfFence(ground->vertices))
				if (floorUnder(ui, square, ground->vertices[0].y, height) && height > ground->vertices[0].y + ground->param3) changeSquare(kenv, square, height + 0.05f, FREE, WALL);
		}
		else if (arthuritis::isGroundOfTerrain(kenv, ground)) {
			const std::string name = kenv.getObjectName(ground);
			terrain[name.substr(0, name.find("_floor"))].push_back(ground);
		}
	}
	for (auto& [name, grounds] : terrain)
		for (auto& square : arthuritis::blockedByTerrain(ui, grounds)) changeSquare(kenv, { square.x, square.z }, square.floor + 0.05f, FREE, WALL);
}

void arthuritis::fencesOnMap(EditorInterface& ui, const std::vector<Vector3>& before)
{
	if (!hasMaps(ui.kenv)) return;
	for (const Square& square : squaresOfFence(before))
		if (float height; floorUnder(ui, square, before[0].y, height)) changeSquare(ui.kenv, square, height + 0.05f, WALL, FREE);
	addedOnMap(ui);
}

std::vector<arthuritis::BlockedSquare> arthuritis::blockedByTerrain(EditorInterface& ui, const std::vector<CGround*>& grounds)
{
	std::vector<BlockedSquare> blocked;
	if (grounds.empty() || !hasMaps(ui.kenv)) return blocked;
	float bottom = std::numeric_limits<float>::infinity();
	for (CGround* ground : grounds)
		if (!ground->triangles.empty()) bottom = std::min(bottom, ground->finiteWalls.empty() ? ground->aabb.lowCorner.y : ground->aabb.highCorner.y + ground->param3);
	// The floor the map was made for, without things that were added: some of them are high and have a top of their own
	std::vector<CGround*> floors;
	const auto things = groundsOfAdded(ui.kenv);
	const int sector = ui.kenv.getObjectSector(grounds[0]);
	if (CKMeshKluster* kluster = sector >= 0 ? ui.kenv.sectorObjects[sector].getFirst<CKMeshKluster>() : nullptr)
		for (auto& ref : kluster->grounds)
			if (CGround* other = ref.get(); other && !other->isSubclassOf<CDynamicGround>() && std::find(things.begin(), things.end(), other) == things.end()) floors.push_back(other);
	for (CGround* ground : grounds) {
		if (ground->triangles.empty()) continue;
		const auto &low = ground->aabb.lowCorner, &high = ground->aabb.highCorner;
		for (int x = (int)std::floor(low.x) - 1; x <= (int)std::floor(high.x) + 1; ++x)
			for (int z = (int)std::floor(low.z) - 1; z <= (int)std::floor(high.z) + 1; ++z) {
				const float px = x + 0.5f, pz = z + 0.5f;
				float floor = -std::numeric_limits<float>::infinity(), top = 0.0f;
				bool steep = false;
				for (CGround* other : floors)
					if (float y; heightOf(other, px, pz, y, steep) && y <= high.y + STEP) floor = std::max(floor, y);
				if (!std::isfinite(floor) || bottom - floor > HEAD_ROOM) continue;	// one can walk below it
				steep = false;
				const bool inside = heightOf(ground, px, pz, top, steep);
				if (inside && top - floor <= STEP) continue;	// flat on the floor, or below it
				bool edge = false;
				for (auto& wall : ground->finiteWalls) {
					const Vector3 &a = ground->vertices[wall.baseIndices[0]], &b = ground->vertices[wall.baseIndices[1]];
					if (std::max(a.y, b.y) - floor <= STEP || std::min(wall.heights[0], wall.heights[1]) >= -STEP) continue;
					const float dx = b.x - a.x, dz = b.z - a.z;
					const float along = std::clamp(((px - a.x) * dx + (pz - a.z) * dz) / std::max(dx * dx + dz * dz, 1e-6f), 0.0f, 1.0f);
					edge |= std::hypot(px - a.x - dx * along, pz - a.z - dz * along) < (inside ? NEAR_EDGE : NEAR_FENCE);
				}
				if (steep || edge) blocked.push_back({ x, z, floor });
			}
	}
	return blocked;
}

void arthuritis::terrainOnMap(EditorInterface& ui, const std::vector<BlockedSquare>& before)
{
	if (!hasMaps(ui.kenv)) return;
	for (auto& square : before) changeSquare(ui.kenv, { square.x, square.z }, square.floor + 0.05f, WALL, FREE);
	addedOnMap(ui);
}

bool arthuritis::hasWalkingMap(KEnvironment& kenv, const Vector3& place)
{
	CKSrvPathFinding* service = kenv.levelObjects.getFirst<CKSrvPathFinding>();
	if (!service) return false;
	for (auto& map : service->nodes) {
		const auto &low = map->boundingBox.lowCorner, &high = map->boundingBox.highCorner;
		if (place.x < low.x || place.x >= high.x || place.z < low.z || place.z >= high.z || place.y < low.y || place.y > high.y) continue;
		const size_t square = (size_t)(place.z - low.z) * map->numCellsX + (size_t)(place.x - low.x);
		if (square < map->cells.size() && map->cells[square] != WALL) return true;
	}
	return false;
}

static int makeMaps(EditorInterface& ui, const Vector3& place, int sector)
{
	using arthuritis::hasWalkingMap;
	auto& kenv = ui.kenv;
	CKSrvPathFinding* service = kenv.levelObjects.getFirst<CKSrvPathFinding>();
	if (!service || sector < 0 || kenv.version != KEnvironment::KVERSION_ARTHUR) return 0;

	// From this square to all squares that can be reached on foot
	const auto floor = floorSquares(ui, sector);
	auto heightNear = [&](Square square, float height, float reach, float& found) {
		auto it = floor.find(square);
		if (it == floor.end()) return false;
		const float* best = nullptr;
		for (const float& y : it->second)
			if (std::abs(y - height) <= reach && (!best || std::abs(y - height) < std::abs(*best - height))) best = &y;
		if (!best || hasWalkingMap(kenv, Vector3(square.first + 0.5f, *best + 0.05f, square.second + 0.5f))) return false;
		found = *best;
		return true;
	};
	const Square first = { (int)std::floor(place.x), (int)std::floor(place.z) };
	std::map<Square, float> free;
	float height;
	if (!heightNear(first, place.y, 1.5f, height)) return 0;
	free[first] = height;
	std::vector<Square> open = { first };
	while (!open.empty()) {
		const Square now = open.back();
		open.pop_back();
		const float from = free.at(now);
		for (Square next : { Square(now.first + 1, now.second), Square(now.first - 1, now.second), Square(now.first, now.second + 1), Square(now.first, now.second - 1) })
			if (!free.count(next) && heightNear(next, from, STEP, height)) {
				free[next] = height;
				open.push_back(next);
			}
	}

	int low[2] = { INT_MAX, INT_MAX }, high[2] = { INT_MIN, INT_MIN };
	for (auto& [square, y] : free) {
		low[0] = std::min(low[0], square.first), high[0] = std::max(high[0], square.first + 1);
		low[1] = std::min(low[1], square.second), high[1] = std::max(high[1], square.second + 1);
	}
	const int pieces[2] = { (high[0] - low[0] + LARGEST - 1) / LARGEST, (high[1] - low[1] + LARGEST - 1) / LARGEST };
	auto border = [&](int side, int i) { return low[side] + (high[side] - low[side]) * i / pieces[side]; };

	// First only look: nothing is changed if this level is different from what we know
	if (!listMap(kenv, service, 0, { low[0], low[1], high[0], high[1] }, false) || service->nodes.size() + (size_t)pieces[0] * pieces[1] > 0xFFFE) return 0;

	std::map<Square, CKPFGraphNode*> maps;
	for (int i = 0; i < pieces[0]; ++i)
		for (int j = 0; j < pieces[1]; ++j) {
			const std::array<int, 4> box = { border(0, i), border(1, j), border(0, i + 1), border(1, j + 1) };
			std::vector<uint8_t> cells;
			float lowest = std::numeric_limits<float>::infinity(), highest = -lowest;
			for (int z = box[1]; z < box[3]; ++z)
				for (int x = box[0]; x < box[2]; ++x) {
					auto it = free.find({ x, z });
					cells.push_back(it != free.end() ? FREE : WALL);
					if (it != free.end()) lowest = std::min(lowest, it->second), highest = std::max(highest, it->second);
				}
			if (lowest > highest) continue;	// no floor in this piece
			CKPFGraphNode* map = kenv.createObject<CKPFGraphNode>(-1);
			map->numCellsX = (uint8_t)(box[2] - box[0]);
			map->numCellsZ = (uint8_t)(box[3] - box[1]);
			map->cells = std::move(cells);
			map->boundingBox.lowCorner = Vector3((float)box[0], lowest - BELOW, (float)box[1]);
			map->boundingBox.highCorner = Vector3((float)box[2], highest + ABOVE, (float)box[3]);
			listMap(kenv, service, (uint16_t)service->nodes.size(), box, true);
			service->nodes.emplace_back(map);
			maps[{ i, j }] = map;
		}

	// Ways between neighbours, wherever both sides of the border are free
	for (auto& [at, map] : maps)
		for (int side = 0; side < 2; ++side) {
			auto other = maps.find(side == 0 ? Square(at.first + 1, at.second) : Square(at.first, at.second + 1));
			if (other == maps.end()) continue;
			const auto &a = map->boundingBox, &b = other->second->boundingBox;
			const int line = (int)(side == 0 ? b.lowCorner.x : b.lowCorner.z);
			const int start = (int)(side == 0 ? a.lowCorner.z : a.lowCorner.x), end = (int)(side == 0 ? a.highCorner.z : a.highCorner.x);
			std::vector<std::pair<AABoundingBox, AABoundingBox>> there, back;
			for (int i = start; i < end; ++i) {
				auto passable = [&](int k) {
					auto p = free.find(side == 0 ? Square(line - 1, k) : Square(k, line - 1)), q = free.find(side == 0 ? Square(line, k) : Square(k, line));
					return p != free.end() && q != free.end() && std::abs(p->second - q->second) <= STEP;
				};
				if (!passable(i)) continue;
				int last = i;
				while (last + 1 < end && passable(last + 1)) ++last;
				auto strip = [&](const AABoundingBox& box, float from, float to) {
					const float s = i + 0.5f, e = last + 0.5f;	// from the middle of the first square to the middle of the last
					AABoundingBox result;
					result.lowCorner = side == 0 ? Vector3(from, box.lowCorner.y, s) : Vector3(s, box.lowCorner.y, from);
					result.highCorner = side == 0 ? Vector3(to, box.highCorner.y, e) : Vector3(e, box.highCorner.y, to);
					return result;
				};
				const auto here = strip(a, line - 0.5f, (float)line), beyond = strip(b, (float)line, line + 0.5f);
				there.emplace_back(here, beyond);
				back.emplace_back(beyond, here);
				i = last;
			}
			if (there.empty()) continue;
			join(kenv, map, other->second, there);
			join(kenv, other->second, map, back);
		}
	return (int)maps.size();
}

int arthuritis::makeWalkingMap(EditorInterface& ui, const Vector3& place)
{
	const int sector = sectorAt(ui.kenv, place);
	const int made = sector > 0 ? makeMaps(ui, place, sector) : 0;
	if (made) addedOnMap(ui);	// terrain is not in the new maps yet
	return made;
}

int arthuritis::makeTunnelMap(EditorInterface& ui, const Vector3& first, const Vector3& second, const Vector3& out)
{
	auto& kenv = ui.kenv;
	const int made = makeMaps(ui, first + out * 1.5f, 0);
	auto* service = kenv.levelObjects.getFirst<CKSrvPathFinding>();
	auto mapAt = [&](const Vector3& place) -> CKPFGraphNode* {
		for (auto& map : service->nodes) {
			const auto &low = map->boundingBox.lowCorner, &high = map->boundingBox.highCorner;
			if (place.x < low.x || place.x >= high.x || place.z < low.z || place.z >= high.z || place.y < low.y || place.y > high.y) continue;
			const size_t square = (size_t)(place.z - low.z) * map->numCellsX + (size_t)(place.x - low.x);
			if (square < map->cells.size() && map->cells[square] != WALL) return map.get();
		}
		return nullptr;
	};
	int ways = 0;
	const Vector3 right(std::abs(out.z), 0.0f, std::abs(out.x));
	for (const Vector3& door : { first, second }) {
		// Squares of the door that are free on both sides, joined to one strip for each pair of maps
		struct Strip { CKPFGraphNode *low, *high; float from, to; };
		std::vector<Strip> strips;
		const Vector3 up(0.0f, 0.1f, 0.0f), across(right.z, 0.0f, right.x);
		for (float side = -3.5f; side < 4.0f; side += 1.0f) {
			const Vector3 middle = door + right * side + up;
			CKPFGraphNode *low = mapAt(middle - across * 0.5f), *high = mapAt(middle + across * 0.5f);
			const float at = middle.dot(right);
			if (!low || !high || low == high) continue;
			if (!strips.empty() && strips.back().low == low && strips.back().high == high && at - strips.back().to < 1.1f) strips.back().to = at;
			else strips.push_back({ low, high, at, at });
		}
		const bool alongX = right.x > 0.5f;
		const float line = door.dot(across);
		for (auto& strip : strips) {
			auto box = [&](CKPFGraphNode* map, float start, float end) {
				AABoundingBox result;
				const float low = map->boundingBox.lowCorner.y, high = map->boundingBox.highCorner.y;
				result.lowCorner = alongX ? Vector3(strip.from, low, start) : Vector3(start, low, strip.from);
				result.highCorner = alongX ? Vector3(strip.to, high, end) : Vector3(end, high, strip.to);
				return result;
			};
			const auto here = box(strip.low, line - 0.5f, line), beyond = box(strip.high, line, line + 0.5f);
			join(kenv, strip.low, strip.high, { { here, beyond } });
			join(kenv, strip.high, strip.low, { { beyond, here } });
			++ways;
		}
	}
	printf("Tunnel: %d maps, %d ways to the floors\n", made, ways);
	return made;
}

bool arthuritis::canBePushed(EditorInterface& ui, CKHook* block)
{
	const Vector3 place = block->node->getGlobalMatrix().getTranslationVector();
	auto inMiddle = [](float v) { return std::abs(v - std::floor(v) - 0.5f) < 0.01f; };
	return inMiddle(place.x) && inMiddle(place.z) && hasWalkingMap(ui.kenv, place);
}

bool arthuritis::makePushable(EditorInterface& ui, CKHook* block)
{
	Matrix place = block->node->getGlobalMatrix();
	stickToFloor(ui, block->node.get(), place);	// also puts it in the middle of a square
	ui.moveHook(block, place);
	const Vector3 position = place.getTranslationVector();
	if (hasWalkingMap(ui.kenv, position)) return true;
	float height;
	if (!floorAt(ui, position, block, height)) return false;
	makeWalkingMap(ui, Vector3(position.x, height, position.z));
	return hasWalkingMap(ui.kenv, position);
}
