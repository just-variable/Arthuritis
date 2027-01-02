#include "Matter.h"
#include "AddThings.h"
#include "AddWindow.h"
#include "Fences.h"
#include "MapWindow.h"
#include "Terrain.h"
#include "WalkingMap.h"

#include "Camera.h"
#include "EditorInterface.h"
#include "KEnvironment.h"
#include "renderer.h"
#include "rw.h"
#include "window.h"
#include "CoreClasses/CKDictionary.h"
#include "CoreClasses/CKGeometry.h"
#include "CoreClasses/CKGraphical.h"
#include "CoreClasses/CKLogic.h"
#include "CoreClasses/CKNode.h"

#include <SDL2/SDL.h>
#include <imgui/imgui.h>

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <deque>
#include <limits>
#include <set>
#include <tuple>

using namespace arthuritis;
using EditorUI::EditorInterface;

namespace {
	const float NONE = std::numeric_limits<float>::quiet_NaN();
	const float THINNEST = 0.02f;		// less matter than this is nothing
	const float SUNK = 0.05f;			// the border of a pile is so far below the ground, so that one does not see where it starts
	const float CRUMBS = 1.0f;			// cubic metres
	const float CLIFF = 1.8f;			// more than that from one point to the next is a vertical side. Sand reaches 1.73
	const float LIFT = 1.0f, DIG = 0.25f;	// metres each time, without sand
	const float FROM_SIDE = 1.5f;		// metres down in one metre: steeper than this, the picture is taken from the side
	const float SPREAD = 0.25f;			// smoothing only adds matter beside a pile where it would be at least this high
	const int PASSES = 2;				// of smoothing, each time
	const int MANY = 50000;				// corners. A model can have 65535
	const float SMALLEST = 2.0f, BIGGEST = 20.0f;	// of a ball
	const int LARGEST = 120;			// points per side
	const float FAR = 200.0f;			// of the mouse
	const float FALL = 5.0f;			// metres
	const uint32_t FALL_TIME = 250, NEXT_BALL = 200, NEXT_TOUCH = 50;	// milliseconds
	const float DEGREES = 57.2957795f;

	bool containsText(const std::string& text, const char* part)	// no matter if large or small letters
	{
		const std::string wanted = part;
		return std::search(text.begin(), text.end(), wanted.begin(), wanted.end(), [](char a, char b) { return std::tolower((unsigned char)a) == std::tolower((unsigned char)b); }) != text.end();
	}

	bool inCircle(float x, float z, float radius) { return x * x + z * z < radius * radius; }

	// Everything matter can lie on, or the mouse can point at
	std::vector<CGround*> groundsIn(KEnvironment& kenv, int sector, bool piles)
	{
		std::vector<CGround*> list;
		CKMeshKluster* meshes = sector >= 0 && sector < (int)kenv.sectorObjects.size() ? kenv.sectorObjects[sector].getFirst<CKMeshKluster>() : nullptr;
		if (!meshes) return list;
		const auto things = groundsOfAdded(kenv);
		for (auto& ref : meshes->grounds) {
			CGround* ground = ref.get();
			if (!ground || ground->isSubclassOf<CDynamicGround>()) continue;
			if (isGroundOfTerrain(kenv, ground) ? !piles && std::string_view(kenv.getObjectName(ground)).starts_with("new_pile_") : std::find(things.begin(), things.end(), ground) != things.end()) continue;
			list.push_back(ground);
		}
		return list;
	}

	// The highest ground at a place that is not higher than `most`
	float groundBelow(const std::vector<CGround*>& grounds, float x, float z, float most)
	{
		float best = NONE;
		for (CGround* ground : grounds) {
			const auto &low = ground->aabb.lowCorner, &high = ground->aabb.highCorner;
			if (x < low.x - 0.01f || x > high.x + 0.01f || z < low.z - 0.01f || z > high.z + 0.01f || low.y > most) continue;
			for (auto& triangle : ground->triangles) {
				const Vector3 &a = ground->vertices[triangle.indices[0]], &b = ground->vertices[triangle.indices[1]], &c = ground->vertices[triangle.indices[2]];
				const float area = (b.x - a.x) * (c.z - a.z) - (c.x - a.x) * (b.z - a.z);
				if (std::abs(area) < 1e-6f) continue;
				const float u = ((x - a.x) * (c.z - a.z) - (c.x - a.x) * (z - a.z)) / area, v = ((b.x - a.x) * (z - a.z) - (x - a.x) * (b.z - a.z)) / area;
				if (u < -1e-3f || v < -1e-3f || u + v > 1.002f) continue;
				const float y = a.y + u * (b.y - a.y) + v * (c.y - a.y);
				if (y <= most && !(y <= best)) best = y;
			}
		}
		return best;
	}

	// A ray from the camera to the first ground it meets
	bool rayToGround(const std::vector<CGround*>& grounds, const Vector3& start, const Vector3& way, float& distance)
	{
		bool found = false;
		for (CGround* ground : grounds)
			for (auto& triangle : ground->triangles) {
				const Vector3 a = ground->vertices[triangle.indices[0]], ab = ground->vertices[triangle.indices[1]] - a, ac = ground->vertices[triangle.indices[2]] - a;
				const Vector3 p = way.cross(ac);
				const float det = ab.dot(p);
				if (std::abs(det) < 1e-7f) continue;
				const Vector3 s = start - a, q = s.cross(ab);
				const float u = s.dot(p) / det, v = way.dot(q) / det, t = ac.dot(q) / det;
				if (u < -1e-4f || v < -1e-4f || u + v > 1.0001f || t < 0.05f || t > distance) continue;
				distance = t;
				found = true;
			}
		return found;
	}

	// Makes room, with the ground below the new points. most: how high it can be there
	void grow(Heights& h, int lowX, int lowZ, int highX, int highZ, const std::vector<CGround*>& grounds, float most)
	{
		if (h.width) lowX = std::min(lowX, h.x), lowZ = std::min(lowZ, h.z), highX = std::max(highX, h.x + h.width - 1), highZ = std::max(highZ, h.z + h.depth - 1);
		if (h.width && lowX == h.x && lowZ == h.z && highX == h.x + h.width - 1 && highZ == h.z + h.depth - 1) return;
		Heights big;
		big.x = lowX, big.z = lowZ, big.width = highX - lowX + 1, big.depth = highZ - lowZ + 1;
		big.top.resize((size_t)big.width * big.depth, NONE);
		big.base.resize(big.top.size(), NONE);
		big.slide.resize(big.top.size(), 0);
		big.joined.resize(big.top.size(), 0);
		big.look.resize(big.top.size(), 0);
		big.side.resize(big.top.size(), 0);
		big.looks = h.looks;
		for (int z = lowZ; z <= highZ; ++z)
			for (int x = lowX; x <= highX; ++x) {
				const size_t i = big.at(x, z);
				if (h.contains(x, z)) big.top[i] = h.top[h.at(x, z)], big.base[i] = h.base[h.at(x, z)], big.slide[i] = h.slide[h.at(x, z)], big.joined[i] = h.joined[h.at(x, z)], big.look[i] = h.look[h.at(x, z)], big.side[i] = h.side[h.at(x, z)];
				else big.top[i] = big.base[i] = groundBelow(grounds, (float)x, (float)z, most);
			}
		h = std::move(big);
	}

	uint16_t lookNumber(Heights& h, const TerrainPicture& picture)
	{
		const size_t at = std::find(h.looks.begin(), h.looks.end(), picture) - h.looks.begin();
		if (at == h.looks.size()) h.looks.push_back(picture);
		return (uint16_t)at;
	}

	bool isUpright(const Vector3& a, const Vector3& b, const Vector3& c)
	{
		const Vector3 up = (b - a).cross(c - a);
		return std::abs(up.y) <= 1e-3f * up.len3();
	}

	// What the squares are painted with
	void readLooks(Heights& h, CNode* pile, const RwGeometry& model, const std::vector<Vector3>& corners)
	{
		h.look.assign(h.top.size(), 0);
		h.side.assign(h.top.size(), 0);
		std::vector<uint16_t> looks;
		for (auto& part : partsOfTerrain(pile)) looks.push_back(lookNumber(h, part.picture));
		if (h.looks.size() == 1) return;
		std::vector<uint8_t> hasSide(h.top.size(), 0);
		for (auto& triangle : model.tris) {
			const Vector3 &a = corners[triangle.indices[0]], &b = corners[triangle.indices[1]], &c = corners[triangle.indices[2]], middle = (a + b + c) * (1.0f / 3.0f);
			const int x = (int)std::floor(middle.x), z = (int)std::floor(middle.z);
			if (!h.contains(x, z)) continue;
			const bool side = isUpright(a, b, c);
			(side ? h.side : h.look)[h.at(x, z)] = looks.at(triangle.materialId);
			if (side) hasSide[h.at(x, z)] = 1;
		}
		for (size_t i = 0; i < h.side.size(); ++i) if (!hasSide[i]) h.side[i] = h.look[i];
	}

	// The vertical sides of a model are where two points next to each other are not joined
	void readJoined(Heights& h, const RwGeometry& model, const std::vector<Vector3>& corners)
	{
		h.joined.assign(h.top.size(), 3);
		const float NEAR = 0.01f;
		for (auto& triangle : model.tris) {
			const Vector3 &a = corners[triangle.indices[0]], &b = corners[triangle.indices[1]], &c = corners[triangle.indices[2]];
			const Vector3 up = (b - a).cross(c - a);
			if (std::abs(up.y) > 1e-3f * up.len3() || up.len3() < 1e-6f) continue;
			// Seen from above it is a line
			Vector3 p = a, q = b;
			for (auto& [s, t] : { std::pair(b, c), std::pair(c, a) })
				if (std::hypot(s.x - t.x, s.z - t.z) > std::hypot(p.x - q.x, p.z - q.z)) p = s, q = t;
			const auto [lowX, highX] = std::minmax(p.x, q.x);
			const auto [lowZ, highZ] = std::minmax(p.z, q.z);
			for (int z = (int)std::ceil(lowZ - NEAR); z <= (int)std::floor(highZ + NEAR); ++z) {	// it crosses these lines of the grid
				const float t = highZ - lowZ > NEAR ? std::clamp((z - p.z) / (q.z - p.z), 0.0f, 1.0f) : 0.0f;
				const int x = (int)std::floor(p.x + (q.x - p.x) * t);
				if (h.contains(x, z)) h.joined[h.at(x, z)] &= ~1;
			}
			for (int x = (int)std::ceil(lowX - NEAR); x <= (int)std::floor(highX + NEAR); ++x) {
				const float t = highX - lowX > NEAR ? std::clamp((x - p.x) / (q.x - p.x), 0.0f, 1.0f) : 0.0f;
				const int z = (int)std::floor(p.z + (q.z - p.z) * t);
				if (h.contains(x, z)) h.joined[h.at(x, z)] &= ~2;
			}
		}
	}

	// From this point to its four neighbours
	void join(Heights& h, int x, int z, const Heights& old)
	{
		auto one = [&](int px, int pz, int bit) {
			if (!h.contains(px, pz)) return;
			const size_t i = h.at(px, pz), next = bit == 1 ? i + 1 : i + h.width;
			// The texture of a vertical side stays on the slope
			if (!(h.joined[i] & bit) && h.contains(px + (bit == 1), pz + (bit == 2)) && std::abs(old.top[i] - old.top[next]) > CLIFF) {
				h.look[i] = old.side[i];
				if (const int qx = px - (bit == 2), qz = pz - (bit == 1); h.contains(qx, qz)) h.look[h.at(qx, qz)] = old.side[h.at(qx, qz)];
			}
			h.joined[i] |= bit;
		};
		one(x, z, 1), one(x, z, 2), one(x - 1, z, 1), one(x, z - 1, 2);
	}

	// Some points were raised or lowered as a whole: vertical sides can only be at their border
	void splitBorder(Heights& h, const std::vector<std::pair<int, int>>& points)
	{
		std::vector<uint8_t> moved(h.top.size(), 0);
		for (auto& [x, z] : points) moved[h.at(x, z)] = 1;
		for (auto& [x, z] : points) {
			const size_t i = h.at(x, z);
			if (x + 1 < h.x + h.width && !moved[i + 1]) h.joined[i] &= ~1;
			if (x > h.x && !moved[i - 1]) h.joined[i - 1] &= ~1;
			if (z + 1 < h.z + h.depth && !moved[i + h.width]) h.joined[i] &= ~2;
			if (z > h.z && !moved[i - h.width]) h.joined[i - h.width] &= ~2;
		}
	}

	// The heights of a model in the level, which can also have been moved or turned
	Heights readPile(CNode* pile, const std::vector<CGround*>& grounds)
	{
		Heights h;
		const auto clump = modelOfTerrain(pile);
		if (!clump || clump->atomic.geometry->verts.empty()) return h;
		const RwGeometry& model = *clump->atomic.geometry;
		const Matrix place = pile->getGlobalMatrix();
		std::vector<Vector3> corners;
		AABoundingBox box;
		for (const Vector3& corner : model.verts) corners.push_back(corner.transform(place)), box.mergePoint(corners.back());
		h.x = (int)std::floor(box.lowCorner.x), h.z = (int)std::floor(box.lowCorner.z);
		h.width = (int)std::ceil(box.highCorner.x) - h.x + 1, h.depth = (int)std::ceil(box.highCorner.z) - h.z + 1;
		h.top.resize((size_t)h.width * h.depth, NONE);
		h.base.resize(h.top.size(), NONE);
		h.slide.resize(h.top.size(), 0);
		for (size_t i = 0; i < corners.size() && i < model.colors.size(); ++i) {
			const int x = (int)std::lround(corners[i].x), z = (int)std::lround(corners[i].z);
			if (slidesDown(model.colors[i]) && std::abs(corners[i].x - x) < 0.25f && std::abs(corners[i].z - z) < 0.25f && h.contains(x, z)) h.slide[h.at(x, z)] = 1;
		}
		readJoined(h, model, corners);
		readLooks(h, pile, model, corners);
		const float EDGE = 2e-3f;
		for (auto& triangle : model.tris) {
			const Vector3 &a = corners[triangle.indices[0]], &b = corners[triangle.indices[1]], &c = corners[triangle.indices[2]];
			const float area = (b.x - a.x) * (c.z - a.z) - (c.x - a.x) * (b.z - a.z);
			if (std::abs(area) < 1e-6f) continue;
			const auto [lowX, highX] = std::minmax({ a.x, b.x, c.x });
			const auto [lowZ, highZ] = std::minmax({ a.z, b.z, c.z });
			for (int z = (int)std::ceil(lowZ - EDGE); z <= (int)std::floor(highZ + EDGE); ++z)
				for (int x = (int)std::ceil(lowX - EDGE); x <= (int)std::floor(highX + EDGE); ++x) {
					if (!h.contains(x, z)) continue;
					const float u = ((x - a.x) * (c.z - a.z) - (c.x - a.x) * (z - a.z)) / area, v = ((b.x - a.x) * (z - a.z) - (x - a.x) * (b.z - a.z)) / area;
					if (u < -EDGE || v < -EDGE || u + v > 1.0f + EDGE) continue;
					const float y = a.y + u * (b.y - a.y) + v * (c.y - a.y);
					float& top = h.top[h.at(x, z)];
					if (!(top >= y)) top = y;
				}
		}
		// A pile that was lifted comes down again
		float gap = std::numeric_limits<float>::infinity();
		for (const Vector3& corner : corners)	// not the points of the grid: a tower has none at its foot
			if (const float below = groundBelow(grounds, corner.x, corner.z, corner.y + 2.0f * SUNK); !std::isnan(below)) gap = std::min(gap, corner.y - below);
		if (!std::isfinite(gap) || gap < 2.0f * SUNK) gap = 0.0f;
		for (int z = h.z; z < h.z + h.depth; ++z)
			for (int x = h.x; x < h.x + h.width; ++x) {
				const size_t i = h.at(x, z);
				h.top[i] -= gap;
				h.base[i] = groundBelow(grounds, (float)x, (float)z, std::isnan(h.top[i]) ? box.highCorner.y : h.top[i] + 2.0f * SUNK);
				if (!(h.top[i] > h.base[i] + THINNEST)) h.top[i] = h.base[i];
			}
		return h;
	}

	// The same heights as a flat ground. It has corners anywhere, so its sides move by up to half a metre. Empty if it cannot be a hill:
	// matter always goes down to the floor
	Heights readGround(KEnvironment& kenv, CNode* node, int sector)
	{
		const auto clump = modelOfTerrain(node);
		const auto own = groundsOfTerrain(kenv, node);
		auto without = [&](std::vector<CGround*> list) {
			std::erase_if(list, [&](CGround* ground) { return std::find(own.begin(), own.end(), ground) != own.end(); });
			return list;
		};
		const auto floors = without(groundsIn(kenv, sector, false)), all = without(groundsIn(kenv, sector, true));
		const RwGeometry& model = *clump->atomic.geometry;
		const Matrix place = node->getGlobalMatrix();
		std::vector<Vector3> corners;
		AABoundingBox box;
		for (const Vector3& corner : model.verts) corners.push_back(corner.transform(place)), box.mergePoint(corners.back());
		Heights h;
		h.x = (int)std::floor(box.lowCorner.x) - 1, h.z = (int)std::floor(box.lowCorner.z) - 1;
		h.width = (int)std::ceil(box.highCorner.x) - h.x + 2, h.depth = (int)std::ceil(box.highCorner.z) - h.z + 2;
		if (h.width > LARGEST || h.depth > LARGEST) return Heights();
		h.top.resize((size_t)h.width * h.depth, NONE);
		h.base.resize(h.top.size(), NONE);
		h.slide.resize(h.top.size(), 0);
		h.joined.resize(h.top.size(), 3);
		h.look.resize(h.top.size(), 0);
		h.side.resize(h.top.size(), 0);
		// The sides keep their textures: 0 to high x, 1 high z, 2 low x, 3 low z of the ground itself, 4 the top
		uint16_t looks[5] = {};
		AABoundingBox own_box;
		for (const Vector3& corner : model.verts) own_box.mergePoint(corner);
		const auto parts = partsOfTerrain(node);
		for (auto& triangle : model.tris) {
			const Vector3 up = (model.verts[triangle.indices[0]] - model.verts[triangle.indices[1]]).cross(model.verts[triangle.indices[2]] - model.verts[triangle.indices[1]]).normal();
			const int which = up.y > 0.9f ? 4 : up.x > 0.9f ? 0 : up.z > 0.9f ? 1 : up.x < -0.9f ? 2 : up.z < -0.9f ? 3 : -1;
			if (which != -1) looks[which] = lookNumber(h, parts.at(triangle.materialId).picture);
		}
		Matrix whole = place;	// the game keeps other things in the last column
		whole._14 = whole._24 = whole._34 = 0.0f, whole._44 = 1.0f;
		const Matrix back = whole.getInverse4x4();
		const bool slides = !model.colors.empty() && slidesDown(model.colors[0]);	// its top
		const float ASIDE = 0.003f;	// so that a side right on the grid does not count twice
		const float HOLLOW = 1.0f;	// less than this below it is filled
		std::vector<std::pair<int, int>> points;
		for (int z = h.z; z < h.z + h.depth; ++z)
			for (int x = h.x; x < h.x + h.width; ++x) {
				const size_t i = h.at(x, z);
				const Vector3 inside = Vector3(x + 0.5f, (box.lowCorner.y + box.highCorner.y) * 0.5f, z + 0.5f).transform(back);
				const float partX = inside.x / std::max(own_box.highCorner.x, 0.1f), partZ = inside.z / std::max(own_box.highCorner.z, 0.1f);
				h.look[i] = looks[4];
				h.side[i] = looks[std::abs(partX) >= std::abs(partZ) ? partX > 0.0f ? 0 : 2 : partZ > 0.0f ? 1 : 3];
				float top = NONE, bottom = NONE;
				for (auto& triangle : model.tris) {
					const Vector3 &a = corners[triangle.indices[0]], &b = corners[triangle.indices[1]], &c = corners[triangle.indices[2]];
					const float area = (b.x - a.x) * (c.z - a.z) - (c.x - a.x) * (b.z - a.z), px = x + ASIDE - a.x, pz = z + ASIDE - a.z;
					if (std::abs(area) < 1e-4f) continue;
					const float u = (px * (c.z - a.z) - (c.x - a.x) * pz) / area, v = ((b.x - a.x) * pz - px * (b.z - a.z)) / area;
					if (u < -1e-5f || v < -1e-5f || u + v > 1.00001f) continue;
					const float y = a.y + u * (b.y - a.y) + v * (c.y - a.y);
					top = std::fmax(top, y), bottom = std::fmin(bottom, y);
				}
				const float most = std::isnan(top) ? box.highCorner.y : top + 2.0f * SUNK;
				h.top[i] = h.base[i] = groundBelow(floors, (float)x, (float)z, most);
				if (std::isnan(top)) continue;
				if (const float below = groundBelow(all, (float)x, (float)z, most); std::isnan(h.base[i]) || !(bottom - below < HOLLOW)) return Heights();
				if (top > h.base[i] + THINNEST) h.top[i] = top, h.slide[i] = slides;
				points.push_back({ x, z });
			}
		splitBorder(h, points);
		return h;
	}

	// Matter slides to the lowest neighbour until no side is too steep. open: points that have changed
	void slide(Heights& h, std::vector<std::pair<int, int>> changed, float steepest, const std::vector<CGround*>& grounds, float most)
	{
		const float slope = std::tan(steepest / DEGREES);
		// Every point waits only once
		std::deque<std::pair<int, int>> open;
		std::vector<uint8_t> waits(h.top.size(), 0);
		auto look = [&](int px, int pz) {
			if (!h.contains(px, pz)) return;
			if (uint8_t& one = waits[h.at(px, pz)]; !one) one = 1, open.push_back({ px, pz });
		};
		for (auto& [px, pz] : changed) look(px, pz);
		for (int steps = 0; !open.empty() && steps < 1000000; ++steps) {
			const auto [x, z] = open.front();
			open.pop_front();
			waits[h.at(x, z)] = 0;
			if ((x <= h.x || z <= h.z || x >= h.x + h.width - 1 || z >= h.z + h.depth - 1) && h.matter(h.at(x, z)) > THINNEST) {
				grow(h, x <= h.x ? h.x - 8 : h.x, z <= h.z ? h.z - 8 : h.z, x >= h.x + h.width - 1 ? x + 8 : x, z >= h.z + h.depth - 1 ? z + 8 : z, grounds, most);
				waits.assign(h.top.size(), 0);
				for (auto& [px, pz] : open) waits[h.at(px, pz)] = 1;
			}
			const size_t i = h.at(x, z);
			const float matter = h.matter(i);
			auto at = [&](int dx, int dz) { return h.contains(x + dx, z + dz) ? h.top[h.at(x + dx, z + dz)] : NONE; };
			// Two gentle sides next to each other make a steeper corner: each of them only gets its share
			auto share = [&](float side, float other) { return side > 0.0f && other > 0.0f ? slope * side / std::hypot(side, other) : slope; };
			{	// seen from below: the higher neighbour slides down to here
				const float east = std::fmax(at(1, 0), at(-1, 0)) - h.top[i], north = std::fmax(at(0, 1), at(0, -1)) - h.top[i];
				const bool alongX = !(east < north);
				const float side = alongX ? east : north, over = side - share(side, alongX ? north : east);
				if (over > 0.01f) {
					const int sign = alongX ? (at(1, 0) >= h.top[i] + side - 1e-4f ? 1 : -1) : (at(0, 1) >= h.top[i] + side - 1e-4f ? 1 : -1);
					const int px = alongX ? x + sign : x, pz = alongX ? z : z + sign;
					const size_t j = h.at(px, pz);
					if (const float moved = std::min(h.matter(j), over * 0.5f); moved > 0.0f) {
						h.top[j] -= moved;
						h.top[i] += moved;
						look(x, z);
						for (int dz = -1; dz <= 1; ++dz)
							for (int dx = -1; dx <= 1; ++dx) look(px + dx, pz + dz);
						continue;
					}
				}
			}
			if (matter <= 0.0f) continue;
			const float east = h.top[i] - std::fmin(at(1, 0), at(-1, 0)), north = h.top[i] - std::fmin(at(0, 1), at(0, -1));
			float worst = 0.01f;
			std::pair<int, int> to;
			for (int dz = -1; dz <= 1; ++dz)
				for (int dx = -1; dx <= 1; ++dx) {
					if ((!dx && !dz) || !h.contains(x + dx, z + dz)) continue;
					const float over = h.top[i] - h.top[h.at(x + dx, z + dz)] - (dx && dz ? slope * 1.41421356f : dx ? share(east, north) : share(north, east));	// never true without a ground
					if (over > worst) worst = over, to = { x + dx, z + dz };
				}
			if (worst <= 0.01f) continue;
			const float moved = std::min(matter, worst * 0.5f);
			h.top[i] -= moved;
			h.top[h.at(to.first, to.second)] += moved;
			look(x, z);
			look(to.first, to.second);
			for (int dz = -1; dz <= 1; ++dz)	// those above it can slide now
				for (int dx = -1; dx <= 1; ++dx)
					if (dx || dz) look(x + dx, z + dz);
		}
	}

	// One corner of the surface at every point of the grid. Where the height changes very much between two points, there is a vertical side
	// in the middle between them: the corners at the grid stay, so that the heights can still be read from the model
	TerrainShape shapeOf(const Heights& h)
	{
		TerrainShape shape;
		shape.looks = h.looks;
		int look = 0;	// of the square
		std::vector<int> numbers(h.top.size() * h.looks.size(), -1);
		auto full = [&](size_t i) { return h.matter(i) > THINNEST; };
		auto heightAt = [&](size_t i) { return full(i) ? h.top[i] : h.base[i] - SUNK; };
		// Never joined: the edge of a floor, and matter beside something higher
		auto isCliff = [&](size_t i, size_t j) {
			if (!(std::abs(heightAt(i) - heightAt(j)) > CLIFF)) return false;
			const size_t first = std::min(i, j);
			const bool joined = h.joined[first] & (std::max(i, j) - first == 1 ? 1 : 2);
			return !joined || !full(heightAt(i) > heightAt(j) ? i : j) || std::abs(h.base[i] - h.base[j]) > CLIFF;
		};
		auto surface = [&](int x, int z, size_t from) {
			if (!h.contains(x, z)) return h.top[from];
			const size_t i = h.at(x, z);
			return std::isnan(h.top[i]) || isCliff(i, from) ? h.top[from] : h.top[i];
		};
		const Vector3 sun = Vector3(0.4f, 1.0f, 0.3f).normal();
		auto lightOf = [&](const Vector3& up) { return std::clamp(0.1f + 0.9f * up.dot(sun) / sun.y, 0.25f, 1.2f); };	// the floor has 1
		auto corner = [&](const Vector3& place, float light, bool slide, float pictureX, float pictureZ) {
			shape.corners.push_back(place);
			shape.light.push_back(light);
			shape.slide.push_back(slide);
			shape.look.push_back((uint16_t)look);
			shape.picture.push_back({ pictureX, pictureZ });
			return (uint16_t)(shape.corners.size() - 1);
		};
		auto number = [&](int x, int z) {
			const size_t i = h.at(x, z);
			int& own = numbers[i * h.looks.size() + look];
			if (own != -1) return (uint16_t)own;
			const Vector3 up = Vector3(surface(x - 1, z, i) - surface(x + 1, z, i), 2.0f, surface(x, z - 1, i) - surface(x, z + 1, i)).normal();
			return (uint16_t)(own = corner(Vector3((float)x, heightAt(i), (float)z), lightOf(up), i < h.slide.size() && h.slide[i], (float)x, (float)z));
		};
		// In the middle between two points, as high as one of them
		std::map<std::array<int, 5>, uint16_t> middles;
		auto middle = [&](int x, int z, int otherX, int otherZ) {
			auto [it, isNew] = middles.try_emplace({ x, z, otherX, otherZ, look }, (uint16_t)0);
			if (isNew) {
				const uint16_t like = number(x, z);
				const float px = (x + otherX) * 0.5f, pz = (z + otherZ) * 0.5f;
				it->second = corner(Vector3(px, shape.corners[like].y, pz), shape.light[like], shape.slide[like], px, pz);
			}
			return it->second;
		};
		auto triangle = [&](uint16_t a, uint16_t b, uint16_t c) {
			if (a != b && b != c && a != c) shape.triangles.push_back({ a, b, c });
		};
		float ground = std::numeric_limits<float>::infinity();
		for (float y : h.base) if (!std::isnan(y)) ground = std::min(ground, y);

		// On steep parts the picture is taken from one of eight sides, or it would be stretched. Like on vertical sides, it goes down from the edge
		std::map<std::pair<uint16_t, int>, uint16_t> steepCorners;
		auto directionOf = [&](float slopeX, float slopeZ) {
			if (std::hypot(slopeX, slopeZ) <= FROM_SIDE || (int)shape.corners.size() >= MANY) return -1;
			return ((int)std::lround(std::atan2(slopeZ, slopeX) / 0.78539816f) + 8) % 8;
		};
		auto fromSide = [&](uint16_t like, int direction) {
			if (direction == -1) return like;
			auto [it, isNew] = steepCorners.try_emplace({ like, direction }, (uint16_t)0);
			if (isNew) {
				const float outX = std::cos(direction * 0.78539816f), outZ = std::sin(direction * 0.78539816f);
				const Vector3 place = shape.corners[like];
				const float y = place.y - ground, along = place.z * outX - place.x * outZ;
				it->second = corner(place, shape.light[like], shape.slide[like], -outZ * along - outX * y, outX * along - outZ * y);
			}
			return it->second;
		};
		auto ownTriangle = [&](uint16_t a, uint16_t b, uint16_t c) {	// each has a slope of its own
			const Vector3 up = (shape.corners[b] - shape.corners[a]).cross(shape.corners[c] - shape.corners[a]);
			const int direction = std::abs(up.y) > 1e-6f ? directionOf(up.x / up.y, up.z / up.y) : -1;
			triangle(fromSide(a, direction), fromSide(b, direction), fromSide(c, direction));
		};

		// A vertical side from p to q between two parts of the surface. It is seen from the lower one. way: from the first part to the second
		struct End { float x, z, first, second; };
		auto side = [&](End p, End q, const Vector3& way) {
			auto one = [&](const End& p, const End& q) {
				const bool down = p.first + q.first > p.second + q.second;	// the first part is higher
				Vector3 out = Vector3(q.z - p.z, 0.0f, p.x - q.x);
				if (out.len3() < 1e-5f) return;
				out = out.normal();
				if (out.dot(way) * (down ? 1.0f : -1.0f) < 0.0f) out = out * -1.0f;
				const float light = lightOf(out);
				auto at = [&](const End& e, float y) { return corner(Vector3(e.x, y, e.z), light, false, e.x - out.x * (y - ground), e.z - out.z * (y - ground)); };
				const uint16_t pl = at(p, std::min(p.first, p.second)), ql = at(q, std::min(q.first, q.second)), qh = at(q, std::max(q.first, q.second)), ph = at(p, std::max(p.first, p.second));
				const bool turned = Vector3(q.x - p.x, 0.0f, q.z - p.z).cross(Vector3(0.0f, 1.0f, 0.0f)).dot(out) < 0.0f;
				auto add = [&](uint16_t a, uint16_t b, uint16_t c) {
					if ((shape.corners[b] - shape.corners[a]).cross(shape.corners[c] - shape.corners[a]).len3() < 1e-4f) return;
					turned ? triangle(a, c, b) : triangle(a, b, c);
				};
				add(pl, ql, qh);
				add(pl, qh, ph);
			};
			const float dp = p.first - p.second, dq = q.first - q.second;
			if (dp * dq < 0.0f) {	// the other part gets higher on the way
				const float t = dp / (dp - dq), y = p.first + (q.first - p.first) * t;
				const End cross = { p.x + (q.x - p.x) * t, p.z + (q.z - p.z) * t, y, y };
				one(p, cross);
				one(cross, q);
			}
			else one(p, q);
		};

		static const int dx[4] = { 0, 1, 1, 0 }, dz[4] = { 0, 0, 1, 1 };
		for (int z = h.z; z < h.z + h.depth - 1; ++z)
			for (int x = h.x; x < h.x + h.width - 1; ++x) {
				const size_t c[4] = { h.at(x, z), h.at(x + 1, z), h.at(x + 1, z + 1), h.at(x, z + 1) };
				if (std::any_of(c, c + 4, [&](size_t i) { return std::isnan(h.base[i]); })) continue;
				if (std::none_of(c, c + 4, full)) continue;
				look = h.look[c[0]];
				std::vector<int> cliffs;	// i: between corner i and the next one
				if ((int)shape.corners.size() < MANY)
					for (int i = 0; i < 4; ++i) if (isCliff(c[i], c[(i + 1) % 4])) cliffs.push_back(i);
				if (cliffs.empty()) {
					const float slopeX = (heightAt(c[0]) + heightAt(c[3]) - heightAt(c[1]) - heightAt(c[2])) * 0.5f, slopeZ = (heightAt(c[0]) + heightAt(c[1]) - heightAt(c[2]) - heightAt(c[3])) * 0.5f;
					const int direction = directionOf(slopeX, slopeZ);
					auto add = [&](int p, int q, int r) {
						if (!full(c[p]) && !full(c[q]) && !full(c[r])) return;
						const uint16_t t[3] = { number(x + dx[p], z + dz[p]), number(x + dx[q], z + dz[q]), number(x + dx[r], z + dz[r]) };
						direction == -1 ? ownTriangle(t[0], t[1], t[2]) : triangle(fromSide(t[0], direction), fromSide(t[1], direction), fromSide(t[2], direction));
					};
					// Along the flatter of the two diagonals
					if (std::abs(h.top[c[0]] - h.top[c[2]]) <= std::abs(h.top[c[1]] - h.top[c[3]])) add(0, 2, 1), add(0, 3, 2);
					else add(0, 3, 1), add(1, 3, 2);
					continue;
				}

				// From one vertical side to the next, all corners belong to the same part
				struct Part { std::vector<uint16_t> border; float height = 0.0f; bool full = false; int center = -1; };
				std::vector<Part> parts(cliffs.size());
				int partOf[4] = {};
				for (size_t n = 0; n < cliffs.size(); ++n) {
					Part& part = parts[n];
					const int first = cliffs[n], last = cliffs[(n + 1) % cliffs.size()];
					const int start = (first + 1) % 4, count = (last - start + 4) % 4 + 1;
					for (int k = 0; k < count; ++k) {
						const int i = (start + k) % 4;
						partOf[i] = (int)n;
						part.full |= full(c[i]);
						part.height += heightAt(c[i]) / count;
					}
					if (!part.full) continue;
					part.border.push_back(middle(x + dx[start], z + dz[start], x + dx[first], z + dz[first]));
					for (int k = 0; k < count; ++k) part.border.push_back(number(x + dx[(start + k) % 4], z + dz[(start + k) % 4]));
					const int next = (last + 1) % 4;
					part.border.push_back(middle(x + dx[last], z + dz[last], x + dx[next], z + dz[next]));
				}
				const bool straight = cliffs.size() == 2;	// one line through the square, otherwise they meet in the middle
				for (Part& part : parts) {
					if (!part.full) continue;
					const auto& b = part.border;
					if (straight) {
						const size_t from = b.size() / 2;
						for (size_t k = 1; k + 1 < b.size(); ++k) ownTriangle(b[from], b[(from + k + 1) % b.size()], b[(from + k) % b.size()]);
					}
					else {
						const uint16_t center = corner(Vector3(x + 0.5f, part.height, z + 0.5f), shape.light[b[1]], shape.slide[b[1]], x + 0.5f, z + 0.5f);
						for (size_t k = 0; k + 1 < b.size(); ++k) ownTriangle(center, b[k + 1], b[k]);
					}
				}
				look = h.side[c[0]];
				auto endAt = [&](int i, int first, int second) {	// corner `first` belongs to the first part
					return End{ x + (dx[i] + dx[(i + 1) % 4]) * 0.5f, z + (dz[i] + dz[(i + 1) % 4]) * 0.5f, heightAt(c[first]), heightAt(c[second]) };
				};
				for (size_t n = 0; n < (straight ? 1 : cliffs.size()); ++n) {
					const int i = cliffs[n], j = (i + 1) % 4;
					const Part &first = parts[partOf[i]], &second = parts[partOf[j]];
					if (!(heightAt(c[i]) > heightAt(c[j]) ? first : second).full) continue;	// the side of something else
					const Vector3 way((float)(dx[j] - dx[i]), 0.0f, (float)(dz[j] - dz[i]));
					const int k = cliffs[straight ? 1 : n];
					side(endAt(i, i, j), straight ? endAt(k, (k + 1) % 4, k) : End{ x + 0.5f, z + 0.5f, first.height, second.height }, way);
				}
			}
		return shape;
	}

	// Is this place on a vertical side, and not at its edge?
	bool onUprightSide(CNode* pile, const Vector3& place)
	{
		const auto clump = modelOfTerrain(pile);
		if (!clump) return false;
		const RwGeometry& model = *clump->atomic.geometry;
		const Matrix at = pile->getGlobalMatrix();
		bool side = false;
		for (auto& triangle : model.tris) {
			const Vector3 a = model.verts[triangle.indices[0]].transform(at), b = model.verts[triangle.indices[1]].transform(at), c = model.verts[triangle.indices[2]].transform(at), p = place - a, up = (b - a).cross(c - a);
			const float area = up.dot(up);
			if (area < 1e-8f || std::abs(p.dot(up)) > 0.02f * std::sqrt(area)) continue;
			const float u = p.cross(c - a).dot(up) / area, v = (b - a).cross(p).dot(up) / area;
			if (u < -1e-3f || v < -1e-3f || u + v > 1.001f) continue;
			if (!isUpright(a, b, c)) return false;
			side = true;
		}
		return side;
	}

	// Only what one points at: the vertical sides, or everything else. Returns true if something changed
	bool paintLook(Heights& h, const TerrainPicture& picture, const Vector3& place, float radius, bool sides)
	{
		const uint16_t look = lookNumber(h, picture);
		bool changed = false;
		for (int z = h.z; z < h.z + h.depth - 1; ++z)
			for (int x = h.x; x < h.x + h.width - 1; ++x) {
				if (!inCircle(x + 0.5f - place.x, z + 0.5f - place.z, radius)) continue;
				const size_t c[4] = { h.at(x, z), h.at(x + 1, z), h.at(x + 1, z + 1), h.at(x, z + 1) };
				float low = std::numeric_limits<float>::infinity(), high = -low;
				bool any = false, cliff = false, near = false;
				for (int i = 0; i < 4; ++i) {
					const float y = h.top[c[i]], next = h.top[c[(i + 1) % 4]];
					if (std::isnan(y)) continue;
					low = std::min(low, y), high = std::max(high, y);
					if (h.matter(c[i]) > THINNEST) any = true, near |= std::abs(y - place.y) < radius;
					const size_t first = std::min(c[i], c[(i + 1) % 4]);
					cliff |= std::abs(y - next) > CLIFF && !(h.joined[first] & (i % 2 ? 2 : 1));
				}
				if (!any) continue;
				const bool between = low < place.y + radius && high > place.y - radius;
				if (sides ? !cliff || !between : !(near || !cliff && between)) continue;
				auto set = [&](uint16_t& one) { if (one != look) one = look, changed = true; };
				if (sides) set(h.side[c[0]]);
				else {
					set(h.look[c[0]]);
					if (!cliff) h.side[c[0]] = look;
				}
			}
		return changed;
	}

	// Without these the matter of a steep side has no place to go. Only a little more than the circle
	void roomToSpread(Heights& h, const Vector3& place, float radius, const std::vector<CGround*>& grounds)
	{
		float highest = -std::numeric_limits<float>::infinity();
		for (int z = h.z; z < h.z + h.depth; ++z)
			for (int x = h.x; x < h.x + h.width; ++x)
				if (const size_t i = h.at(x, z); inCircle(x - place.x, z - place.z, radius + 2.0f) && h.matter(i) > THINNEST) highest = std::max(highest, h.base[i]);
		if (!std::isfinite(highest)) return;
		const int lowX = std::min(h.x, (int)std::floor(place.x - radius) - 1), highX = std::max(h.x + h.width - 1, (int)std::ceil(place.x + radius) + 1);
		const int lowZ = std::min(h.z, (int)std::floor(place.z - radius) - 1), highZ = std::max(h.z + h.depth - 1, (int)std::ceil(place.z + radius) + 1);
		if (highX - lowX < LARGEST && highZ - lowZ < LARGEST) grow(h, lowX, lowZ, highX, highZ, grounds, highest + 1.5f);
	}

	void smooth(Heights& h, const std::vector<std::pair<int, int>>& points, const Vector3& place, float radius)
	{
		for (int pass = 0; pass < PASSES; ++pass) {
			const std::vector<float> old = h.top;
			auto full = [&](size_t i) { return old[i] > h.base[i] + THINNEST; };
			for (auto& [x, z] : points) {
				const size_t i = h.at(x, z);
				float sum = 0.0f, count = 0.0f;
				bool beside = false;
				for (int a = -1; a <= 1; ++a)
					for (int b = -1; b <= 1; ++b) {
						if (!h.contains(x + a, z + b)) continue;
						const size_t j = h.at(x + a, z + b);
						if (std::isnan(old[j])) continue;
						const float weight = (a ? 1.0f : 2.0f) * (b ? 1.0f : 2.0f);
						const bool other = !full(j) && std::abs(h.base[j] - h.base[i]) > CLIFF;	// a wall, or the edge of the floor
						sum += weight * (other ? old[i] : old[j]), count += weight;
						beside |= full(j);
					}
				const float dx = x - place.x, dz = z - place.z, more = sum / count - old[i];
				if (full(i) || beside && more > SPREAD) h.top[i] += more * 0.5f * (1.0f - (dx * dx + dz * dz) / (radius * radius));
				if (!(h.top[i] > h.base[i] + THINNEST)) h.top[i] = h.base[i];
			}
		}
	}

	// Is there a vertical side that became a slope? The heights can be the same
	bool hasOtherSides(const Heights& h, const Heights& old)
	{
		for (size_t i = 0; i < h.top.size(); ++i) {
			const int more = h.joined[i] & ~old.joined[i];
			if (more & 1 && (i + 1) % h.width && std::abs(h.top[i] - h.top[i + 1]) > CLIFF || more & 2 && i + h.width < h.top.size() && std::abs(h.top[i] - h.top[i + h.width]) > CLIFF) return true;
		}
		return false;
	}

	// Also meets the vertical sides of piles and flat grounds, which have no ground
	bool rayToPiles(KEnvironment& kenv, int sector, const Vector3& start, const Vector3& way, float& distance)
	{
		bool found = false;
		for (CKObject* object : kenv.sectorObjects[sector].getClassType<CNode>().objects) {
			const auto clump = isPile(kenv, object) || isFlatGround(kenv, object) ? modelOfTerrain(object) : nullptr;
			if (!clump) continue;
			const RwGeometry& model = *clump->atomic.geometry;
			const Matrix place = object->cast<CNode>()->getGlobalMatrix();
			std::vector<Vector3> corners;
			for (const Vector3& corner : model.verts) corners.push_back(corner.transform(place));
			for (auto& triangle : model.tris) {
				const Vector3 a = corners[triangle.indices[0]], ab = corners[triangle.indices[1]] - a, ac = corners[triangle.indices[2]] - a, p = way.cross(ac);
				const float det = ab.dot(p);
				if (std::abs(det) < 1e-7f) continue;
				const Vector3 s = start - a, q = s.cross(ab);
				const float u = s.dot(p) / det, v = way.dot(q) / det, t = ac.dot(q) / det;
				if (u < -1e-4f || v < -1e-4f || u + v > 1.0001f || t < 0.05f || t > distance) continue;
				distance = t;
				found = true;
			}
		}
		return found;
	}
}

Vector3 arthuritis::mouseWay(EditorInterface& ui)
{
	const Vector3 front = ui.camera.direction.normal(), right = front.cross(Vector3(0.0f, 1.0f, 0.0f)).normal(), up = right.cross(front);
	if (ui.g_window->isMouseLook()) return front;	// the crosshair
	const float high = std::tan(0.45f), wide = high * ui.g_window->getWidth() / std::max(ui.g_window->getHeight(), 1);
	return (front + right * (wide * (ui.g_window->getMouseX() * 2.0f / std::max(ui.g_window->getWidth(), 1) - 1.0f)) + up * (high * (1.0f - ui.g_window->getMouseY() * 2.0f / std::max(ui.g_window->getHeight(), 1)))).normal();
}

bool Heights::empty() const
{
	for (size_t i = 0; i < top.size(); ++i)
		if (matter(i) > THINNEST) return false;
	return true;
}

void MatterTool::forget()
{
	m_work.clear();
	m_stroke.clear();
	m_blocked.clear();
	m_undo.clear();
	m_falling.clear();
	m_message.clear();
	m_last.clear();
	m_listed = false;
	picture = {};
	m_pressed = m_onGround = m_removed = false;
	mode = OFF;
}

void MatterTool::remember(EditorInterface& ui, const std::string& name, int sector)
{
	if (std::any_of(m_stroke.begin(), m_stroke.end(), [&](auto& one) { return one.name == name; })) return;
	CNode* pile = findTerrain(ui.kenv, name, sector);
	if (pile) {
		const auto blocked = blockedByTerrain(ui, groundsOfTerrain(ui.kenv, pile));
		m_blocked.insert(m_blocked.end(), blocked.begin(), blocked.end());
	}
	m_stroke.push_back({ name, partsOfTerrain(pile), pile ? pile->transform : Matrix::getIdentity(), sector });
}

Heights& MatterTool::open(EditorInterface& ui, CNode* pile, int sector)
{
	const std::string name = ui.kenv.getObjectName(pile);
	auto it = m_work.find(name);
	if (it == m_work.end()) {
		remember(ui, name, sector);
		it = m_work.emplace(name, readPile(pile, groundsIn(ui.kenv, sector, false))).first;
	}
	return it->second;
}

// Makes the model and the grounds from the heights, or removes the pile if nothing is left
void MatterTool::store(EditorInterface& ui, const std::string& name, int sector)
{
	const Heights& h = m_work.at(name);
	CNode* pile = findTerrain(ui.kenv, name, sector);
	const TerrainShape shape = shapeOf(h);
	if (shape.triangles.empty()) {
		if (pile) removeTerrain(ui, pile);
		m_removed |= pile != nullptr;
		m_work.erase(name);
		return;
	}
	Matrix place = Matrix::getIdentity();
	if (pile && pile->transform != place) place.setTranslation(Vector3(std::round(pile->transform._41), pile->transform._42, std::round(pile->transform._43)));
	else {	// in the middle, on the ground
		float low = std::numeric_limits<float>::infinity(), x = 0.0f, z = 0.0f;
		for (const Vector3& corner : shape.corners) low = std::min(low, corner.y), x += corner.x / shape.corners.size(), z += corner.z / shape.corners.size();
		place.setTranslation(Vector3(std::round(x), low + SUNK, std::round(z)));
	}
	if (const auto parts = makePileModel(ui.kenv, sector, shape, place.getTranslationVector()); !parts.empty()) setPile(ui, name, sector, parts, place);
	m_last = name;
}

void MatterTool::work(EditorInterface& ui, Mode what, const Vector3& place)
{
	auto& kenv = ui.kenv;
	if (what == OFF || !whyNoTerrain(kenv, place).empty()) return;
	const int sector = sectorAt(kenv, place) - 1;
	const float radius = size * 0.5f;
	if (what == TEXTURE && !picture.texture.empty() && !bringTexture(ui, sector, picture.texture)) return;
	if (what == SLIDE || what == WALK || what == TEXTURE) paint(ui, what, place, sector);
	if ((what == SMOOTH || what == ERASE) && !groundToHill(ui, place, sector)) return;
	const auto grounds = groundsIn(kenv, sector, false);
	const int lowX = (int)std::floor(place.x - radius) - 1, highX = (int)std::ceil(place.x + radius) + 1, lowZ = (int)std::floor(place.z - radius) - 1, highZ = (int)std::ceil(place.z + radius) + 1;

	// Piles that have matter at this place
	std::vector<std::string> touched;
	std::vector<CNode*> piles;
	for (CKObject* object : kenv.sectorObjects[sector].getClassType<CNode>().objects)
		if (isPile(kenv, object)) piles.push_back(object->cast<CNode>());
	for (CNode* pile : piles) {
		const auto clump = modelOfTerrain(pile);
		if (!clump) continue;
		const RwGeometry& model = *clump->atomic.geometry;
		const Vector3 scale = pile->transform.getScalingVector(), middle = model.spherePos.transform(pile->getGlobalMatrix());
		if (!inCircle(middle.x - place.x, middle.z - place.z, model.sphereRadius * std::max({ scale.x, scale.y, scale.z }) + radius + 2.0f)) continue;
		const Heights& h = open(ui, pile, sector);
		bool here = false;
		for (int z = lowZ; z <= highZ && !here; ++z)
			for (int x = lowX; x <= highX && !here; ++x) here = h.contains(x, z) && inCircle(x - place.x, z - place.z, radius + 1.0f) && h.matter(h.at(x, z)) > THINNEST;
		if (here) touched.push_back(kenv.getObjectName(pile));
	}

	if (what == DROP) {
		// All of them become one
		if (touched.empty()) {
			touched.push_back(freePileName(kenv));
			remember(ui, touched[0], sector);
			m_work[touched[0]] = Heights();
		}
		Heights h = m_work.at(touched[0]);
		int from[2] = { lowX, lowZ }, to[2] = { highX, highZ };
		for (auto& name : touched) {
			const Heights& other = m_work.at(name);
			if (other.width) from[0] = std::min(from[0], other.x), from[1] = std::min(from[1], other.z), to[0] = std::max(to[0], other.x + other.width - 1), to[1] = std::max(to[1], other.z + other.depth - 1);
		}
		if (to[0] - from[0] >= LARGEST || to[1] - from[1] >= LARGEST) {
			m_message = "This hill is as big as it can get.";
			return;
		}
		const float most = place.y + 1.5f;
		grow(h, from[0], from[1], to[0], to[1], grounds, most);
		for (size_t n = 1; n < touched.size(); ++n) {
			const Heights& other = m_work.at(touched[n]);
			for (int z = other.z; z < other.z + other.depth; ++z)
				for (int x = other.x; x < other.x + other.width; ++x)
					if (const size_t i = h.at(x, z), j = other.at(x, z); other.matter(j) > THINNEST && !(h.top[i] >= other.top[j])) {
						if (std::isnan(h.base[i]) || h.matter(i) <= THINNEST) h.base[i] = other.base[j];
						h.top[i] = other.top[j];
						h.slide[i] = other.slide[j];
						h.joined[i] = other.joined[j];
						for (int a = -1; a <= 0; ++a)	// the squares around it
							for (int b = -1; b <= 0; ++b)
								if (other.contains(x + a, z + b)) {
									h.look[h.at(x + a, z + b)] = lookNumber(h, other.looks.at(other.look[other.at(x + a, z + b)]));
									h.side[h.at(x + a, z + b)] = lookNumber(h, other.looks.at(other.side[other.at(x + a, z + b)]));
								}
						if (x > other.x) h.joined[i - 1] = h.joined[i - 1] & ~1 | other.joined[j - 1] & 1;
						if (z > other.z) h.joined[i - h.width] = h.joined[i - h.width] & ~2 | other.joined[j - other.width] & 2;
					}
			m_work.erase(touched[n]);
			if (CNode* pile = findTerrain(kenv, touched[n], sector)) removeTerrain(ui, pile), m_removed = true;
		}
		std::vector<std::pair<int, int>> changed;
		for (int z = lowZ; z <= highZ; ++z)
			for (int x = lowX; x <= highX; ++x) {
				const float dx = x - place.x, dz = z - place.z;
				const size_t i = h.at(x, z);
				if (!inCircle(dx, dz, radius) || std::isnan(h.base[i])) continue;
				h.top[i] += sand ? 2.0f * std::sqrt(radius * radius - dx * dx - dz * dz) : std::min(LIFT, radius * 0.5f);	// this much of the ball is above this point
				changed.push_back({ x, z });
			}
		if (sand) slide(h, changed, steepest, grounds, most);
		else splitBorder(h, changed);
		m_work[touched[0]] = std::move(h);
		store(ui, touched[0], sector);
		return;
	}

	for (auto& name : touched) {
		Heights& h = m_work.at(name);
		if (what == SMOOTH) roomToSpread(h, place, radius, grounds);
		const Heights old = h;
		if (what == TEXTURE) {
			if (paintLook(h, picture, place, radius, onUprightSide(findTerrain(kenv, name, sector), place))) store(ui, name, sector);
			continue;
		}
		std::vector<std::pair<int, int>> changed, touchedPoints;
		const bool split = what == ERASE && !sand && !soft, joins = what == SMOOTH || what == ERASE && !sand && soft;
		for (int z = std::max(lowZ, h.z); z <= std::min(highZ, h.z + h.depth - 1); ++z)
			for (int x = std::max(lowX, h.x); x <= std::min(highX, h.x + h.width - 1); ++x) {
				const float dx = x - place.x, dz = z - place.z;
				const size_t i = h.at(x, z);
				if (!inCircle(dx, dz, radius) || std::isnan(h.base[i])) continue;
				if (what == SLIDE || what == WALK) {
					h.slide[i] = what == SLIDE && h.matter(i) > THINNEST;
					continue;
				}
				touchedPoints.push_back({ x, z });
				if (const float part = 1.0f - (dx * dx + dz * dz) / (radius * radius); what == ERASE && !sand) h.top[i] -= soft ? DIG * part * part : DIG;
				else if (what == ERASE) {
					// What is above the ball falls down
					const float half = std::sqrt(radius * radius - dx * dx - dz * dz);
					h.top[i] -= std::max(0.0f, std::min(old.top[i], place.y + half) - std::max(old.base[i], place.y - half));
				}
				if (!(h.top[i] > h.base[i] + THINNEST)) h.top[i] = h.base[i];
				for (int a = -1; a <= 1; ++a)
					for (int b = -1; b <= 1; ++b) changed.push_back({ x + a, z + b });
			}
		if (what == SMOOTH) smooth(h, touchedPoints, place, radius);
		if (split) splitBorder(h, touchedPoints);
		if (joins) for (auto& [x, z] : touchedPoints) join(h, x, z, old);
		if (h.top == old.top && h.slide == old.slide && !(joins && hasOtherSides(h, old))) continue;
		if (sand && what != SLIDE && what != WALK) slide(h, changed, steepest, grounds, place.y + 1.5f);
		if (what == ERASE) {	// no crumbs that one has to look for
			float left = 0.0f;
			for (size_t i = 0; i < h.top.size(); ++i) left += h.matter(i);
			if (left < CRUMBS) h.top = h.base;
			for (size_t i = 0; i < h.top.size(); ++i) if (h.matter(i) <= THINNEST) h.slide[i] = 0;
		}
		store(ui, name, sector);
	}
}

// A whole side of a flat ground or the test hill
void MatterTool::paint(EditorInterface& ui, Mode what, const Vector3& place, int sector)
{
	std::vector<CNode*> others;
	for (CKObject* object : ui.kenv.sectorObjects[sector].getClassType<CNode>().objects)
		if (isTerrain(ui.kenv, object) && !isPile(ui.kenv, object)) others.push_back(object->cast<CNode>());
	for (CNode* node : others) {
		const auto parts = paintSide(ui.kenv, node, place, what == TEXTURE ? -1 : what == SLIDE, what == TEXTURE ? &picture : nullptr);
		if (parts.empty()) continue;
		const std::string name = ui.kenv.getObjectName(node);
		remember(ui, name, sector);
		setPile(ui, name, sector, parts, node->transform);
		m_last = name;
	}
}

// Every texture of the level that one cannot see through. Those on floors and walls of the game come first: they fit together when repeated
void MatterTool::listPictures(EditorInterface& ui)
{
	m_listed = true;
	m_pictures.clear();
	auto& kenv = ui.kenv;
	std::set<std::string> onFloors, known;
	for (auto& sector : kenv.sectorObjects)
		if (CSGSectorRoot* root = sector.getFirst<CSGSectorRoot>())
			for (CKAnyGeometry* geo = root->geometry.get(); geo; geo = geo->nextGeo.get())
				if (geo->clump && geo->clump->atomic.geometry && !geo->clump->atomic.geometry->materialList.materials.empty()) onFloors.insert(geo->clump->atomic.geometry->materialList.materials[0].texture.name.c_str());
	for (int sector = -1; sector < (int)kenv.sectorObjects.size(); ++sector) {
		CTextureDictionary* list = kenv.getObjectList(sector).getFirst<CTextureDictionary>();
		if (!list) continue;
		for (auto& one : list->piDict.textures) {
			const std::string name = one.texture.name.c_str();
			if (name.empty() || one.images.empty() || !known.insert(name).second) continue;
			const Image image = one.images[0].image.convertToRGBA32();
			int clear = 0;
			for (size_t i = 3; i < image.pixels.size(); i += 4) clear += image.pixels[i] < 200;
			if (clear == 0) m_pictures.push_back({ name, sector, onFloors.count(name) != 0 });
		}
	}
	std::stable_sort(m_pictures.begin(), m_pictures.end(), [](const Picture& a, const Picture& b) { return std::tie(b.onFloors, a.name) < std::tie(a.onFloors, b.name); });
}

void MatterTool::pictureWindow(EditorInterface& ui)
{
	if (!m_listed) listPictures(ui);
	const bool floor = picture.texture.empty();
	if (ImGui::RadioButton("Same as the floor", floor)) picture = {};
	ImGui::SetItemTooltip("Paints the usual texture back.");
	static float size = 4.0f;
	ImGui::BeginDisabled(floor);
	ImGui::PushItemWidth(-ImGui::CalcTextSize("Texture size").x - ImGui::GetStyle().ItemInnerSpacing.x);
	if (ImGui::SliderFloat("Texture size", &size, 1.0f, 20.0f, "%.1f m", ImGuiSliderFlags_AlwaysClamp)) size = std::round(size * 2.0f) * 0.5f;
	ImGui::SetItemTooltip("After how many metres it repeats.\nOnly changes what you paint from now on.");
	ImGui::EndDisabled();
	if (!floor) picture.size = size;
	ImGui::InputTextWithHint("Search", "part of a name", m_search, sizeof(m_search));
	ImGui::PopItemWidth();
	ImGui::Checkbox("All textures", &m_allPictures);
	ImGui::SetItemTooltip("Off: only those that the game has on its floors and walls. They fit together when they repeat.\nOn: also those of things and characters.");
	const float side = 48.0f;
	if (ImGui::BeginChild("Pictures", ImVec2(0.0f, std::max(ImGui::GetContentRegionAvail().y, side * 2.0f)), ImGuiChildFlags_Border)) {
		const float width = ImGui::GetContentRegionAvail().x, step = side + ImGui::GetStyle().FramePadding.x * 2.0f + ImGui::GetStyle().ItemSpacing.x;
		const int columns = std::max(1, (int)((width + ImGui::GetStyle().ItemSpacing.x) / step));
		int shown = 0;
		for (const Picture& one : m_pictures) {
			if (!m_allPictures && !one.onFloors || !containsText(one.name, m_search)) continue;
			if (shown++ % columns) ImGui::SameLine();
			ImGui::PushID(one.name.c_str());
			const bool chosen = one.name == picture.texture;
			if (chosen) ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(1.0f, 0.85f, 0.25f, 1.0f));
			if (!ImGui::IsRectVisible(ImVec2(step, step))) ImGui::Dummy(ImVec2(side + ImGui::GetStyle().FramePadding.x * 2.0f, side + ImGui::GetStyle().FramePadding.y * 2.0f));
			else if (ProTexDict& list = one.sector < 0 || one.sector >= (int)ui.str_protexdicts.size() ? ui.protexdict : ui.str_protexdicts[one.sector]; ImGui::ImageButton("picture", (ImTextureID)list.find(one.name).second, ImVec2(side, side))) picture = { one.name, size };
			if (chosen) ImGui::PopStyleColor();
			ImGui::SetItemTooltip("%s", one.name.c_str());
			ImGui::PopID();
		}
		if (!shown) ImGui::TextDisabled("Nothing found.");
	}
	ImGui::EndChild();
}

bool MatterTool::groundToHill(EditorInterface& ui, const Vector3& place, int sector)
{
	CNode* ground = nullptr;
	for (CKObject* object : ui.kenv.sectorObjects[sector].getClassType<CNode>().objects) {
		const auto clump = isFlatGround(ui.kenv, object) ? modelOfTerrain(object) : nullptr;
		if (!clump) continue;
		const RwGeometry& model = *clump->atomic.geometry;
		const Matrix at = object->cast<CNode>()->getGlobalMatrix();
		for (auto& triangle : model.tris) {
			const Vector3 a = model.verts[triangle.indices[0]].transform(at), ab = model.verts[triangle.indices[1]].transform(at) - a, ac = model.verts[triangle.indices[2]].transform(at) - a, p = place - a, up = ab.cross(ac);
			const float area = up.dot(up);
			if (area < 1e-8f || std::abs(p.dot(up)) > 0.05f * std::sqrt(area)) continue;
			const float u = p.cross(ac).dot(up) / area, v = ab.cross(p).dot(up) / area;
			if (u >= -1e-3f && v >= -1e-3f && u + v <= 1.001f) ground = object->cast<CNode>();
		}
	}
	if (!ground) return true;
	Heights h = readGround(ui.kenv, ground, sector);
	if (h.empty()) {
		m_message = nameOfAdded(ui.kenv, ground) + " cannot become a hill: hills always reach down to the floor. Put it on a floor first.";
		return false;
	}
	m_message = nameOfAdded(ui.kenv, ground) + " is a hill now, and its size cannot be changed any more. Undo makes it a ground again.";
	if (std::exchange(sand, false)) m_message += " Sand physics was switched off, so that its sides stay.";
	remember(ui, ui.kenv.getObjectName(ground), sector);
	const std::string name = freePileName(ui.kenv);
	remember(ui, name, sector);
	removeTerrain(ui, ground);
	m_removed = true;
	m_work[name] = std::move(h);
	store(ui, name, sector);
	return true;
}

void MatterTool::letGo(EditorInterface& ui, MapWindow& map)
{
	if (!std::exchange(m_removed, false)) return;
	ui.carry.active = false;
	ui.rayHits.clear();
	ui.nearestRayHit = nullptr;
	ui.picked = nullptr;
	ui.selNode = nullptr;
	map.thingsRemoved(ui);
}

void MatterTool::finish(EditorInterface& ui, MapWindow& map)
{
	m_work.clear();
	// What was only looked at did not change
	std::erase_if(m_stroke, [&](const Before& one) {
		CNode* now = findTerrain(ui.kenv, one.name, one.sector);
		return partsOfTerrain(now) == one.parts;
	});
	if (m_stroke.empty()) {
		m_blocked.clear();
		return;
	}
	terrainOnMap(ui, m_blocked);
	m_blocked.clear();
	const bool isNew = std::any_of(m_stroke.begin(), m_stroke.end(), [&](const Before& one) { return one.name == m_last && one.parts.empty(); });
	m_undo.push_back(std::move(m_stroke));
	m_stroke.clear();
	if (m_undo.size() > 50) m_undo.erase(m_undo.begin());
	letGo(ui, map);
	map.logic.changed();
	map.updateLogic(ui);
	if (CNode* pile = findTerrain(ui.kenv, m_last)) {
		if (isNew) forgetOldName(pile);
		map.selectAny(ui, pile);
		ui.selNode = pile;
		ui.selectEverywhere(pile);
	}
}

void MatterTool::undo(EditorInterface& ui, MapWindow& map)
{
	if (m_undo.empty()) return;
	const auto before = std::move(m_undo.back());
	m_undo.pop_back();
	m_work.clear();
	m_message.clear();
	std::vector<BlockedSquare> blocked;
	for (auto& one : before) {
		CNode* now = findTerrain(ui.kenv, one.name, one.sector);
		const auto some = now ? blockedByTerrain(ui, groundsOfTerrain(ui.kenv, now)) : std::vector<BlockedSquare>();
		blocked.insert(blocked.end(), some.begin(), some.end());
		if (!one.parts.empty()) setPile(ui, one.name, one.sector, one.parts, one.place);
		else if (now) removeTerrain(ui, now);
	}
	terrainOnMap(ui, blocked);
	ui.carry.active = false;
	ui.rayHits.clear();
	ui.nearestRayHit = nullptr;
	ui.picked = nullptr;
	map.thingsRemoved(ui);
}

void MatterTool::mouse(EditorInterface& ui, MapWindow& map)
{
	const uint32_t now = SDL_GetTicks();
	const bool down = active() && ui.g_window->getMouseDown(SDL_BUTTON_LEFT);
	if (active()) {
		if (const int wheel = ui.g_window->getMouseWheel(); wheel && (!ImGui::GetIO().WantCaptureMouse || ui.g_window->isMouseLook())) size = std::clamp(size + (float)wheel, SMALLEST, BIGGEST);
		const Vector3 way = mouseWay(ui);
		float distance = FAR;
		m_onGround = false;
		for (int sector = firstOwnSector(ui.kenv); sector > 0 && sector <= (int)ui.kenv.numSectors; ++sector)
			if (ui.isSectorShown(sector)) {
				m_onGround |= rayToGround(groundsIn(ui.kenv, sector - 1, true), ui.camera.position, way, distance);
				m_onGround |= rayToPiles(ui.kenv, sector - 1, ui.camera.position, way, distance);
			}
		m_mouse = ui.camera.position + way * distance;
		// Held still, a hill grows where it is, and not towards the camera
		const bool dig = mode == ERASE && !sand;
		if (down && m_pressed && (mode == DROP || dig) && m_onGround && (way - m_way).len3() < 1e-4f && (ui.camera.position - m_from).len3() < 1e-3f) {
			const float y = groundBelow(groundsIn(ui.kenv, sectorAt(ui.kenv, m_aim) - 1, true), m_aim.x, m_aim.z, std::numeric_limits<float>::max());
			m_mouse = Vector3(m_aim.x, std::isnan(y) ? m_aim.y : dig ? y : std::max(y, m_aim.y), m_aim.z);
		}
		m_aim = m_mouse;
		m_way = way;
		m_from = ui.camera.position;
		if (down && !m_pressed) {
			m_message = m_onGround ? "" : "Point at a floor where things can be added.";
			m_next = now;
		}
		if (down && m_onGround && (int32_t)(now - m_next) >= 0) {
			if (mode == DROP && sand) m_falling.push_back({ m_mouse, size, now }), m_next = now + NEXT_BALL;
			else if (mode == DROP) work(ui, mode, m_mouse), m_next = now + NEXT_BALL;
			else work(ui, mode, m_mouse), m_next = now + NEXT_TOUCH;
		}
	}
	else m_onGround = false;
	m_pressed = down;
	while (!m_falling.empty() && now - m_falling.front().start >= FALL_TIME) {
		const Ball ball = m_falling.front();
		m_falling.erase(m_falling.begin());
		const float chosen = std::exchange(size, ball.size);
		work(ui, DROP, ball.place);
		size = chosen;
	}
	letGo(ui, map);	// not only when the button is let go
	if (!down && m_falling.empty() && (!m_stroke.empty() || !m_work.empty())) finish(ui, map);
}

CNode* MatterTool::addGround(EditorInterface& ui, MapWindow& map, TerrainKind kind)
{
	const Vector3 place = placeInFront(ui);
	m_message = whyNoTerrain(ui.kenv, place);
	if (!m_message.empty()) return nullptr;
	CNode* node = addTerrain(ui, kind, place);
	if (!node) {
		m_message = "This could not be added.";
		return nullptr;
	}
	mode = OFF;
	map.logic.changed();
	map.updateLogic(ui);
	map.selectAny(ui, node);
	ui.selNode = node;
	ui.selectEverywhere(node);
	m_message = "Added: " + nameOfAdded(ui.kenv, node) + ". Choose Resize in the Main window to change its size.";
	return node;
}

void MatterTool::window(EditorInterface& ui, MapWindow& map)
{
	if (m_levelLoads != (int)ui.levelLoads) {
		m_levelLoads = (int)ui.levelLoads;
		forget();
	}
	const bool possible = ui.kenv.version == KEnvironment::KVERSION_ARTHUR && ui.kenv.levelLoaded && sectorForNewThings(ui.kenv) > 0;
	if (!possible) mode = OFF;
	else mouse(ui, map);
	if (!show) {
		mode = OFF;
		return;
	}
	ImGui::SetNextWindowSize(ImVec2(300.0f, 350.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowPos(ImVec2(10.0f, 110.0f), ImGuiCond_FirstUseEver);
	static Mode before = OFF;
	static float width = 0.0f, height = 0.0f;
	if (const float wanted = std::min(640.0f, ui.g_window->getHeight() - 150.0f); mode == TEXTURE && before != TEXTURE && height < wanted) ImGui::SetNextWindowSize(ImVec2(std::max(width, 300.0f), wanted));	// room for the pictures
	before = mode;
	if (ImGui::Begin("Terrain", &show)) {
		width = ImGui::GetWindowWidth(), height = ImGui::GetWindowHeight();
		if (!possible) ImGui::TextWrapped("Nothing can be added to this level.");
		else {
			const int sector = sectorAt(ui.kenv, placeInFront(ui));
			ImGui::BeginDisabled(!ui.isSectorShown(sector));
			if (ImGui::Button("New ground", ImVec2(-FLT_MIN, 0.0f))) addGround(ui, map, TerrainKind::GROUND);
			ImGui::EndDisabled();
			if (ImGui::IsItemHovered(ImGuiHoveredFlags_ForTooltip | ImGuiHoveredFlags_AllowWhenDisabled)) ImGui::SetTooltip("%s", ui.isSectorShown(sector) ? "Adds a flat block to stand on, in front of you." : "The sector in front of you is hidden. Show it first.");
			ImGui::Separator();
			auto button = [&](const char* name, Mode which, const char* tip) {
				const bool on = mode == which;
				if (on) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
				if (ImGui::Button(name, ImVec2((ImGui::GetWindowContentRegionMax().x - ImGui::GetWindowContentRegionMin().x - ImGui::GetStyle().ItemSpacing.x * 2.0f) / 3.0f, 0.0f))) mode = on ? OFF : which;
				if (on) ImGui::PopStyleColor();
				ImGui::SetItemTooltip("%s", tip);
			};
			button("Drop", DROP, "Balls of matter fall down and pile up. Matter that touches becomes one hill.");
			ImGui::SameLine();
			button("Erase", ERASE, "Takes matter away. What was above it falls down.\nA flat ground becomes a hill.");
			ImGui::SameLine();
			button("Smooth", SMOOTH, "Makes bumps and edges softer. Vertical sides become slopes.\nA flat ground becomes a hill.");
			button("Slide", SLIDE, "Paint where heroes slide down. It is shown in blue while this window is open.");
			ImGui::SameLine();
			button("Walk", WALK, "Paint where heroes can walk again.");
			ImGui::SameLine();
			button("Texture", TEXTURE, "Paint hills with another texture. Of a flat ground, a click changes a whole side.");
			ImGui::Checkbox("Simulate sand physics", &sand);
			ImGui::SetItemTooltip("On: matter slides down where it is too steep.\nOff: it stays where you put it, also with vertical sides. Good for towers and for holes in mountains.\nOnly changes what you touch from now on.");
			if (!sand) {
				ImGui::Checkbox("Soft edges", &soft);
				ImGui::SetItemTooltip("Only for Erase.\nOn: takes more away in the middle and less at the edge, for round shapes.\nOff: cuts straight down, for holes with vertical sides.");
			}
			ImGui::PushItemWidth(-ImGui::CalcTextSize("Steepest side").x - ImGui::GetStyle().ItemInnerSpacing.x);
			ImGui::SliderFloat("Ball size", &size, SMALLEST, BIGGEST, "%.0f m", ImGuiSliderFlags_AlwaysClamp);
			ImGui::SetItemTooltip("The mouse wheel changes it too.");
			ImGui::BeginDisabled(!sand);
			ImGui::SliderFloat("Steepest side", &steepest, 15.0f, 60.0f, "%.0f degrees", ImGuiSliderFlags_AlwaysClamp);
			ImGui::SetItemTooltip("Where it is steeper, matter slides down. Friends and enemies probably walk up to 40 degrees.\nOnly changes what you touch from now on.");
			ImGui::EndDisabled();
			ImGui::PopItemWidth();
			ImGui::BeginDisabled(!canUndo());
			if (ImGui::Button("Undo")) undo(ui, map);
			ImGui::EndDisabled();
			ImGui::SetItemTooltip("Takes back the last time you held the mouse button.");
			if (!m_message.empty()) ImGui::TextWrapped("%s", m_message.c_str());
			ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
			ImGui::TextWrapped(mode == OFF ? "Choose what the mouse does." : mode == TEXTURE && picture.texture.empty() ? "Choose a texture below, then hold the left mouse button in the 3D view. Escape stops." : "Hold the left mouse button in the 3D view. Escape stops, then you can select things again.");
			ImGui::PopStyleColor();
			if (mode == TEXTURE) pictureWindow(ui);
		}
	}
	ImGui::End();
	if (active() && !ImGui::GetIO().WantTextInput && ui.g_window->getKeyPressed(SDL_SCANCODE_ESCAPE)) mode = OFF;
}

void MatterTool::draw3D(EditorInterface& ui)
{
	auto ring = [&](const Vector3& middle, float radius, const Vector3& a, const Vector3& b, uint32_t color) {
		Vector3 last = middle + a * radius;
		for (int i = 1; i <= 32; ++i) {
			const float angle = i * 6.2831853f / 32.0f;
			const Vector3 next = middle + a * (radius * std::cos(angle)) + b * (radius * std::sin(angle));
			for (float side : { 0.0f, 0.03f }) ui.gfx->drawLine3D(last + Vector3(0.0f, side, 0.0f), next + Vector3(0.0f, side, 0.0f), color);	// one line is thin
			last = next;
		}
	};
	auto ball = [&](const Vector3& middle, float radius, uint32_t color) {
		const Vector3 x(1.0f, 0.0f, 0.0f), y(0.0f, 1.0f, 0.0f), z(0.0f, 0.0f, 1.0f);
		ring(middle, radius, x, y, color);
		ring(middle, radius, x, z, color);
		ring(middle, radius, y, z, color);
	};
	const uint32_t orange = 0xFFFFA040, red = 0xFFFF4040, white = 0xFFFFFFFF;
	for (const Ball& one : m_falling) {
		const float part = std::min((SDL_GetTicks() - one.start) / (float)FALL_TIME, 1.0f), radius = one.size * 0.5f;
		ball(one.place + Vector3(0.0f, radius + FALL * (1.0f - part * part), 0.0f), radius, orange);
	}
	if (show && ui.kenv.levelLoaded) {	// what is painted
		for (int sector = std::max(firstOwnSector(ui.kenv), 1); sector <= (int)ui.kenv.numSectors; ++sector) {
			if (!ui.isSectorShown(sector)) continue;
			for (CKObject* object : ui.kenv.sectorObjects[sector - 1].getClassType<CNode>().objects) {
				const auto clump = isTerrain(ui.kenv, object) ? modelOfTerrain(object) : nullptr;
				if (!clump) continue;
				const RwGeometry& model = *clump->atomic.geometry;
				const Matrix place = object->cast<CNode>()->getGlobalMatrix();
				for (auto& triangle : model.tris) {
					if (!slidesDown(model, triangle.indices)) continue;
					Vector3 p[3];
					for (int i = 0; i < 3; ++i) p[i] = model.verts[triangle.indices[i]].transform(place) + Vector3(0.0f, 0.06f, 0.0f);
					for (int i = 0; i < 3; ++i) ui.gfx->drawLine3D(p[i], p[(i + 1) % 3], 0xFF40C0FF);
				}
			}
		}
	}
	if (!active() || !m_onGround) return;
	const float radius = size * 0.5f;
	if (mode == ERASE && sand) ball(m_mouse, radius, red);
	else if (mode == DROP && sand) ball(m_mouse + Vector3(0.0f, radius + FALL, 0.0f), radius, orange);
	// The circle it will touch lies on the ground
	const auto grounds = groundsIn(ui.kenv, sectorAt(ui.kenv, m_mouse) - 1, true);
	Vector3 last;
	for (int i = 0; i <= 32; ++i) {
		const float angle = i * 6.2831853f / 32.0f;
		Vector3 next = m_mouse + Vector3(std::cos(angle) * radius, 0.0f, std::sin(angle) * radius);
		if (const float y = groundBelow(grounds, next.x, next.z, m_mouse.y + size); !std::isnan(y)) next.y = y;
		next.y += 0.06f;
		if (i) ui.gfx->drawLine3D(last, next, mode == ERASE ? red : mode == DROP ? orange : mode == SLIDE ? 0xFF40C0FF : mode == TEXTURE ? 0xFF60E060 : white);
		last = next;
	}
}
