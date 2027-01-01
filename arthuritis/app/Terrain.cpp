#include "Terrain.h"
#include "AddThings.h"
#include "WalkingMap.h"

#include "EditorInterface.h"
#include "KEnvironment.h"
#include "rwext.h"
#include "CoreClasses/CKDictionary.h"
#include "CoreClasses/CKGeometry.h"
#include "CoreClasses/CKGraphical.h"
#include "CoreClasses/CKLogic.h"
#include "CoreClasses/CKNode.h"

#include <fmt/format.h>
#include <imgui/imgui.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string_view>

using namespace arthuritis;
using EditorUI::EditorInterface;

namespace {
	const char *GROUND_NAME = "new_ground_", *HILL_NAME = "new_hill_", *PILE_NAME = "new_pile_", *FLOOR_END = "_floor";
	const float STEEPEST_GROUND = 60.5f;	// the game has no steeper ground: those parts only get walls
	const float PIECE = 8.0f;				// the grounds of the game are small too: 366 triangles at most
	const float DEGREES = 57.2957795f;
	const float HILL_HEIGHT = 4.0f, HILL_TOP = 3.0f;	// half of the flat part
	const float HILL_SLOPES[4] = { 20.0f, 35.0f, 45.0f, 55.0f };	// to high x, high z, low x, low z

	struct Shape {
		std::vector<Vector3> corners;
		std::vector<std::array<float, 2>> picture;	// in metres
		std::vector<float> light;
		std::vector<std::array<uint16_t, 3>> triangles;	// counter-clockwise from outside

		// Four corners, counter-clockwise from outside
		void face(const Vector3& a, const Vector3& b, const Vector3& c, const Vector3& d, float brightness)
		{
			const uint16_t first = (uint16_t)corners.size();
			const Vector3 right = (b - a).normal(), up = (b - a).cross(c - a).normal().cross(right);
			for (const Vector3& corner : { a, b, c, d }) {
				corners.push_back(corner);
				picture.push_back({ (corner - a).dot(right), (corner - a).dot(up) });
				light.push_back(brightness);
			}
			triangles.push_back({ first, (uint16_t)(first + 1), (uint16_t)(first + 2) });
			triangles.push_back({ first, (uint16_t)(first + 2), (uint16_t)(first + 3) });
		}

		// A flat top, four sides down to a bigger or equally big bottom at y = 0. out: how much bigger to high x, high z, low x, low z
		void block(float x, float y, float z, const float (&out)[4], const float (&sides)[4], bool closed)
		{
			const Vector3 top[4] = { { x, y, z }, { x, y, -z }, { -x, y, -z }, { -x, y, z } };
			const Vector3 bottom[4] = { { x + out[0], 0, z + out[1] }, { x + out[0], 0, -z - out[3] }, { -x - out[2], 0, -z - out[3] }, { -x - out[2], 0, z + out[1] } };
			face(top[0], top[1], top[2], top[3], 1.0f);
			face(bottom[0], bottom[1], top[1], top[0], sides[0]);
			face(bottom[3], bottom[0], top[0], top[3], sides[1]);
			face(bottom[2], bottom[3], top[3], top[2], sides[2]);
			face(bottom[1], bottom[2], top[2], top[1], sides[3]);
			if (closed) face(bottom[3], bottom[2], bottom[1], bottom[0], 0.4f);
		}
	};

	Shape flatGround(const std::array<int, 3>& size)
	{
		Shape shape;
		shape.block(size[0] * 0.5f, (float)size[1], size[2] * 0.5f, { 0, 0, 0, 0 }, { 0.75f, 0.65f, 0.6f, 0.7f }, true);
		return shape;
	}

	// Each side has its own slope, and the steeper ones are darker
	Shape testHill()
	{
		float out[4];
		for (int i = 0; i < 4; ++i) out[i] = HILL_HEIGHT / std::tan(HILL_SLOPES[i] / DEGREES);
		Shape shape;
		shape.block(HILL_TOP, HILL_HEIGHT, HILL_TOP, out, { 0.85f, 0.65f, 0.45f, 0.25f }, false);
		return shape;
	}

	// The part of the floor of a sector that covers the most, to take its picture from
	CKAnyGeometry* modelOfFloor(KEnvironment& kenv, int sector)
	{
		CSGSectorRoot* root = sector >= 0 && sector < (int)kenv.sectorObjects.size() ? kenv.sectorObjects[sector].getFirst<CSGSectorRoot>() : nullptr;
		CKAnyGeometry* best = nullptr;
		float most = 0.0f;
		for (CKAnyGeometry* geo = root ? root->geometry.get() : nullptr; geo; geo = geo->nextGeo.get()) {
			RwGeometry* model = geo->clump ? geo->clump->atomic.geometry.get() : nullptr;
			if (!model || !geo->material || model->texSets.empty() || model->colors.empty() || model->materialList.materials.size() != 1) continue;
			float area = 0.0f;
			for (auto& triangle : model->tris) {
				const Vector3 a = model->verts[triangle.indices[0]], b = model->verts[triangle.indices[1]], c = model->verts[triangle.indices[2]];
				area += std::abs((b - a).cross(c - a).y);
			}
			if (area > most) most = area, best = geo;
		}
		return best;
	}

	// How often the picture repeats in a metre, and the usual color
	float pictureScale(const RwGeometry& model)
	{
		std::vector<float> scales;
		for (auto& triangle : model.tris) {
			const int a = triangle.indices[0], b = triangle.indices[1];
			const float length = (model.verts[b] - model.verts[a]).len3();
			if (length > 0.01f) scales.push_back(std::hypot(model.texSets[0][b][0] - model.texSets[0][a][0], model.texSets[0][b][1] - model.texSets[0][a][1]) / length);
		}
		if (scales.empty()) return 0.25f;
		std::nth_element(scales.begin(), scales.begin() + scales.size() / 2, scales.end());
		return std::max(scales[scales.size() / 2], 0.01f);
	}

	uint32_t shaded(const std::array<float, 4>& color, float light)
	{
		uint32_t result = 0;
		for (int i = 0; i < 4; ++i) result |= (uint32_t)std::clamp(std::lround(color[i] * (i < 3 ? light : 1.0f)), 0L, 255L) << (8 * i);
		return result;
	}

	// like: a model with the picture, the color and the settings
	std::shared_ptr<RwMiniClump> makeModel(const Shape& shape, const RwMiniClump& like, float scale, const std::array<float, 4>& color)
	{
		auto clump = std::make_shared<RwMiniClump>(like);
		auto model = std::make_shared<RwGeometry>(*like.atomic.geometry);
		clump->atomic.geometry = model;
		model->nativeVersion = nullptr;
		model->norms.clear();
		model->hasNormals = 0;
		model->flags &= ~(RwGeometry::RWGEOFLAG_NORMALS | RwGeometry::RWGEOFLAG_LIGHT);
		model->verts = shape.corners;
		model->numVerts = (uint32_t)shape.corners.size();
		model->numTris = (uint32_t)shape.triangles.size();
		model->colors.clear();
		for (float light : shape.light) model->colors.push_back(shaded(color, light));
		for (auto& set : model->texSets) {
			set.clear();
			for (auto& place : shape.picture) set.push_back({ place[0] * scale, place[1] * scale });
		}
		// The same order as the floor of the test level: the list for the graphics card runs the other way round
		auto mesh = std::make_unique<RwExtBinMesh>();
		mesh->totalIndices = 3 * model->numTris;
		mesh->meshes.emplace_back().material = 0;
		model->tris.clear();
		for (auto& [a, b, c] : shape.triangles) {
			model->tris.push_back({ { b, a, c }, 0 });
			for (uint16_t corner : { a, b, c }) mesh->meshes[0].indices.push_back(corner);
		}
		std::erase_if(model->extensions.exts, [&](auto& part) { return part->getType() == mesh->getType(); });
		model->extensions.exts.push_back(std::move(mesh));
		AABoundingBox box;
		for (const Vector3& corner : shape.corners) box.mergePoint(corner);
		model->spherePos = (box.lowCorner + box.highCorner) * 0.5f;
		model->sphereRadius = 0.0f;
		for (const Vector3& corner : shape.corners) model->sphereRadius = std::max(model->sphereRadius, (corner - model->spherePos).len3());
		return clump;
	}

	RwGeometry* modelOf(CKObject* object)
	{
		CNode* node = object ? object->dyncast<CNode>() : nullptr;
		CKAnyGeometry* geo = node ? node->geometry.get() : nullptr;
		return geo && geo->clump ? geo->clump->atomic.geometry.get() : nullptr;
	}

	std::string freeTerrain(KEnvironment& kenv, const char* start)
	{
		std::set<std::string> used;
		for (auto& sector : kenv.sectorObjects)
			for (CKObject* object : sector.getClassType<CNode>().objects) used.insert(kenv.getObjectName(object));
		for (int i = 1;; ++i)
			if (std::string name = fmt::format("{}{:02}", start, i); !used.count(name)) return name;
	}

	CGround* newGround(KEnvironment& kenv, int sector, const std::string& name)
	{
		CGround* ground = kenv.createObject<CGround>(sector);
		nameNew(kenv, ground, name);
		ground->x2sectorObj = kenv.levelObjects.getClassType<CKSector>().objects.at(sector + 1)->cast<CKSector>();
		kenv.sectorObjects[sector].getFirst<CKMeshKluster>()->grounds.emplace_back(ground);
		return ground;
	}

	// Parts that are not too steep can be walked on. Wherever they end above the lowest point, a wall goes down from the edge.
	// A pile gets a ground for every piece of it, everything else only one
	void makeGrounds(KEnvironment& kenv, CNode* node)
	{
		const RwGeometry* model = modelOf(node);
		const Matrix place = node->getGlobalMatrix();
		if (!model) return;
		std::vector<Vector3> corners;
		float bottom = std::numeric_limits<float>::infinity();
		for (const Vector3& vertex : model->verts) {
			corners.push_back(vertex.transform(place));
			if (!std::isfinite(corners.back().x + corners.back().y + corners.back().z)) return;
			bottom = std::min(bottom, corners.back().y);
		}
		// The model can have corners of its own for each face, because of the picture. The ground needs them only once
		std::map<std::array<long, 3>, int> known;
		std::vector<Vector3> points;
		auto number = [&](const Vector3& corner) {
			auto [it, isNew] = known.try_emplace({ std::lround(corner.x * 1000.0f), std::lround(corner.y * 1000.0f), std::lround(corner.z * 1000.0f) }, (int)points.size());
			if (isNew) points.push_back(corner);
			return it->second;
		};
		const bool mirrored = Vector3(place._11, place._12, place._13).cross(Vector3(place._21, place._22, place._23)).dot(Vector3(place._31, place._32, place._33)) < 0.0f;
		const bool pieces = isPile(kenv, node);
		using Part = std::pair<int, int>;
		std::map<Part, std::vector<std::array<int, 3>>> parts;
		std::map<std::pair<int, int>, Part> edges;
		for (auto& triangle : model->tris) {
			std::array<uint16_t, 3> t = { triangle.indices[1], triangle.indices[0], triangle.indices[2] };	// counter-clockwise from outside
			if (mirrored) std::swap(t[0], t[1]);
			const Vector3 up = (corners[t[1]] - corners[t[0]]).cross(corners[t[2]] - corners[t[0]]);
			if (up.len3() < 1e-5f || up.y / up.len3() < std::cos(STEEPEST_GROUND / DEGREES)) continue;
			const std::array<int, 3> own = { number(corners[t[0]]), number(corners[t[1]]), number(corners[t[2]]) };
			if (own[0] == own[1] || own[1] == own[2] || own[0] == own[2]) continue;
			const Vector3 middle = (model->verts[t[0]] + model->verts[t[1]] + model->verts[t[2]]) * (1.0f / 3.0f);
			const Part part = pieces ? Part((int)std::floor(middle.x / PIECE), (int)std::floor(middle.z / PIECE)) : Part(0, 0);
			parts[part].push_back(own);
			for (int i = 0; i < 3; ++i) edges[{ own[i], own[(i + 1) % 3] }] = part;
		}
		if (parts.empty()) parts[{ 0, 0 }];	// it lies on its side

		// As many grounds as there are parts
		const int sector = kenv.getObjectSector(node);
		auto grounds = groundsOfTerrain(kenv, node);
		const std::string name = std::string(kenv.getObjectName(node)) + FLOOR_END;
		std::set<std::string> used;
		for (CGround* ground : grounds) used.insert(kenv.getObjectName(ground));
		for (int i = 1; grounds.size() < parts.size(); ++i)
			if (const std::string one = i == 1 ? name : fmt::format("{}_{:02}", name, i); !used.count(one)) grounds.push_back(newGround(kenv, sector, one));
		CKMeshKluster* meshes = kenv.sectorObjects[sector].getFirst<CKMeshKluster>();
		CKSector* owner = kenv.levelObjects.getClassType<CKSector>().objects.at(sector + 1)->cast<CKSector>();
		if (grounds.size() > parts.size()) {
			const std::vector<CKObject*> gone(grounds.begin() + parts.size(), grounds.end());
			grounds.resize(parts.size());
			std::erase_if(meshes->grounds, [&](auto& ref) { return std::find(gone.begin(), gone.end(), (CKObject*)ref.get()) != gone.end(); });
			destroyObjects(kenv, gone);
		}

		size_t next = 0;
		std::map<Part, CGround*> groundOf;
		std::map<Part, std::map<int, uint16_t>> ownNumbers;
		auto cornerOf = [&](const Part& part, int point) {
			CGround* ground = groundOf.at(part);
			auto [it, isNew] = ownNumbers[part].try_emplace(point, (uint16_t)ground->vertices.size());
			if (isNew) {
				ground->vertices.push_back(points[point]);
				ground->aabb.mergePoint(points[point]);
			}
			return it->second;
		};
		for (auto& [part, triangles] : parts) {
			CGround* ground = groundOf[part] = grounds[next++];
			ground->editing = std::nullopt;
			ground->triangles.clear();
			ground->vertices.clear();
			ground->infiniteWalls.clear();
			ground->finiteWalls.clear();
			ground->aabb = AABoundingBox();
			ground->param3 = ground->param4 = 0.0f;
			for (auto& t : triangles) ground->triangles.push_back({ { cornerOf(part, t[0]), cornerOf(part, t[1]), cornerOf(part, t[2]) } });
			if (ground->vertices.empty()) ground->aabb.mergePoint(place.getTranslationVector());
		}
		for (auto& [edge, part] : edges) {
			const auto [a, b] = edge;
			if (edges.count({ b, a })) continue;
			const float downA = bottom - points[a].y, downB = bottom - points[b].y;
			if (std::min(downA, downB) > -0.05f) continue;
			CGround* ground = groundOf.at(part);
			ground->finiteWalls.push_back({ { cornerOf(part, b), cornerOf(part, a) }, { downB, downA } });	// walls that go down run the other way round
			ground->param3 = std::min({ ground->param3, downA, downB });
		}

		// The game may not look outside of these boxes. They only grow
		for (CGround* ground : grounds)
			for (AABoundingBox* box : { &meshes->aabb, &owner->boundaries })
				for (const Vector3& corner : { ground->aabb.lowCorner, ground->aabb.highCorner }) box->mergePoint(corner);
	}

	CNode* newTerrainNode(KEnvironment& kenv, int to, const std::string& name, std::shared_ptr<RwMiniClump> model, const Matrix& place)
	{
		CSGSectorRoot* root = kenv.sectorObjects[to].getFirst<CSGSectorRoot>();
		CKAnyGeometry* like = modelOfFloor(kenv, to);
		if (!root || !root->child || !like || !kenv.sectorObjects[to].getFirst<CKMeshKluster>()) return nullptr;
		CNode* node = kenv.createObject<CNode>(to);
		node->unk1 = 0x100;	// like the big visible scenery of the game. 4 would be hidden, 0x80 is for models that vanish far away
		node->ogUnkFloat = 2500.0f;	// 50 metres, squared
		node->parent = root;
		node->next = root->child->next;	// the first child is the background
		root->child->next = node;
		CKAnyGeometry* geo = static_cast<CKAnyGeometry*>(kenv.cloneObject<CKObject>(like, to));
		CMaterial* material = kenv.cloneObject(like->material.get(), to);
		material->geometry = geo;
		geo->material = material;
		geo->nextGeo = nullptr;
		geo->clump = std::move(model);
		node->geometry = geo;
		node->transform = place;
		for (CKObject* object : { (CKObject*)node, (CKObject*)geo, (CKObject*)material }) nameNew(kenv, object, name);
		return node;
	}

	std::array<float, 4> colorOfFloor(const RwGeometry& floor)
	{
		std::array<float, 4> color = {};
		for (uint32_t one : floor.colors)
			for (int i = 0; i < 4; ++i) color[i] += (float)((one >> (8 * i)) & 255) / floor.colors.size();
		return color;
	}
}

std::string arthuritis::whyNoTerrain(KEnvironment& kenv, const Vector3& place)
{
	const int sector = sectorAt(kenv, place);
	if (sector <= 0) return "Nothing can be added to this level.";
	if (!modelOfFloor(kenv, sector - 1)) return "This sector has no floor to take the picture from.";
	return "";
}

CNode* arthuritis::addTerrain(EditorInterface& ui, TerrainKind kind, const Vector3& place)
{
	auto& kenv = ui.kenv;
	if (!whyNoTerrain(kenv, place).empty()) return nullptr;
	const int to = sectorAt(kenv, place) - 1;
	const RwMiniClump& floor = *modelOfFloor(kenv, to)->clump;
	Matrix start = Matrix::getIdentity();
	start.setTranslation(place);
	CNode* node = newTerrainNode(kenv, to, freeTerrain(kenv, kind == TerrainKind::GROUND ? GROUND_NAME : HILL_NAME),
		makeModel(kind == TerrainKind::GROUND ? flatGround({ 10, 1, 10 }) : testHill(), floor, pictureScale(*floor.atomic.geometry), colorOfFloor(*floor.atomic.geometry)), start);
	if (node) terrainMoved(ui, node);
	ui.progeocache.clear();
	return node;
}

bool arthuritis::isTestHill(const KEnvironment& kenv, CKObject* object)
{
	return object && object->isSubclassOf<CNode>() && std::string_view(kenv.getObjectName(object)).starts_with(HILL_NAME);
}

bool arthuritis::isPile(const KEnvironment& kenv, CKObject* object)
{
	return object && object->isSubclassOf<CNode>() && std::string_view(kenv.getObjectName(object)).starts_with(PILE_NAME);
}

bool arthuritis::isTerrain(const KEnvironment& kenv, CKObject* object)
{
	return isTestHill(kenv, object) || isPile(kenv, object) || (object && object->isSubclassOf<CNode>() && std::string_view(kenv.getObjectName(object)).starts_with(GROUND_NAME));
}

bool arthuritis::isGroundOfTerrain(const KEnvironment& kenv, CGround* ground)
{
	const std::string_view name = ground ? kenv.getObjectName(ground) : "";
	return (name.starts_with(GROUND_NAME) || name.starts_with(HILL_NAME) || name.starts_with(PILE_NAME)) && name.find(FLOOR_END) != name.npos;
}

std::vector<CGround*> arthuritis::groundsOfTerrain(KEnvironment& kenv, CKObject* terrain)
{
	std::vector<CGround*> grounds;
	const int sector = isTerrain(kenv, terrain) ? kenv.getObjectSector(terrain) : -1;
	if (sector < 0) return grounds;
	const std::string name = std::string(kenv.getObjectName(terrain)) + FLOOR_END;
	for (CKObject* object : kenv.sectorObjects[sector].getClassType<CGround>().objects)
		if (const std::string_view own = kenv.getObjectName(object); own.starts_with(name) && (own.size() == name.size() || own[name.size()] == '_')) grounds.push_back(object->cast<CGround>());
	return grounds;
}

void arthuritis::terrainMoved(EditorInterface& ui, CKObject* terrain)
{
	if (!isTerrain(ui.kenv, terrain)) return;
	const auto before = blockedByTerrain(ui, groundsOfTerrain(ui.kenv, terrain));
	makeGrounds(ui.kenv, terrain->cast<CNode>());
	ui.gndmdlcache.clear();
	terrainOnMap(ui, before);
}

std::shared_ptr<RwMiniClump> arthuritis::makePileModel(KEnvironment& kenv, int sector, const TerrainShape& shape, const Vector3& origin)
{
	CKAnyGeometry* like = modelOfFloor(kenv, sector);
	if (!like) return nullptr;
	const RwGeometry& floor = *like->clump->atomic.geometry;
	// The picture is a flat projection from above. The biggest triangle of the floor says where it starts
	float most = 0.0f;
	std::array<float, 3> u = { 0.25f, 0.0f, 0.0f }, v = { 0.0f, 0.25f, 0.0f };	// u = u0 x + u1 z + u2
	for (auto& triangle : floor.tris) {
		const Vector3 &a = floor.verts[triangle.indices[0]], &b = floor.verts[triangle.indices[1]], &c = floor.verts[triangle.indices[2]];
		const float area = (b.x - a.x) * (c.z - a.z) - (c.x - a.x) * (b.z - a.z);
		if (std::abs(area) <= most * 1.001f) continue;
		most = std::abs(area);
		for (int i = 0; i < 2; ++i) {
			auto& set = floor.texSets[0];
			const float p = set[triangle.indices[0]][i], q = set[triangle.indices[1]][i] - p, r = set[triangle.indices[2]][i] - p;
			const float x = (q * (c.z - a.z) - r * (b.z - a.z)) / area, z = (r * (b.x - a.x) - q * (c.x - a.x)) / area;
			(i ? v : u) = { x, z, p - x * a.x - z * a.z };
		}
	}
	Shape own;
	own.triangles = shape.triangles;
	own.light = shape.light;
	// Small numbers, but moved by whole pictures, so that the border stays invisible
	const float startU = std::floor(u[0] * origin.x + u[1] * origin.z + u[2]), startV = std::floor(v[0] * origin.x + v[1] * origin.z + v[2]);
	for (const Vector3& corner : shape.corners) {
		own.corners.push_back(corner - origin);
		own.picture.push_back({ u[0] * corner.x + u[1] * corner.z + u[2] - startU, v[0] * corner.x + v[1] * corner.z + v[2] - startV });
	}
	return makeModel(own, *like->clump, 1.0f, colorOfFloor(floor));
}

std::string arthuritis::freePileName(KEnvironment& kenv) { return freeTerrain(kenv, PILE_NAME); }

CNode* arthuritis::findTerrain(KEnvironment& kenv, const std::string& name, int sector)
{
	for (int i = 0; i < (int)kenv.sectorObjects.size(); ++i)
		if (sector == -1 || i == sector)
			for (CKObject* object : kenv.sectorObjects[i].getClassType<CNode>().objects)
				if (name == kenv.getObjectName(object)) return object->cast<CNode>();
	return nullptr;
}

std::shared_ptr<RwMiniClump> arthuritis::modelOfTerrain(CKObject* terrain)
{
	return modelOf(terrain) ? terrain->cast<CNode>()->geometry->clump : nullptr;
}

CNode* arthuritis::setPile(EditorInterface& ui, const std::string& name, int sector, std::shared_ptr<RwMiniClump> model, const Matrix& place)
{
	auto& kenv = ui.kenv;
	CNode* node = findTerrain(kenv, name, sector);
	if (node && modelOf(node)) {
		ui.progeocache.forget(modelOf(node));
		node->geometry->clump = std::move(model);
		node->transform = place;
	}
	else node = newTerrainNode(kenv, sector, name, std::move(model), place);
	if (node) makeGrounds(kenv, node);
	ui.gndmdlcache.clear();
	return node;
}

int arthuritis::removeTerrain(EditorInterface& ui, CKObject* object)
{
	auto& kenv = ui.kenv;
	if (!isTerrain(kenv, object)) return 0;
	CNode* node = object->cast<CNode>();
	std::vector<CKObject*> parts = { node };
	for (CKAnyGeometry* geo = node->geometry.get(); geo; geo = geo->nextGeo.get()) {
		parts.push_back(geo);
		if (geo->material) parts.push_back(geo->material.get());
	}
	std::vector<BlockedSquare> before;
	if (const auto grounds = groundsOfTerrain(kenv, node); !grounds.empty()) {
		before = blockedByTerrain(ui, grounds);
		std::erase_if(kenv.sectorObjects[kenv.getObjectSector(node)].getFirst<CKMeshKluster>()->grounds, [&](auto& ref) { return std::find(grounds.begin(), grounds.end(), ref.get()) != grounds.end(); });
		parts.insert(parts.end(), grounds.begin(), grounds.end());
	}
	if (CSGBranch* parent = node->parent ? node->parent->dyncast<CSGBranch>() : nullptr) parent->removeChild(node);
	const int left = destroyObjects(kenv, parts);
	ui.progeocache.clear();	// it finds models by their address, which can be used again
	ui.gndmdlcache.clear();
	terrainOnMap(ui, before);
	return left;
}

std::array<int, 3> arthuritis::sizeOfGround(CKObject* terrain)
{
	AABoundingBox box;
	const RwGeometry* model = modelOf(terrain);
	if (!model || model->verts.empty()) return { 1, 1, 1 };
	for (const Vector3& corner : model->verts) box.mergePoint(corner);
	const Vector3 size = box.highCorner - box.lowCorner;
	return { std::max(1, (int)std::lround(size.x)), std::max(1, (int)std::lround(size.y)), std::max(1, (int)std::lround(size.z)) };
}

void arthuritis::setSizeOfGround(EditorInterface& ui, CKObject* terrain, const std::array<int, 3>& size)
{
	const RwGeometry* model = modelOf(terrain);
	if (!model || !isTerrain(ui.kenv, terrain) || isTestHill(ui.kenv, terrain) || isPile(ui.kenv, terrain) || model->colors.empty()) return;
	// Its top is as bright as the color it was made with
	std::array<float, 4> color;
	for (int i = 0; i < 4; ++i) color[i] = (float)((model->colors[0] >> (8 * i)) & 255);
	CKAnyGeometry* geo = terrain->cast<CNode>()->geometry.get();
	geo->clump = makeModel(flatGround({ std::clamp(size[0], 1, LARGEST_GROUND), std::clamp(size[1], 1, HIGHEST_GROUND), std::clamp(size[2], 1, LARGEST_GROUND) }), *geo->clump, pictureScale(*model), color);
	ui.progeocache.clear();
	terrainMoved(ui, terrain);
}

void arthuritis::terrainWindow(EditorInterface& ui, CKObject* terrain)
{
	if (isTestHill(ui.kenv, terrain)) {
		ImGui::TextWrapped("To find out in the game how steep heroes can walk. Each side has its own slope, and the steeper ones are darker: %.0f, %.0f, %.0f and %.0f degrees.", HILL_SLOPES[0], HILL_SLOPES[1], HILL_SLOPES[2], HILL_SLOPES[3]);
		return;
	}
	if (isPile(ui.kenv, terrain)) {
		ImGui::TextWrapped("Made of matter. Heroes can stand on it. The Terrain window changes its shape.");
		return;
	}
	ImGui::TextWrapped("Heroes can stand on it. Lift it with the handles to use it higher up.");
	auto size = sizeOfGround(terrain);
	ImGui::PushItemWidth(-ImGui::CalcTextSize("Length").x - ImGui::GetStyle().ItemInnerSpacing.x);
	bool changed = ImGui::SliderInt("Length", &size[0], 1, LARGEST_GROUND, "%d m", ImGuiSliderFlags_AlwaysClamp);
	changed |= ImGui::SliderInt("Width", &size[2], 1, LARGEST_GROUND, "%d m", ImGuiSliderFlags_AlwaysClamp);
	changed |= ImGui::SliderInt("Height", &size[1], 1, HIGHEST_GROUND, "%d m", ImGuiSliderFlags_AlwaysClamp);
	ImGui::PopItemWidth();
	if (changed) setSizeOfGround(ui, terrain, size);
}
