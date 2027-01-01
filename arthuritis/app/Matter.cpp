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
#include "CoreClasses/CKGeometry.h"
#include "CoreClasses/CKGraphical.h"
#include "CoreClasses/CKLogic.h"
#include "CoreClasses/CKNode.h"

#include <SDL2/SDL.h>
#include <imgui/imgui.h>

#include <algorithm>
#include <cmath>
#include <deque>
#include <limits>

using namespace arthuritis;
using EditorUI::EditorInterface;

namespace {
	const float NONE = std::numeric_limits<float>::quiet_NaN();
	const float THINNEST = 0.02f;		// less matter than this is nothing
	const float SUNK = 0.05f;			// the border of a pile is so far below the ground, so that one does not see where it starts
	const float SMALLEST = 2.0f, BIGGEST = 20.0f;	// of a ball
	const int LARGEST = 120;			// points per side
	const float FAR = 200.0f;			// of the mouse
	const float FALL = 5.0f;			// metres
	const uint32_t FALL_TIME = 250, NEXT_BALL = 200, NEXT_TOUCH = 50;	// milliseconds
	const float DEGREES = 57.2957795f;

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
		for (int z = lowZ; z <= highZ; ++z)
			for (int x = lowX; x <= highX; ++x) {
				const size_t i = big.at(x, z);
				if (h.contains(x, z)) big.top[i] = h.top[h.at(x, z)], big.base[i] = h.base[h.at(x, z)];
				else big.top[i] = big.base[i] = groundBelow(grounds, (float)x, (float)z, most);
			}
		h = std::move(big);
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
		for (int z = h.z; z < h.z + h.depth; ++z)
			for (int x = h.x; x < h.x + h.width; ++x)
				if (const size_t i = h.at(x, z); !std::isnan(h.top[i]))
					if (const float below = groundBelow(grounds, (float)x, (float)z, h.top[i] + 2.0f * SUNK); !std::isnan(below)) gap = std::min(gap, h.top[i] - below);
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

	TerrainShape shapeOf(const Heights& h)
	{
		TerrainShape shape;
		std::vector<int> numbers(h.top.size(), -1);
		auto surface = [&](int x, int z, float other) {
			if (!h.contains(x, z)) return other;
			const float top = h.top[h.at(x, z)];
			return std::isnan(top) ? other : top;
		};
		const Vector3 sun = Vector3(0.4f, 1.0f, 0.3f).normal();
		auto number = [&](int x, int z) {
			const size_t i = h.at(x, z);
			if (numbers[i] != -1) return (uint16_t)numbers[i];
			const float y = h.top[i];
			const Vector3 up = Vector3(surface(x - 1, z, y) - surface(x + 1, z, y), 2.0f, surface(x, z - 1, y) - surface(x, z + 1, y)).normal();
			shape.corners.push_back(Vector3((float)x, h.matter(i) > THINNEST ? y : h.base[i] - SUNK, (float)z));
			shape.light.push_back(std::clamp(0.1f + 0.9f * up.dot(sun) / sun.y, 0.25f, 1.2f));	// the floor has 1
			return (uint16_t)(numbers[i] = (int)shape.corners.size() - 1);
		};
		for (int z = h.z; z < h.z + h.depth - 1; ++z)
			for (int x = h.x; x < h.x + h.width - 1; ++x) {
				const size_t c[4] = { h.at(x, z), h.at(x + 1, z), h.at(x + 1, z + 1), h.at(x, z + 1) };
				if (std::any_of(c, c + 4, [&](size_t i) { return std::isnan(h.base[i]); })) continue;
				const bool full[4] = { h.matter(c[0]) > THINNEST, h.matter(c[1]) > THINNEST, h.matter(c[2]) > THINNEST, h.matter(c[3]) > THINNEST };
				auto add = [&](int p, int q, int r) {
					if (!full[p] && !full[q] && !full[r]) return;
					static const int dx[4] = { 0, 1, 1, 0 }, dz[4] = { 0, 0, 1, 1 };
					shape.triangles.push_back({ number(x + dx[p], z + dz[p]), number(x + dx[q], z + dz[q]), number(x + dx[r], z + dz[r]) });
				};
				// Along the flatter of the two diagonals
				if (std::abs(h.top[c[0]] - h.top[c[2]]) <= std::abs(h.top[c[1]] - h.top[c[3]])) add(0, 2, 1), add(0, 3, 2);
				else add(0, 3, 1), add(1, 3, 2);
			}
		return shape;
	}

	Vector3 mouseWay(EditorInterface& ui)
	{
		const Vector3 front = ui.camera.direction.normal(), right = front.cross(Vector3(0.0f, 1.0f, 0.0f)).normal(), up = right.cross(front);
		if (ui.g_window->isMouseLook()) return front;	// the crosshair
		const float high = std::tan(0.45f), wide = high * ui.g_window->getWidth() / std::max(ui.g_window->getHeight(), 1);
		return (front + right * (wide * (ui.g_window->getMouseX() * 2.0f / std::max(ui.g_window->getWidth(), 1) - 1.0f)) + up * (high * (1.0f - ui.g_window->getMouseY() * 2.0f / std::max(ui.g_window->getHeight(), 1)))).normal();
	}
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
	m_stroke.push_back({ name, pile ? modelOfTerrain(pile) : nullptr, pile ? pile->transform : Matrix::getIdentity(), sector });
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
	if (auto model = makePileModel(ui.kenv, sector, shape, place.getTranslationVector())) setPile(ui, name, sector, std::move(model), place);
	m_last = name;
}

void MatterTool::work(EditorInterface& ui, Mode what, const Vector3& place)
{
	auto& kenv = ui.kenv;
	if (what == OFF || !whyNoTerrain(kenv, place).empty()) return;
	const int sector = sectorAt(kenv, place) - 1;
	const float radius = size * 0.5f;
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
				h.top[i] += 2.0f * std::sqrt(radius * radius - dx * dx - dz * dz);	// this much of the ball is above this point
				changed.push_back({ x, z });
			}
		slide(h, changed, steepest, grounds, most);
		m_work[touched[0]] = std::move(h);
		store(ui, touched[0], sector);
		return;
	}

	for (auto& name : touched) {
		Heights& h = m_work.at(name);
		const Heights old = h;
		std::vector<std::pair<int, int>> changed;
		for (int z = std::max(lowZ, h.z); z <= std::min(highZ, h.z + h.depth - 1); ++z)
			for (int x = std::max(lowX, h.x); x <= std::min(highX, h.x + h.width - 1); ++x) {
				const float dx = x - place.x, dz = z - place.z;
				const size_t i = h.at(x, z);
				if (!inCircle(dx, dz, radius) || std::isnan(h.base[i])) continue;
				if (what == ERASE) {
					// What is above the ball falls down
					const float half = std::sqrt(radius * radius - dx * dx - dz * dz);
					h.top[i] -= std::max(0.0f, std::min(old.top[i], place.y + half) - std::max(old.base[i], place.y - half));
				}
				else {
					float sum = 0.0f, count = 0.0f;
					for (int a = -1; a <= 1; ++a)
						for (int b = -1; b <= 1; ++b)
							if (old.contains(x + a, z + b) && !std::isnan(old.top[old.at(x + a, z + b)])) {
								const float weight = (a ? 1.0f : 2.0f) * (b ? 1.0f : 2.0f);
								sum += weight * old.top[old.at(x + a, z + b)], count += weight;
							}
					const float strength = 0.5f * (1.0f - (dx * dx + dz * dz) / (radius * radius));
					if (old.matter(i) > THINNEST) h.top[i] += (sum / count - old.top[i]) * strength;
				}
				if (!(h.top[i] > h.base[i] + THINNEST)) h.top[i] = h.base[i];
				for (int a = -1; a <= 1; ++a)
					for (int b = -1; b <= 1; ++b) changed.push_back({ x + a, z + b });
			}
		if (h.top == old.top) continue;
		slide(h, changed, steepest, grounds, place.y + 1.5f);
		store(ui, name, sector);
	}
}

void MatterTool::finish(EditorInterface& ui, MapWindow& map)
{
	m_work.clear();
	// What was only looked at did not change
	std::erase_if(m_stroke, [&](const Before& one) {
		CNode* now = findTerrain(ui.kenv, one.name, one.sector);
		return (now ? modelOfTerrain(now) : nullptr) == one.model;
	});
	if (m_stroke.empty()) {
		m_blocked.clear();
		return;
	}
	terrainOnMap(ui, m_blocked);
	m_blocked.clear();
	m_undo.push_back(std::move(m_stroke));
	m_stroke.clear();
	if (m_undo.size() > 50) m_undo.erase(m_undo.begin());
	if (std::exchange(m_removed, false)) {
		ui.carry.active = false;
		ui.rayHits.clear();
		ui.nearestRayHit = nullptr;
		ui.picked = nullptr;
		map.thingsRemoved(ui);
	}
	map.logic.changed();
	map.updateLogic(ui);
	if (CNode* pile = findTerrain(ui.kenv, m_last)) {
		forgetOldName(pile);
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
	std::vector<BlockedSquare> blocked;
	for (auto& one : before) {
		CNode* now = findTerrain(ui.kenv, one.name, one.sector);
		const auto some = now ? blockedByTerrain(ui, groundsOfTerrain(ui.kenv, now)) : std::vector<BlockedSquare>();
		blocked.insert(blocked.end(), some.begin(), some.end());
		if (one.model) setPile(ui, one.name, one.sector, one.model, one.place);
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
		if (const int wheel = ui.g_window->getMouseWheel()) size = std::clamp(size + (float)wheel, SMALLEST, BIGGEST);
		const Vector3 way = mouseWay(ui);
		float distance = FAR;
		m_onGround = false;
		for (int sector = firstOwnSector(ui.kenv); sector > 0 && sector <= (int)ui.kenv.numSectors; ++sector)
			if (ui.isSectorShown(sector)) m_onGround |= rayToGround(groundsIn(ui.kenv, sector - 1, true), ui.camera.position, way, distance);
		m_mouse = ui.camera.position + way * distance;
		// Held still, a hill grows where it is, and not towards the camera
		if (down && m_pressed && mode == DROP && m_onGround && (way - m_way).len3() < 1e-4f && (ui.camera.position - m_from).len3() < 1e-3f) {
			const float y = groundBelow(groundsIn(ui.kenv, sectorAt(ui.kenv, m_aim) - 1, true), m_aim.x, m_aim.z, std::numeric_limits<float>::max());
			m_mouse = Vector3(m_aim.x, std::isnan(y) ? m_aim.y : std::max(y, m_aim.y), m_aim.z);
		}
		m_aim = m_mouse;
		m_way = way;
		m_from = ui.camera.position;
		if (down && !m_pressed) {
			m_message = m_onGround ? "" : "Point at a floor where things can be added.";
			m_next = now;
		}
		if (down && m_onGround && (int32_t)(now - m_next) >= 0) {
			if (mode == DROP) m_falling.push_back({ m_mouse, size, now }), m_next = now + NEXT_BALL;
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
	if (!down && m_falling.empty() && (!m_stroke.empty() || !m_work.empty())) finish(ui, map);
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
	ImGui::SetNextWindowSize(ImVec2(300.0f, 290.0f), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowPos(ImVec2(10.0f, 110.0f), ImGuiCond_FirstUseEver);
	if (ImGui::Begin("Terrain", &show)) {
		if (!possible) ImGui::TextWrapped("Nothing can be added to this level.");
		else {
			auto button = [&](const char* name, Mode which, const char* tip) {
				const bool on = mode == which;
				if (on) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive));
				if (ImGui::Button(name, ImVec2((ImGui::GetWindowContentRegionMax().x - ImGui::GetWindowContentRegionMin().x - ImGui::GetStyle().ItemSpacing.x * 2.0f) / 3.0f, 0.0f))) mode = on ? OFF : which;
				if (on) ImGui::PopStyleColor();
				ImGui::SetItemTooltip("%s", tip);
			};
			button("Drop", DROP, "Balls of matter fall down and pile up. Matter that touches becomes one hill.");
			ImGui::SameLine();
			button("Erase", ERASE, "Takes matter away. What was above it falls down.");
			ImGui::SameLine();
			button("Smooth", SMOOTH, "Makes bumps and edges softer.");
			ImGui::PushItemWidth(-ImGui::CalcTextSize("Steepest side").x - ImGui::GetStyle().ItemInnerSpacing.x);
			ImGui::SliderFloat("Ball size", &size, SMALLEST, BIGGEST, "%.0f m", ImGuiSliderFlags_AlwaysClamp);
			ImGui::SetItemTooltip("The mouse wheel changes it too.");
			ImGui::SliderFloat("Steepest side", &steepest, 15.0f, 60.0f, "%.0f degrees", ImGuiSliderFlags_AlwaysClamp);
			ImGui::SetItemTooltip("Where it is steeper, matter slides down. Friends and enemies probably walk up to 40 degrees.\nOnly changes what you touch from now on.");
			ImGui::PopItemWidth();
			ImGui::BeginDisabled(!canUndo());
			if (ImGui::Button("Undo")) undo(ui, map);
			ImGui::EndDisabled();
			ImGui::SetItemTooltip("Takes back the last time you held the mouse button.");
			if (!m_message.empty()) ImGui::TextWrapped("%s", m_message.c_str());
			ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
			ImGui::TextWrapped(mode == OFF ? "Choose what the mouse does. Flat grounds are in the Add window." : "Hold the left mouse button in the 3D view. Escape stops, then you can select things again.");
			ImGui::PopStyleColor();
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
	if (!active() || !m_onGround) return;
	const float radius = size * 0.5f;
	if (mode == ERASE) ball(m_mouse, radius, red);
	else if (mode == DROP) ball(m_mouse + Vector3(0.0f, radius + FALL, 0.0f), radius, orange);
	// The circle it will touch lies on the ground
	const auto grounds = groundsIn(ui.kenv, sectorAt(ui.kenv, m_mouse) - 1, true);
	Vector3 last;
	for (int i = 0; i <= 32; ++i) {
		const float angle = i * 6.2831853f / 32.0f;
		Vector3 next = m_mouse + Vector3(std::cos(angle) * radius, 0.0f, std::sin(angle) * radius);
		if (const float y = groundBelow(grounds, next.x, next.z, m_mouse.y + size); !std::isnan(y)) next.y = y;
		next.y += 0.06f;
		if (i) ui.gfx->drawLine3D(last, next, mode == ERASE ? red : mode == DROP ? orange : white);
		last = next;
	}
}
