#include "GameGrounds.h"
#include "AddThings.h"
#include "Terrain.h"

#include "KEnvironment.h"
#include "rwext.h"
#include "CoreClasses/CKDictionary.h"
#include "CoreClasses/CKGeometry.h"
#include "CoreClasses/CKLogic.h"
#include "CoreClasses/CKNode.h"

#include <algorithm>
#include <cfloat>
#include <climits>
#include <cmath>
#include <map>
#include <string>
#include <vector>

using namespace arthuritis;

namespace {
	std::map<int, std::vector<CGround*>> orders;	// of the grounds before the floors were cut. Only to compare

	const char* CUT_NAME = "new_cut_";	// and the name of the floor
	const float CLOSE = 0.06f;			// the border of a hill is a little below the floor
	const float OVERLAP = 0.02f;		// the floor ends where the hill is this close below it
	const float RESTING = 0.3f;			// a hill that is higher above the floor hangs in the air

	struct Point { float x, z; };
	using Shape = std::vector<Point>;	// convex

	struct Triangle {
		Vector3 a, b, c;
		float lowest;					// of the whole hill
		CKObject* hill = nullptr;
		bool heightAt(float x, float z, float& y) const
		{
			const float area = (b.x - a.x) * (c.z - a.z) - (c.x - a.x) * (b.z - a.z);
			if (std::abs(area) < 1e-6f) return false;
			const float u = ((x - a.x) * (c.z - a.z) - (c.x - a.x) * (z - a.z)) / area, v = ((b.x - a.x) * (z - a.z) - (x - a.x) * (b.z - a.z)) / area;
			if (u < -1e-4f || v < -1e-4f || u + v > 1.0001f) return false;
			y = a.y + u * (b.y - a.y) + v * (c.y - a.y);
			return true;
		}
	};

	// Triangles by square metre
	struct Field {
		std::map<std::pair<int, int>, std::vector<Triangle>> squares;
		void add(const Triangle& t)
		{
			for (int x = (int)std::floor(std::min({ t.a.x, t.b.x, t.c.x }) - 0.01f); x <= (int)std::floor(std::max({ t.a.x, t.b.x, t.c.x }) + 0.01f); ++x)
				for (int z = (int)std::floor(std::min({ t.a.z, t.b.z, t.c.z }) - 0.01f); z <= (int)std::floor(std::max({ t.a.z, t.b.z, t.c.z }) + 0.01f); ++z)
					squares[{ x, z }].push_back(t);
		}
		const std::vector<Triangle>* at(float x, float z) const
		{
			auto it = squares.find({ (int)std::floor(x), (int)std::floor(z) });
			return it != squares.end() ? &it->second : nullptr;
		}
	};

	float areaOf(const Shape& s)
	{
		float sum = 0.0f;
		for (size_t i = 0; i < s.size(); ++i) {
			const Point &p = s[i], &q = s[(i + 1) % s.size()];
			sum += p.x * q.z - q.x * p.z;
		}
		return sum * 0.5f;
	}

	// The part of a shape where side >= 0. New corners get `fixed` exactly, so that neighbours fit without a gap
	template <class Side, class Fix> Shape clip(const Shape& s, Side side, Fix fix)
	{
		Shape out;
		for (size_t i = 0; i < s.size(); ++i) {
			const Point &p = s[i], &q = s[(i + 1) % s.size()];
			const float a = side(p), b = side(q);
			if (a >= 0.0f) out.push_back(p);
			if (a > 0.0f && b < 0.0f || a < 0.0f && b > 0.0f) {
				const float t = a / (a - b);
				Point r = { p.x + (q.x - p.x) * t, p.z + (q.z - p.z) * t };
				fix(r);
				out.push_back(r);
			}
		}
		return out.size() >= 3 ? out : Shape();
	}
	Shape clipX(const Shape& s, float x, bool above) { return clip(s, [&](const Point& p) { return above ? p.x - x : x - p.x; }, [&](Point& p) { p.x = x; }); }
	Shape clipZ(const Shape& s, float z, bool above) { return clip(s, [&](const Point& p) { return above ? p.z - z : z - p.z; }, [&](Point& p) { p.z = z; }); }
	// The part of a shape inside a triangle that runs the same way round
	Shape clipTriangle(Shape s, const Shape& t)
	{
		const float way = areaOf(t) < 0.0f ? -1.0f : 1.0f;
		for (size_t i = 0; i < 3 && !s.empty(); ++i) {
			const Point &p = t[i], &q = t[(i + 1) % 3];
			s = clip(s, [&](const Point& r) { return way * ((q.x - p.x) * (r.z - p.z) - (q.z - p.z) * (r.x - p.x)); }, [](Point&) {});
		}
		return s;
	}

	// What is left of a shape outside of another one
	void cutOut(std::vector<Shape>& pieces, const Shape& hole)
	{
		const float way = areaOf(hole) < 0.0f ? -1.0f : 1.0f;
		std::vector<Shape> left;
		for (Shape piece : pieces)
			for (size_t i = 0; i < hole.size() && !piece.empty(); ++i) {
				const Point &p = hole[i], &q = hole[(i + 1) % hole.size()];
				auto side = [&](const Point& r) { return way * ((q.x - p.x) * (r.z - p.z) - (q.z - p.z) * (r.x - p.x)); };
				if (Shape outside = clip(piece, [&](const Point& r) { return -side(r); }, [](Point&) {}); std::abs(areaOf(outside)) > 1e-5f) left.push_back(std::move(outside));
				piece = clip(piece, side, [](Point&) {});
			}
		pieces = std::move(left);
	}

	// owner: the hill this floor belongs to. Only other hills that are higher make holes in it
	void cut(KEnvironment& kenv, int sector, CGround* floor, const Field& hills, const Field& floors, CKObject* owner)
	{
		const float least = owner ? OVERLAP : -CLOSE, border = owner ? OVERLAP : -OVERLAP;
		const AABoundingBox& box = floor->aabb;
		auto heightOf = [&](float x, float z, float& y) {
			for (auto& t : floor->triangles)
				if (Triangle{ floor->vertices[t.indices[0]], floor->vertices[t.indices[1]], floor->vertices[t.indices[2]] }.heightAt(x, z, y)) return true;
			return false;
		};
		// Does a hill lie on this floor here?
		auto covered = [&](float x, float z) {
			const auto* above = hills.at(x, z);
			float y, top;
			if (!above || !heightOf(x, z, y)) return false;
			for (const Triangle& hill : *above) {
				if (!hill.heightAt(x, z, top) || hill.hill == owner || top < y + least || hill.lowest > y + RESTING) continue;
				bool between = false;
				if (const auto* others = floors.at(x, z))
					for (const Triangle& other : *others)
						if (float there; other.heightAt(x, z, there) && there > y + RESTING && there < top + CLOSE) between = true;
				if (!between) return true;
			}
			return false;
		};
		auto triangleCovered = [&](const Point& a, const Point& b, const Point& c) {
			const Point middle = { (a.x + b.x + c.x) / 3.0f, (a.z + b.z + c.z) / 3.0f };
			if (!covered(middle.x, middle.z)) return false;
			for (const Point& p : { a, b, c })	// a little inside
				if (!covered(p.x + (middle.x - p.x) * 0.02f, p.z + (middle.z - p.z) * 0.02f)) return false;
			return true;
		};

		enum { FREE, GONE, KEEP_0, KEEP_1, KEEP_2, KEEP_3, PART };	// KEEP: the half at this corner stays
		std::map<std::pair<int, int>, int> squares;
		std::map<std::pair<int, int>, std::vector<Shape>> rests;
		// The exact pieces of a square that no hill covers
		auto restOf = [&](const Shape& square, const std::vector<Triangle>& list, float& whole) {
			std::vector<Shape> rest;
			whole = 0.0f;
			for (auto& t : floor->triangles) {
				const Triangle own = { floor->vertices[t.indices[0]], floor->vertices[t.indices[1]], floor->vertices[t.indices[2]] };
				std::vector<Shape> pieces = { clipTriangle(square, { { own.a.x, own.a.z }, { own.b.x, own.b.z }, { own.c.x, own.c.z } }) };
				if (pieces[0].empty() || std::abs(areaOf(pieces[0])) < 1e-5f) continue;
				whole += std::abs(areaOf(pieces[0]));
				for (const Triangle& hill : list) {
					if (hill.hill == owner) continue;
					// Both are flat, so is the difference
					auto above = [&](const Triangle& plane, const Point& p) {
						const float area = (plane.b.x - plane.a.x) * (plane.c.z - plane.a.z) - (plane.c.x - plane.a.x) * (plane.b.z - plane.a.z);
						const float u = ((p.x - plane.a.x) * (plane.c.z - plane.a.z) - (plane.c.x - plane.a.x) * (p.z - plane.a.z)) / area, v = ((plane.b.x - plane.a.x) * (p.z - plane.a.z) - (p.x - plane.a.x) * (plane.b.z - plane.a.z)) / area;
						return plane.a.y + u * (plane.b.y - plane.a.y) + v * (plane.c.y - plane.a.y);
					};
					Shape hole = { { hill.a.x, hill.a.z }, { hill.b.x, hill.b.z }, { hill.c.x, hill.c.z } };
					if (std::abs(areaOf(hole)) < 1e-4f) continue;
					hole = clip(hole, [&](const Point& p) { return above(hill, p) - above(own, p) - border; }, [](Point&) {});
					if (hole.empty() || std::abs(areaOf(hole)) < 1e-5f) continue;
					Point middle = { 0.0f, 0.0f };
					for (const Point& p : hole) middle.x += p.x / hole.size(), middle.z += p.z / hole.size();
					const float y = above(own, middle), top = above(hill, middle);
					if (hill.lowest > y + RESTING) continue;
					bool between = false;
					if (const auto* others = floors.at(middle.x, middle.z))
						for (const Triangle& other : *others)
							if (float there; other.heightAt(middle.x, middle.z, there) && there > y + RESTING && there < top + CLOSE) between = true;
					if (!between) cutOut(pieces, hole);
				}
				rest.insert(rest.end(), pieces.begin(), pieces.end());
			}
			return rest;
		};
		int lowX = INT_MAX, highX = INT_MIN, lowZ = INT_MAX, highZ = INT_MIN;
		for (auto& [square, list] : hills.squares) {
			const auto [x, z] = square;
			if (x + 1 <= box.lowCorner.x || x >= box.highCorner.x || z + 1 <= box.lowCorner.z || z >= box.highCorner.z) continue;
			const Point p[4] = { { (float)x, (float)z }, { x + 1.0f, (float)z }, { x + 1.0f, z + 1.0f }, { (float)x, z + 1.0f } };
			bool half[4];	// without corner i
			for (int i = 0; i < 4; ++i) half[i] = triangleCovered(p[(i + 1) % 4], p[(i + 2) % 4], p[(i + 3) % 4]);
			int kind = FREE;
			if (half[0] && half[2] || half[1] && half[3]) kind = GONE;
			else for (int i = 0; i < 4; ++i) if (half[i]) kind = KEEP_0 + i;
			if (kind != GONE) {
				float whole, left = 0.0f;
				auto rest = restOf({ p[0], p[1], p[2], p[3] }, list, whole);
				for (const Shape& piece : rest) left += std::abs(areaOf(piece));
				if (whole < 1e-4f || left > whole - 1e-3f) kind = FREE;
				else if (kind == FREE || left < 0.45f) kind = PART, rests[square] = std::move(rest);
			}
			if (kind == FREE) continue;
			squares[square] = kind;
			lowX = std::min(lowX, x), highX = std::max(highX, x + 1), lowZ = std::min(lowZ, z), highZ = std::max(highZ, z + 1);
		}
		if (squares.empty()) return;

		std::vector<Shape> triangles;
		for (auto& t : floor->triangles) {
			Shape s;
			for (int i = 0; i < 3; ++i) s.push_back({ floor->vertices[t.indices[i]].x, floor->vertices[t.indices[i]].z });
			if (std::abs(areaOf(s)) > 1e-5f) triangles.push_back(s);
		}
		const bool flat = std::all_of(floor->vertices.begin(), floor->vertices.end(), [&](const Vector3& v) { return std::abs(v.y - floor->vertices[0].y) < 0.001f; });
		const float way = triangles.empty() || areaOf(triangles[0]) >= 0.0f ? 1.0f : -1.0f;

		CGround* copy = kenv.cloneObject(floor, sector);
		kenv.setObjectName(copy, CUT_NAME + std::string(kenv.getObjectName(floor)));
		copy->triangles.clear();
		std::map<std::pair<float, float>, uint16_t> numbers;	// of new corners
		auto add = [&](Shape s) {
			if (s.size() < 3 || std::abs(areaOf(s)) < 1e-5f) return;
			if (areaOf(s) * way < 0.0f) std::reverse(s.begin(), s.end());
			std::vector<uint16_t> corners;
			for (const Point& p : s) {
				auto [it, isNew] = numbers.try_emplace({ p.x, p.z }, (uint16_t)copy->vertices.size());
				if (isNew) {
					float y = floor->vertices[0].y;
					if (!flat) heightOf(p.x, p.z, y);
					copy->vertices.push_back(Vector3(p.x, y, p.z));
				}
				corners.push_back(it->second);
			}
			for (size_t i = 2; i < corners.size(); ++i) copy->triangles.push_back({ { corners[0], corners[i - 1], corners[i] } });
		};
		// A piece of the floor inside the changed rectangle
		auto addPiece = [&](const Shape& piece) {
			float found = 0.0f;
			std::vector<Shape> parts;
			for (const Shape& t : triangles)
				if (Shape part = clipTriangle(piece, t); !part.empty()) found += std::abs(areaOf(part)), parts.push_back(std::move(part));
			if (flat && std::abs(found - std::abs(areaOf(piece))) < 1e-3f * std::abs(areaOf(piece))) add(piece);	// not at the border of the floor
			else for (Shape& part : parts) add(part);
		};

		// Around the rectangle the old triangles stay
		for (const Shape& t : triangles) {
			add(clipX(t, (float)lowX, false));
			add(clipX(t, (float)highX, true));
			const Shape middle = clipX(clipX(t, (float)lowX, true), (float)highX, false);
			add(clipZ(middle, (float)lowZ, false));
			add(clipZ(middle, (float)highZ, true));
		}
		// Inside, large rectangles where there is no hill
		std::map<std::pair<int, int>, bool> done;
		for (int z = lowZ; z < highZ; ++z)
			for (int x = lowX; x < highX; ++x) {
				const auto it = squares.find({ x, z });
				if (it != squares.end()) {
					if (it->second == GONE) continue;
					if (it->second == PART) {
						for (const Shape& piece : rests.at({ x, z })) add(piece);
						continue;
					}
					const Point p[4] = { { (float)x, (float)z }, { x + 1.0f, (float)z }, { x + 1.0f, z + 1.0f }, { (float)x, z + 1.0f } };
					const int i = it->second - KEEP_0;
					addPiece({ p[(i + 3) % 4], p[i], p[(i + 1) % 4] });
					continue;
				}
				if (done.count({ x, z })) continue;
				auto isFree = [&](int a, int b) { return !squares.count({ a, b }) && !done.count({ a, b }); };
				int toX = x + 1, toZ = z + 1;
				while (toX < highX && isFree(toX, z)) ++toX;
				for (bool more = true; more && toZ < highZ;) {
					for (int a = x; a < toX && more; ++a) more = isFree(a, toZ);
					if (more) ++toZ;
				}
				for (int b = z; b < toZ; ++b)
					for (int a = x; a < toX; ++a) done[{ a, b }] = true;
				addPiece({ { (float)x, (float)z }, { (float)toX, (float)z }, { (float)toX, (float)toZ }, { (float)x, (float)toZ } });
			}
		if (copy->vertices.size() > 0xFFF0) {	// never seen
			destroyObjects(kenv, { copy });
			return;
		}
		if (copy->triangles.empty()) {	// all of it lies in another hill
			destroyObjects(kenv, { copy });
			if (owner) floor->param2 &= ~1;
			return;
		}
		kenv.sectorObjects[sector].getFirst<CKMeshKluster>()->grounds.emplace_back(copy);
		floor->param2 &= ~1;	// the game leaves it out now
	}
}

int arthuritis::cutFloors(KEnvironment& kenv)
{
	restoreFloors(kenv);
	int count = 0;
	const auto things = groundsOfAdded(kenv);
	const int first = firstOwnSector(kenv);
	for (int number = std::max(first, 1); first > 0 && number <= (int)kenv.numSectors; ++number) {
		const int sector = number - 1;
		CKMeshKluster* meshes = kenv.sectorObjects[sector].getFirst<CKMeshKluster>();
		if (!meshes) continue;
		Field hills, floorField;
		for (CKObject* object : kenv.sectorObjects[sector].getClassType<CNode>().objects) {
			const auto model = isPile(kenv, object) || isTestHill(kenv, object) ? modelOfTerrain(object) : nullptr;
			if (!model) continue;
			const Matrix place = object->cast<CNode>()->getGlobalMatrix();
			std::vector<Vector3> corners;
			float lowest = FLT_MAX;
			for (const Vector3& v : model->atomic.geometry->verts) {
				corners.push_back(v.transform(place));
				lowest = std::min(lowest, corners.back().y);
			}
			for (auto& t : model->atomic.geometry->tris) hills.add({ corners[t.indices[0]], corners[t.indices[1]], corners[t.indices[2]], lowest, object });
		}
		if (hills.squares.empty()) continue;
		auto& order = orders[sector];
		for (auto& ref : meshes->grounds) order.push_back(ref.get());
		std::vector<std::pair<CGround*, CKObject*>> floors;
		for (auto& ref : meshes->grounds) {
			CGround* ground = ref.get();
			if (!ground || !(ground->param2 & 1) || ground->isSubclassOf<CDynamicGround>() || ground->triangles.empty()) continue;
			const std::string name = kenv.getObjectName(ground);
			if (isGroundOfTerrain(kenv, ground) && !name.starts_with("new_ground_")) {	// hills can lie over each other
				if (CNode* hill = findTerrain(kenv, name.substr(0, name.find("_floor")), sector)) floors.push_back({ ground, hill });
				continue;
			}
			if (!isGroundOfTerrain(kenv, ground) && std::find(things.begin(), things.end(), ground) != things.end()) continue;
			floors.push_back({ ground, nullptr });
			for (auto& t : ground->triangles) floorField.add({ ground->vertices[t.indices[0]], ground->vertices[t.indices[1]], ground->vertices[t.indices[2]], 0.0f });
		}
		for (auto& [floor, owner] : floors) {
			cut(kenv, sector, floor, hills, floorField, owner);
			count += !(floor->param2 & 1);
		}
	}
	return count;
}

int arthuritis::restoreFloors(KEnvironment& kenv)
{
	const auto orders = std::exchange(::orders, {});
	int count = 0;
	if (kenv.version != KEnvironment::KVERSION_ARTHUR || !kenv.levelLoaded) return 0;
	for (auto& sector : kenv.sectorObjects) {
		CKMeshKluster* meshes = sector.getFirst<CKMeshKluster>();
		if (!meshes) continue;
		std::vector<CKObject*> copies;
		for (auto& ref : meshes->grounds)
			if (ref && std::string_view(kenv.getObjectName(ref.get())).starts_with(CUT_NAME)) copies.push_back(ref.get());
			else if (ref && isGroundOfTerrain(kenv, ref.get())) ref->param2 |= 1;	// also those without a copy
		for (CKObject* copy : copies) {
			const std::string name = kenv.getObjectName(copy) + std::string_view(CUT_NAME).size();
			for (auto& ref : meshes->grounds)
				if (ref && name == kenv.getObjectName(ref.get()) && ref->aabb.lowCorner == copy->cast<CGround>()->aabb.lowCorner && ref->aabb.highCorner == copy->cast<CGround>()->aabb.highCorner) ref->param2 |= 1;
		}
		std::erase_if(meshes->grounds, [&](auto& ref) { return std::find(copies.begin(), copies.end(), (CKObject*)ref.get()) != copies.end(); });
		if (!copies.empty()) destroyObjects(kenv, copies);
		count += (int)copies.size();
		// The same order as before: PCs that edit together compare it
		if (const auto it = orders.find((int)(&sector - kenv.sectorObjects.data())); it != orders.end() && it->second.size() == meshes->grounds.size()) {
			std::map<CGround*, size_t> placeOf;
			for (size_t i = 0; i < it->second.size(); ++i) placeOf[it->second[i]] = i;
			if (std::all_of(meshes->grounds.begin(), meshes->grounds.end(), [&](auto& ref) { return placeOf.count(ref.get()); }))
				std::stable_sort(meshes->grounds.begin(), meshes->grounds.end(), [&](auto& a, auto& b) { return placeOf[a.get()] < placeOf[b.get()]; });
		}
	}
	return count;
}
