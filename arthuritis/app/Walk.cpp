#include "Walk.h"

#include "EditorInterface.h"
#include "EditorShell.h"
#include "KEnvironment.h"
#include "CoreClasses/CKLogic.h"
#include "CoreClasses/CKNode.h"

#include <SDL2/SDL.h>

#include <algorithm>
#include <cmath>
#include <set>

using namespace arthuritis;
using EditorUI::EditorInterface;

void Walk::start(EditorInterface& ui)
{
	active = true;
	onFloor = m_landed = false;
	m_fall = m_smooth = 0.0f;
	m_eyes = m_safe = ui.camera.position;
}

// Floors and walls around a place. All sectors count, also hidden ones: otherwise the way would end at the border of a sector
void Walk::collect(KEnvironment& kenv, const Vector3& feet, float reach)
{
	m_walls.clear();
	m_floors.clear();
	std::set<CGround*> done;	// moving grounds are in the list of every sector
	std::vector<Vector3> points;
	auto add = [&](CGround* ground) {
		if (!ground || !done.insert(ground).second) return;
		points = ground->vertices;
		if (CDynamicGround* moving = ground->dyncast<CDynamicGround>()) {
			const Matrix place = moving->getTransform();
			for (Vector3& p : points) p = p.transform(place);
		}
		float x0 = INFINITY, x1 = -INFINITY, z0 = INFINITY, z1 = -INFINITY;
		for (const Vector3& p : points) {
			x0 = std::min(x0, p.x); x1 = std::max(x1, p.x);
			z0 = std::min(z0, p.z); z1 = std::max(z1, p.z);
		}
		if (feet.x < x0 - reach || feet.x > x1 + reach || feet.z < z0 - reach || feet.z > z1 + reach) return;
		auto near = [&](const Vector3& a, const Vector3& b, const Vector3& c) {
			return std::min({ a.x, b.x, c.x }) <= feet.x + reach && std::max({ a.x, b.x, c.x }) >= feet.x - reach &&
				std::min({ a.z, b.z, c.z }) <= feet.z + reach && std::max({ a.z, b.z, c.z }) >= feet.z - reach;
		};
		for (auto& t : ground->triangles) {
			const Vector3 &a = points[t.indices[0]], &b = points[t.indices[1]], &c = points[t.indices[2]];
			if (near(a, b, c) && std::abs((b - a).cross(c - a).normal().y) > 0.2f)
				m_floors.push_back({ a, b, c });
		}
		for (auto& w : ground->finiteWalls) {
			const Vector3 &a = points[w.baseIndices[0]], &b = points[w.baseIndices[1]];
			if (near(a, b, b))
				m_walls.push_back({ a, b, std::min({ a.y, b.y, a.y + w.heights[0], b.y + w.heights[1] }), std::max({ a.y, b.y, a.y + w.heights[0], b.y + w.heights[1] }) });
		}
		// Endless walls: only close to the height of their floor, because the levels have several floors above each other
		for (auto& w : ground->infiniteWalls) {
			const Vector3 &a = points[w.baseIndices[0]], &b = points[w.baseIndices[1]];
			if (near(a, b, b))
				m_walls.push_back({ a, b, std::min(a.y, b.y) - 0.5f, std::max(a.y, b.y) + 8.0f });
		}
	};
	auto addSector = [&](const KObjectList& objects) {
		if (CKMeshKluster* kluster = objects.getFirst<CKMeshKluster>())
			for (auto& ground : kluster->grounds) add(ground.get());
	};
	addSector(kenv.levelObjects);
	for (auto& sector : kenv.sectorObjects) addSector(sector);
}

bool Walk::floorBelow(const Vector3& feet, float& height) const
{
	bool found = false;
	for (auto& [a, b, c] : m_floors) {
		const float area = (b.x - a.x) * (c.z - a.z) - (c.x - a.x) * (b.z - a.z);
		if (std::abs(area) < 1e-6f) continue;
		const float u = ((feet.x - a.x) * (c.z - a.z) - (c.x - a.x) * (feet.z - a.z)) / area;
		const float v = ((b.x - a.x) * (feet.z - a.z) - (feet.x - a.x) * (b.z - a.z)) / area;
		if (u < -1e-3f || v < -1e-3f || u + v > 1.001f) continue;
		const float y = a.y + u * (b.y - a.y) + v * (c.y - a.y);
		if (y <= feet.y + STEP && (!found || y > height)) {
			height = y;
			found = true;
		}
	}
	return found;
}

bool Walk::wallBetween(const Vector3& from, const Vector3& to) const
{
	auto side = [](const Vector3& a, const Vector3& b, const Vector3& p) { return (b.x - a.x) * (p.z - a.z) - (b.z - a.z) * (p.x - a.x); };
	return std::any_of(m_walls.begin(), m_walls.end(), [&](const Wall& wall) {
		return blocks(wall, to.y) && side(wall.a, wall.b, from) * side(wall.a, wall.b, to) < 0.0f && side(from, to, wall.a) * side(from, to, wall.b) <= 0.0f;
	});
}

void Walk::pushOut(Vector3& feet) const
{
	for (int round = 0; round < 3; ++round)
		for (auto& wall : m_walls) {
			// Low ones are steps, and the wall of a cliff ends at the floor above it
			if (!blocks(wall, feet.y)) continue;
			const float dx = wall.b.x - wall.a.x, dz = wall.b.z - wall.a.z, length = dx * dx + dz * dz;
			const float t = length > 0.0f ? std::clamp(((feet.x - wall.a.x) * dx + (feet.z - wall.a.z) * dz) / length, 0.0f, 1.0f) : 0.0f;
			const float x = feet.x - (wall.a.x + dx * t), z = feet.z - (wall.a.z + dz * t), distance = std::sqrt(x * x + z * z);
			if (distance >= RADIUS || distance < 1e-5f) continue;
			feet.x += x / distance * (RADIUS - distance);
			feet.z += z / distance * (RADIUS - distance);
		}
}

bool Walk::move(EditorInterface& ui, const EditorUI::CameraKeys& keys, float seconds)
{
	if (ui.kenv.version != KEnvironment::KVERSION_ARTHUR || !ui.kenv.levelLoaded) return active = false;
	if (m_levelLoads != ui.levelLoads) {
		m_levelLoads = ui.levelLoads;
		active = false;
	}
	Vector3& camera = ui.camera.position;
	bool jump = false;
	if (keys.spacePressed) {
		const uint32_t now = SDL_GetTicks();
		if (m_lastSpace != 0 && now - m_lastSpace <= 300) {
			m_lastSpace = 0;
			if (active) active = false;
			else start(ui);
			return active;
		}
		m_lastSpace = now;
		jump = true;
	}
	if (!active) return false;
	if ((camera - m_eyes).len3() > 0.5f) return active = false;	// "Fly there" moved the camera

	seconds = std::min(seconds, 0.1f);
	Vector3 feet(camera.x, camera.y - EYES - m_smooth, camera.z);
	Vector3 way = keys.way;	// level, at most 1 long
	if (way.len3() > 1.0f) way = way.normal();
	const Vector3 step = way * ((keys.fast ? FAST : SPEED) * seconds);
	collect(ui.kenv, feet, step.len3() + 1.0f);
	if (jump && onFloor) {
		m_fall = JUMP;
		onFloor = false;
	}

	// Small parts, so that no wall is skipped
	const int parts = std::max(1, (int)std::ceil(step.len3() / 0.1f));
	for (int i = 0; i < parts; ++i) {
		const Vector3 from = feet;
		feet += step * (1.0f / parts);
		pushOut(feet);
		if (wallBetween(from, feet)) feet = from;	// a narrow corner pushed it to the other side
		float height;
		if (onFloor && floorBelow(feet, height) && feet.y - height <= STEP) {
			m_smooth += feet.y - height;
			feet.y = height;
		}
		else onFloor = false;
	}
	if (!onFloor) {
		const float before = feet.y;
		m_fall -= GRAVITY * seconds;
		m_fall = std::max(m_fall, -40.0f);
		float height;
		// The floor is searched from where the fall starts, so that a fast fall cannot pass it
		const bool floor = floorBelow(feet, height);
		feet.y += m_fall * seconds;
		if (floor && m_fall <= 0.0f && feet.y <= height) {
			m_smooth += std::min(0.0f, before - height);
			feet.y = height;
			m_fall = 0.0f;
			onFloor = true;
		}
	}
	else m_fall = 0.0f;
	m_smooth *= std::exp(-15.0f * seconds);
	if (std::abs(m_smooth) < 0.001f) m_smooth = 0.0f;
	camera = Vector3(feet.x, feet.y + EYES + m_smooth, feet.z);
	if (onFloor) {
		m_safe = Vector3(camera.x, feet.y + EYES, camera.z);
		m_landed = true;
	}
	else if (camera.y < m_safe.y - 80.0f) {
		// Nothing below: back to the last floor. Without one, back to the start and flying again
		camera = m_safe;
		m_fall = m_smooth = 0.0f;
		++rescued;
		active = m_landed;
	}
	m_eyes = camera;
	return true;
}

float Walk::feet(const EditorInterface& ui) const
{
	return ui.camera.position.y - EYES - m_smooth;
}
