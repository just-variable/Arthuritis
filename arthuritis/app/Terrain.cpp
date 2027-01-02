#include "Terrain.h"
#include "Fences.h"
#include "AddThings.h"
#include "WalkingMap.h"
#include "Matter.h"

#include "EditorInterface.h"
#include "KEnvironment.h"
#include "rwext.h"
#include "window.h"
#include "CoreClasses/CKDictionary.h"
#include "CoreClasses/CKGeometry.h"
#include "CoreClasses/CKGraphical.h"
#include "CoreClasses/CKLogic.h"
#include "CoreClasses/CKNode.h"

#include <cfloat>
#include <SDL2/SDL.h>
#include <fmt/format.h>
#include <imgui/imgui.h>

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <set>
#include <string_view>

using namespace arthuritis;
using EditorUI::EditorInterface;

namespace {
	const char *GROUND_NAME = "new_ground_", *HILL_NAME = "new_hill_", *PILE_NAME = "new_pile_", *FLOOR_END = "_floor";
	const float STEEPEST_GROUND = 70.0f;	// steeper parts only get walls. The levels of the game end at 60
	const float STEEPEST_PILE = 89.5f;		// their slopes can be steep: without a ground there would be a hole
	const int SLIDING = 2;					// first flag of a ground
	const uint32_t PAINTED = 0x54580000;	// in a field of the material that the game does not use, with the size of the picture in centimetres
	const uint32_t SOFT = 0x54590000, SOFT_FLOOR = 0x545A0000;	// the same of a soft layer
	// How the game draws a model (`flags`), found in its code. See facts/see-through-models.md
	const uint32_t SEE_THROUGH = 0x1000;	// without this the alpha of the corners is ignored
	const uint32_t GROUND_LAYER = 0x00103108;	// see-through, and drawn in the order of a number instead of by distance
	const int LAYER_NUMBER = 21;			// the number has 3 bits from here. The highest is drawn first. The game uses 4, 2 and 1
	const float ABOVE = 0.01f;				// a soft layer above what it covers. 1 to 2 cm in the game
	const float PIECE = 8.0f;				// the grounds of the game are small too: 366 triangles at most
	const float DEGREES = 57.2957795f;
	const float HILL_HEIGHT = 4.0f, HILL_TOP = 3.0f;	// half of the flat part
	const float HILL_SLOPES[4] = { 20.0f, 35.0f, 45.0f, 55.0f };	// to high x, high z, low x, low z

	struct Shape {
		std::vector<Vector3> corners;
		std::vector<std::array<float, 2>> picture;	// in metres
		std::vector<float> light;
		std::vector<uint8_t> slide;					// can be empty
		std::vector<uint16_t> look;					// can be empty
		std::vector<TerrainPicture> looks = { TerrainPicture() };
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
			if (!model || geo->flags & SEE_THROUGH || !geo->material || model->texSets.empty() || model->colors.empty() || model->materialList.materials.size() != 1) continue;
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

	// Everything that is needed for the models, before it is split by texture
	struct Whole {
		std::vector<Vector3> corners;
		std::vector<uint32_t> colors;
		std::vector<std::array<float, 2>> picture;		// as in the model
		std::vector<uint16_t> look;
		std::vector<std::array<uint16_t, 3>> triangles;	// counter-clockwise from outside
		std::vector<TerrainPicture> looks;
		std::vector<std::array<float, 2>> metres;		// only to blend: x and z where the picture is taken from
	};

	// The picture at a place: u = u[0] x + u[1] z + u[2]
	struct Mapping {
		std::array<float, 3> u = { 0.25f, 0.0f, 0.0f }, v = { 0.0f, 0.25f, 0.0f };
		std::array<float, 2> at(const std::array<float, 2>& p) const { return { u[0] * p[0] + u[1] * p[1] + u[2], v[0] * p[0] + v[1] * p[1] + v[2] }; }
		std::array<float, 2> back(const std::array<float, 2>& uv) const
		{
			const float det = u[0] * v[1] - u[1] * v[0], a = uv[0] - u[2], b = uv[1] - v[2];
			if (std::abs(det) < 1e-9f) return { 0.0f, 0.0f };
			return { (a * v[1] - b * u[1]) / det, (b * u[0] - a * v[0]) / det };
		}
	};

	// The picture of a floor is a flat projection from above. Its biggest triangle says where it starts
	Mapping mappingOfFloor(const RwGeometry& floor)
	{
		Mapping map;
		float most = 0.0f;
		for (auto& triangle : floor.tris) {
			const Vector3 &a = floor.verts[triangle.indices[0]], &b = floor.verts[triangle.indices[1]], &c = floor.verts[triangle.indices[2]];
			const float area = (b.x - a.x) * (c.z - a.z) - (c.x - a.x) * (b.z - a.z);
			if (std::abs(area) <= most * 1.001f) continue;
			most = std::abs(area);
			for (int i = 0; i < 2; ++i) {
				auto& set = floor.texSets[0];
				const float p = set[triangle.indices[0]][i], q = set[triangle.indices[1]][i] - p, r = set[triangle.indices[2]][i] - p;
				const float x = (q * (c.z - a.z) - r * (b.z - a.z)) / area, z = (r * (b.x - a.x) - q * (c.x - a.x)) / area;
				(i ? map.v : map.u) = { x, z, p - x * a.x - z * a.z };
			}
		}
		return map;
	}

	// For each look of a pile. Small numbers, but moved by whole pictures, so that the border to the floor stays invisible
	std::vector<Mapping> mappingsOf(const std::vector<TerrainPicture>& looks, const Mapping& floor, const Vector3& origin)
	{
		std::vector<Mapping> maps;
		for (const TerrainPicture& look : looks) {
			Mapping& map = maps.emplace_back(floor);
			if (look.texture.empty()) for (auto* one : { &map.u, &map.v }) (*one)[2] -= std::floor((*one)[0] * origin.x + (*one)[1] * origin.z + (*one)[2]);
			else map = { { 1.0f / look.size, 0.0f, -std::floor(origin.x / look.size) }, { 0.0f, 1.0f / look.size, -std::floor(origin.z / look.size) } };
		}
		return maps;
	}

	// like: a model with the picture and the settings
	std::shared_ptr<RwMiniClump> makeModel(const Whole& shape, const RwMiniClump& like, const TerrainPicture& picture, bool soft = false)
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
		model->colors = shape.colors;
		for (auto& set : model->texSets) set = shape.picture;
		if (!picture.texture.empty()) {
			RwMaterial& own = model->materialList.materials[0];
			own.texture.name = picture.texture;
			own.texture.alphaName.clear();
			own.texture.uAddr = own.texture.vAddr = 1;	// it repeats
			own.unused = (soft ? SOFT : PAINTED) | (uint32_t)std::lround(picture.size * 100.0f);
		}
		else if (soft) model->materialList.materials[0].unused = SOFT_FLOOR;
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

	// One model for each texture. The one of the floor comes first
	std::vector<TerrainPart> split(const Whole& whole, const RwMiniClump& like)
	{
		std::map<TerrainPicture, Whole> parts;
		std::vector<int> numbers(whole.corners.size(), -1);	// all corners of a triangle have the same look
		for (auto& triangle : whole.triangles) {
			const uint16_t look = whole.look[triangle[0]];
			Whole& part = parts[whole.looks.at(look)];
			std::array<uint16_t, 3> own;
			for (int i = 0; i < 3; ++i) {
				const uint16_t from = triangle[i];
				if (numbers[from] == -1) {
					numbers[from] = (int)part.corners.size();
					part.corners.push_back(whole.corners[from]);
					part.colors.push_back(whole.colors[from]);
					part.picture.push_back(whole.picture[from]);
				}
				own[i] = (uint16_t)numbers[from];
			}
			part.triangles.push_back(own);
		}
		std::vector<TerrainPart> result;
		for (auto& [picture, part] : parts) result.push_back({ picture, makeModel(part, like, picture) });
		return result;
	}

	// Every part keeps what is painted with it. Above it lie thin layers of the textures beside it, which fade out within a metre, like the
	// floors of the game. At the foot of a pile everything fades into the floor. Call it after `split`, with the same `whole`
	void blend(Whole whole, const std::vector<Mapping>& ownMaps, const Mapping& floorMap, const RwMiniClump& like, std::vector<TerrainPart>& parts)
	{
		std::vector<Mapping> maps = ownMaps;
		size_t floor = std::find(whole.looks.begin(), whole.looks.end(), TerrainPicture()) - whole.looks.begin();
		if (floor == whole.looks.size()) whole.looks.push_back(TerrainPicture()), maps.push_back(floorMap);
		const size_t count = whole.looks.size();
		std::vector<uint16_t> order(count);	// of the layers
		for (size_t i = 0; i < count; ++i) order[i] = (uint16_t)i;
		std::sort(order.begin(), order.end(), [&](uint16_t a, uint16_t b) { return whole.looks[a] < whole.looks[b]; });

		// How much of each texture there is at a place. A vertical side is a surface of its own, and has the same textures from top to bottom
		using Place = std::array<long, 4>;
		struct Share { std::vector<float> of; Vector3 up = Vector3(0.0f, 0.0f, 0.0f); };
		auto placeOf = [&](uint16_t corner, bool side) {
			const Vector3& p = whole.corners[corner];
			return Place{ std::lround(p.x * 1000.0f), side ? 0 : std::lround(p.y * 1000.0f), std::lround(p.z * 1000.0f), side };
		};
		std::map<Place, Share> shares;
		std::set<std::pair<Place, Place>> edges;
		std::vector<uint8_t> isSide;
		for (auto& t : whole.triangles) {
			const Vector3 up = (whole.corners[t[1]] - whole.corners[t[0]]).cross(whole.corners[t[2]] - whole.corners[t[0]]);
			const bool side = std::abs(up.y) <= 1e-3f * up.len3();
			isSide.push_back(side);
			for (int i = 0; i < 3; ++i) {
				Share& share = shares[placeOf(t[i], side)];
				share.of.resize(count, 0.0f);
				Vector3 a = whole.corners[t[(i + 1) % 3]] - whole.corners[t[i]], b = whole.corners[t[(i + 2) % 3]] - whole.corners[t[i]];
				if (!side) a.y = b.y = 0.0f;	// as seen from above, every square counts the same
				const float length = a.len3() * b.len3();
				if (length > 1e-9f) share.of[whole.look[t[i]]] += std::acos(std::clamp(a.dot(b) / length, -1.0f, 1.0f));
				share.up = share.up + up;
				edges.insert({ placeOf(t[i], false), placeOf(t[(i + 1) % 3], false) });
			}
		}
		for (size_t n = 0; n < whole.triangles.size(); ++n)	// open edges: there the floor of the game goes on
			for (int i = 0; i < 3 && !isSide[n]; ++i) {
				const Place a = placeOf(whole.triangles[n][i], false), b = placeOf(whole.triangles[n][(i + 1) % 3], false);
				if (edges.count({ b, a })) continue;
				for (const Place& place : { a, b }) {
					auto& of = shares.at(place).of;
					std::fill(of.begin(), of.end(), 0.0f);
					of[floor] = 1.0f;
				}
			}

		std::vector<Whole> layers(count);
		std::vector<std::map<std::pair<uint16_t, bool>, uint16_t>> numbers(count);
		for (size_t n = 0; n < whole.triangles.size(); ++n) {
			const auto& t = whole.triangles[n];
			const uint16_t own = whole.look[t[0]];
			const Share* at[3];
			for (int i = 0; i < 3; ++i) at[i] = &shares.at(placeOf(t[i], isSide[n]));
			std::array<float, 3> below = { at[0]->of[own], at[1]->of[own], at[2]->of[own] };
			for (size_t rank = 0; rank < count; ++rank) {
				const uint16_t look = order[rank];
				if (look == own || at[0]->of[look] + at[1]->of[look] + at[2]->of[look] <= 0.0f) continue;
				Whole& layer = layers[look];
				std::array<uint16_t, 3> corners;
				for (int i = 0; i < 3; ++i) {
					const float more = at[i]->of[look];
					below[i] += more;
					// Not shared with a triangle that has another texture below: how solid it is would be different
					const uint16_t number = (uint16_t)layer.corners.size();
					const float solid = below[i] > 0.0f ? more / below[i] : 0.0f;
					const uint32_t color = (whole.colors[t[i]] & 0xFFFFFF) | (uint32_t)std::lround(solid * 255.0f) << 24;
					auto [it, isNew] = numbers[look].try_emplace({ t[i], isSide[n] != 0 }, number);
					if (!isNew && layer.colors[it->second] != color) it->second = number, isNew = true;
					if (isNew) {
						const float length = at[i]->up.len3();
						layer.corners.push_back(whole.corners[t[i]] + (length > 1e-9f ? at[i]->up * ((ABOVE + 0.003f * std::min(rank, (size_t)5)) / length) : Vector3(0.0f, ABOVE, 0.0f)));
						layer.colors.push_back(color);
						layer.picture.push_back(maps[look].at(whole.metres[t[i]]));
					}
					corners[i] = it->second;
				}
				layer.triangles.push_back(corners);
			}
		}
		for (uint16_t look : order)
			if (!layers[look].triangles.empty() && layers[look].corners.size() < 65000) parts.push_back({ whole.looks[look], makeModel(layers[look], like, whole.looks[look], true), true });
	}

	// scale: how often the picture of the floor repeats in a metre
	Whole wholeOf(const Shape& shape, float scale, const std::array<float, 4>& color)
	{
		Whole whole;
		whole.corners = shape.corners;
		whole.triangles = shape.triangles;
		whole.looks = shape.looks;
		whole.look = shape.look;
		whole.look.resize(shape.corners.size(), 0);
		for (size_t i = 0; i < shape.corners.size(); ++i) {
			whole.colors.push_back(shaded(color, shape.light[i]));
			setSliding(whole.colors.back(), i < shape.slide.size() && shape.slide[i]);
			const TerrainPicture& look = whole.looks.at(whole.look[i]);
			const float own = look.texture.empty() ? scale : 1.0f / look.size;
			whole.picture.push_back({ shape.picture[i][0] * own, shape.picture[i][1] * own });
		}
		return whole;
	}

	std::shared_ptr<RwMiniClump> modelOf(CKObject* object)
	{
		auto parts = partsOfTerrain(object);
		std::erase_if(parts, [](const TerrainPart& part) { return part.soft; });
		if (parts.empty()) return nullptr;
		if (parts.size() == 1) return parts[0].model;
		auto clump = std::make_shared<RwMiniClump>(*parts[0].model);
		auto model = std::make_shared<RwGeometry>(*clump->atomic.geometry);
		clump->atomic.geometry = model;
		for (size_t n = 1; n < parts.size(); ++n) {
			const RwGeometry& other = *parts[n].model->atomic.geometry;
			const uint16_t first = (uint16_t)model->verts.size();
			model->verts.insert(model->verts.end(), other.verts.begin(), other.verts.end());
			model->colors.insert(model->colors.end(), other.colors.begin(), other.colors.end());
			for (size_t i = 0; i < model->texSets.size() && i < other.texSets.size(); ++i) model->texSets[i].insert(model->texSets[i].end(), other.texSets[i].begin(), other.texSets[i].end());
			for (auto triangle : other.tris) {
				for (uint16_t& corner : triangle.indices) corner += first;
				triangle.materialId = (uint16_t)n;
				model->tris.push_back(triangle);
			}
		}
		model->numVerts = (uint32_t)model->verts.size();
		model->numTris = (uint32_t)model->tris.size();
		AABoundingBox box;
		for (const Vector3& corner : model->verts) box.mergePoint(corner);
		model->spherePos = (box.lowCorner + box.highCorner) * 0.5f;
		model->sphereRadius = (box.highCorner - box.lowCorner).len3() * 0.5f;
		return clump;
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
		const auto clump = modelOf(node);
		const RwGeometry* model = clump ? clump->atomic.geometry.get() : nullptr;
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
		using Part = std::array<int, 3>;	// the last one: heroes slide down
		std::map<Part, std::vector<std::array<int, 3>>> parts;
		std::map<std::pair<int, int>, Part> edges;
		for (auto& triangle : model->tris) {
			std::array<uint16_t, 3> t = { triangle.indices[1], triangle.indices[0], triangle.indices[2] };	// counter-clockwise from outside
			if (mirrored) std::swap(t[0], t[1]);
			const Vector3 up = (corners[t[1]] - corners[t[0]]).cross(corners[t[2]] - corners[t[0]]);
			if (up.len3() < 1e-5f || up.y / up.len3() < std::cos((pieces ? STEEPEST_PILE : STEEPEST_GROUND) / DEGREES)) continue;
			const std::array<int, 3> own = { number(corners[t[0]]), number(corners[t[1]]), number(corners[t[2]]) };
			if (own[0] == own[1] || own[1] == own[2] || own[0] == own[2]) continue;
			const Vector3 middle = (model->verts[t[0]] + model->verts[t[1]] + model->verts[t[2]]) * (1.0f / 3.0f);
			const int slide = slidesDown(*model, t);
			const Part part = pieces ? Part{ (int)std::floor(middle.x / PIECE), (int)std::floor(middle.z / PIECE), slide } : Part{ 0, 0, slide };
			parts[part].push_back(own);
			for (int i = 0; i < 3; ++i) edges[{ own[i], own[(i + 1) % 3] }] = part;
		}
		if (parts.empty()) parts[{ 0, 0, 0 }];	// it lies on its side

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
			ground->param1 = part[2] ? SLIDING : 0;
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

	// One model behind the other. Those that are there already are used again
	// Tells the game which models of a hill are soft layers
	void markLayers(const std::vector<CKAnyGeometry*>& chain, const std::vector<TerrainPart>& parts, uint32_t solid)
	{
		const int count = (int)std::count_if(parts.begin(), parts.end(), [](const TerrainPart& part) { return part.soft; });
		int rank = 0;
		for (size_t i = 0; i < chain.size() && i < parts.size(); ++i) {
			uint32_t flags = solid;
			if (parts[i].soft) {
				const uint32_t number = count <= 3 ? 4u >> rank : (uint32_t)std::max(7 - rank, 1);
				flags = GROUND_LAYER | number << LAYER_NUMBER;
				++rank;
			}
			chain[i]->flags = flags;
		}
	}

	void setParts(KEnvironment& kenv, CNode* node, const std::string& name, const std::vector<TerrainPart>& parts)
	{
		const int sector = kenv.getObjectSector(node);
		CKAnyGeometry* like = modelOfFloor(kenv, sector);
		std::map<std::pair<bool, TerrainPicture>, CKAnyGeometry*> old;
		const auto before = partsOfTerrain(node);
		std::vector<CKAnyGeometry*> chain;
		for (CKAnyGeometry* geo = node->geometry.get(); geo; geo = geo->nextGeo.get()) chain.push_back(geo);
		for (size_t i = 0; i < chain.size() && i < before.size(); ++i) old[{ before[i].soft, before[i].picture }] = chain[i];
		std::vector<CKAnyGeometry*> now;
		for (const TerrainPart& part : parts) {
			CKAnyGeometry* geo = nullptr;
			if (auto it = old.find({ part.soft, part.picture }); it != old.end()) geo = it->second;
			else {
				geo = static_cast<CKAnyGeometry*>(kenv.cloneObject<CKObject>(like, sector));
				CMaterial* material = kenv.cloneObject(like->material.get(), sector);
				geo->nextGeo = nullptr;
				material->geometry = geo;
				geo->material = material;
				for (CKObject* object : { (CKObject*)geo, (CKObject*)material }) nameNew(kenv, object, name);
			}
			geo->clump = part.model;
			now.push_back(geo);
		}
		std::vector<CKObject*> gone;
		for (CKAnyGeometry* geo : chain)
			if (std::find(now.begin(), now.end(), geo) == now.end()) {
				gone.push_back(geo);
				if (geo->material) gone.push_back(geo->material.get());
				geo->nextGeo = nullptr;
			}
		markLayers(now, parts, like->flags);
		node->geometry = now.empty() ? nullptr : now[0];
		for (size_t i = 0; i < now.size(); ++i) now[i]->nextGeo = i + 1 < now.size() ? now[i + 1] : nullptr;
		if (!gone.empty()) destroyObjects(kenv, gone);
	}

	CNode* newTerrainNode(KEnvironment& kenv, int to, const std::string& name, const std::vector<TerrainPart>& parts, const Matrix& place)
	{
		CSGSectorRoot* root = kenv.sectorObjects[to].getFirst<CSGSectorRoot>();
		if (!root || !root->child || !modelOfFloor(kenv, to) || !kenv.sectorObjects[to].getFirst<CKMeshKluster>()) return nullptr;
		CNode* node = kenv.createObject<CNode>(to);
		node->unk1 = 0x100;	// like the big visible scenery of the game. 4 would be hidden, 0x80 is for models that vanish far away
		node->ogUnkFloat = 2500.0f;	// 50 metres, squared
		node->parent = root;
		node->next = root->child->next;	// the first child is the background
		root->child->next = node;
		node->transform = place;
		nameNew(kenv, node, name);
		setParts(kenv, node, name, parts);
		return node;
	}

	std::array<float, 4> colorOfFloor(const RwGeometry& floor)
	{
		std::array<float, 4> color = {};
		for (uint32_t one : floor.colors)
			for (int i = 0; i < 4; ++i) color[i] += (float)((one >> (8 * i)) & 255) / floor.colors.size();
		color[3] = 255.0f;	// parts of the floor can fade out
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
		split(wholeOf(kind == TerrainKind::GROUND ? flatGround({ 10, 1, 10 }) : testHill(), pictureScale(*floor.atomic.geometry), colorOfFloor(*floor.atomic.geometry)), floor), start);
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

bool arthuritis::isFlatGround(const KEnvironment& kenv, CKObject* object)
{
	return object && object->isSubclassOf<CNode>() && std::string_view(kenv.getObjectName(object)).starts_with(GROUND_NAME);
}

static bool isPainted(const std::vector<TerrainPart>& parts)
{
	return std::any_of(parts.begin(), parts.end(), [](const TerrainPart& part) { return !part.picture.texture.empty(); });
}

bool arthuritis::slidesDown(uint32_t color) { return (color >> 24 & 3) == 1; }

void arthuritis::setSliding(uint32_t& color, bool on)
{
	if (slidesDown(color) == on) return;
	const int solid = color >> 24, now = on ? std::max(solid - (solid + 3) % 4, 1) : solid + 2;
	color = (color & 0xFFFFFF) | (uint32_t)now << 24;
}

bool arthuritis::slidesDown(const RwGeometry& model, const std::array<uint16_t, 3>& corners)
{
	int count = 0;
	for (uint16_t corner : corners) count += corner < model.colors.size() && slidesDown(model.colors[corner]);
	return count >= 2;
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

std::vector<TerrainPart> arthuritis::makePileModel(KEnvironment& kenv, int sector, const TerrainShape& shape, const Vector3& origin)
{
	CKAnyGeometry* like = modelOfFloor(kenv, sector);
	if (!like || shape.corners.size() > 65000) return {};
	const RwGeometry& floor = *like->clump->atomic.geometry;
	Whole own;
	own.triangles = shape.triangles;
	own.looks = shape.looks;
	own.look = shape.look;
	own.look.resize(shape.corners.size(), 0);
	const auto color = colorOfFloor(floor);
	const auto maps = mappingsOf(own.looks, mappingOfFloor(floor), origin);
	for (size_t i = 0; i < shape.corners.size(); ++i) {
		const auto [x, z] = i < shape.picture.size() ? shape.picture[i] : std::array<float, 2>{ shape.corners[i].x, shape.corners[i].z };
		own.corners.push_back(shape.corners[i] - origin);
		own.colors.push_back(shaded(color, shape.light[i]));
		setSliding(own.colors.back(), i < shape.slide.size() && shape.slide[i]);
		own.metres.push_back({ x, z });
		own.picture.push_back(maps.at(own.look[i]).at(own.metres[i]));
	}
	auto parts = split(own, *like->clump);
	if (isPainted(parts)) blend(own, maps, mappingsOf({ TerrainPicture() }, mappingOfFloor(floor), origin)[0], *like->clump, parts);
	return parts;
}

void arthuritis::blendOldPiles(KEnvironment& kenv)
{
	for (auto& sector : kenv.sectorObjects)
		for (CKObject* object : sector.getClassType<CNode>().objects) {
			if (!isPile(kenv, object)) continue;
			auto parts = partsOfTerrain(object);
			CKAnyGeometry* like = modelOfFloor(kenv, kenv.getObjectSector(object));
			if (like && !parts.empty() && parts.back().soft) {	// the first version with layers did not mark them, so the game drew them solid
				std::vector<CKAnyGeometry*> chain;
				for (CKAnyGeometry* geo = object->cast<CNode>()->geometry.get(); geo; geo = geo->nextGeo.get()) chain.push_back(geo);
				markLayers(chain, parts, like->flags);
				continue;
			}
			const auto clump = modelOf(object);
			if (!like || !clump || !isPainted(parts) || parts.back().soft) continue;
			const RwGeometry& model = *clump->atomic.geometry;
			const Mapping floor = mappingOfFloor(*like->clump->atomic.geometry);
			const Matrix place = object->cast<CNode>()->transform;
			const Vector3 origin = place.getTranslationVector();
			Whole whole;
			whole.corners = model.verts;
			whole.colors = model.colors;
			whole.look.resize(model.verts.size(), 0);
			for (auto& part : parts) whole.looks.push_back(part.picture);
			for (auto& one : model.tris) {
				whole.triangles.push_back({ one.indices[1], one.indices[0], one.indices[2] });
				for (uint16_t corner : one.indices) whole.look[corner] = one.materialId;
			}
			const auto maps = mappingsOf(whole.looks, floor, origin);
			// Not if it was moved since then: the pictures start somewhere else
			size_t same = 0;
			for (size_t i = 0; i < whole.corners.size(); ++i) {
				whole.metres.push_back(maps[whole.look[i]].back(model.texSets.at(0)[i]));
				same += std::hypot(whole.metres[i][0] - whole.corners[i].x - origin.x, whole.metres[i][1] - whole.corners[i].z - origin.z) < 0.05f;
			}
			if (same * 5 < whole.corners.size()) continue;
			blend(whole, maps, mappingsOf({ TerrainPicture() }, floor, origin)[0], *like->clump, parts);
			setParts(kenv, object->cast<CNode>(), kenv.getObjectName(object), parts);
		}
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
	return modelOf(terrain);
}

std::vector<TerrainPart> arthuritis::partsOfTerrain(CKObject* terrain)
{
	std::vector<TerrainPart> parts;
	CNode* node = terrain ? terrain->dyncast<CNode>() : nullptr;
	for (CKAnyGeometry* geo = node ? node->geometry.get() : nullptr; geo; geo = geo->nextGeo.get()) {
		if (!geo->clump || !geo->clump->atomic.geometry) return {};
		TerrainPart part;
		part.model = geo->clump;
		const RwMaterial& own = geo->clump->atomic.geometry->materialList.materials.at(0);
		const uint32_t kind = own.unused & 0xFFFF0000;
		part.soft = kind == SOFT || kind == SOFT_FLOOR;
		if (kind == PAINTED || kind == SOFT) part.picture = { own.texture.name.c_str(), std::max(own.unused & 0xFFFFu, 10u) / 100.0f };
		parts.push_back(std::move(part));
	}
	return parts;
}

float arthuritis::sizeOfFloorPicture(KEnvironment& kenv, int sector)
{
	CKAnyGeometry* like = modelOfFloor(kenv, sector);
	return like ? 1.0f / pictureScale(*like->clump->atomic.geometry) : 4.0f;
}

bool arthuritis::bringTexture(EditorInterface& ui, int sector, const std::string& texture)
{
	auto& kenv = ui.kenv;
	auto find = [&](CTextureDictionary* list) -> const RwPITexDict::PITexture* {
		if (list) for (auto& one : list->piDict.textures) if (!strcmp(one.texture.name.c_str(), texture.c_str())) return &one;
		return nullptr;
	};
	CTextureDictionary *own = kenv.sectorObjects.at(sector).getFirst<CTextureDictionary>();
	if (find(own) || find(kenv.levelObjects.getFirst<CTextureDictionary>())) return true;
	if (!own) return false;
	for (auto& other : kenv.sectorObjects)
		if (const auto* found = find(other.getFirst<CTextureDictionary>())) {
			own->piDict.textures.push_back(RwPITexDict::PITexture(*found));
			if (sector < (int)ui.str_protexdicts.size()) ui.str_protexdicts[sector].reset(own);
			return true;
		}
	return false;
}

std::vector<TerrainPart> arthuritis::paintSide(KEnvironment& kenv, CNode* terrain, const Vector3& place, int slide, const TerrainPicture* picture)
{
	const auto clump = modelOf(terrain);
	const auto parts = partsOfTerrain(terrain);
	CKAnyGeometry* like = modelOfFloor(kenv, kenv.getObjectSector(terrain));
	if (!clump || !like) return {};
	const RwGeometry& model = *clump->atomic.geometry;
	const Matrix at = terrain->getGlobalMatrix();
	for (auto& triangle : model.tris) {
		const Vector3 a = model.verts[triangle.indices[0]].transform(at), ab = model.verts[triangle.indices[1]].transform(at) - a, ac = model.verts[triangle.indices[2]].transform(at) - a, p = place - a, up = ab.cross(ac);
		const float area = up.dot(up);
		if (area < 1e-8f || std::abs(p.dot(up)) > 0.05f * std::sqrt(area)) continue;
		const float u = p.cross(ac).dot(up) / area, v = ab.cross(p).dot(up) / area;
		if (u < -1e-3f || v < -1e-3f || u + v > 1.001f) continue;
		// The sides have four corners of their own
		const size_t first = triangle.indices[0] / 4 * 4;
		const TerrainPicture& before = parts.at(triangle.materialId).picture;
		if (first + 4 > model.colors.size() || (slide == -1 || slidesDown(model.colors[first]) == (slide == 1)) && (!picture || *picture == before)) return {};
		Whole whole;
		whole.corners = model.verts;
		whole.colors = model.colors;
		whole.picture = model.texSets.at(0);
		whole.look.resize(model.verts.size(), 0);
		for (auto& part : parts) whole.looks.push_back(part.picture);
		for (auto& one : model.tris) {
			whole.triangles.push_back({ one.indices[1], one.indices[0], one.indices[2] });
			for (uint16_t corner : one.indices) whole.look[corner] = one.materialId;
		}
		const float floorSize = 1.0f / pictureScale(*like->clump->atomic.geometry);
		if (picture) whole.looks.push_back(*picture);
		for (size_t i = first; i < first + 4; ++i) {
			if (slide != -1) setSliding(whole.colors[i], slide == 1);
			if (!picture) continue;
			whole.look[i] = (uint16_t)parts.size();
			for (float& one : whole.picture[i]) one *= (before.texture.empty() ? floorSize : before.size) / (picture->texture.empty() ? floorSize : picture->size);
		}
		return split(whole, *like->clump);
	}
	return {};
}

CNode* arthuritis::setPile(EditorInterface& ui, const std::string& name, int sector, const std::vector<TerrainPart>& parts, const Matrix& place)
{
	auto& kenv = ui.kenv;
	CNode* node = findTerrain(kenv, name, sector);
	if (node && node->geometry) {
		for (auto& part : partsOfTerrain(node)) ui.progeocache.forget(part.model->atomic.geometry.get());
		setParts(kenv, node, name, parts);
		node->transform = place;
	}
	else node = newTerrainNode(kenv, sector, name, parts, place);
	if (node) makeGrounds(kenv, node);
	ui.gndmdlcache.clear();
	return node;
}

void arthuritis::refreshGrounds(KEnvironment& kenv)
{
	for (auto& sector : kenv.sectorObjects)
		for (CKObject* object : sector.getClassType<CNode>().objects)
			if (isTerrain(kenv, object)) makeGrounds(kenv, object->cast<CNode>());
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
	const auto clump = modelOf(terrain);
	const RwGeometry* model = clump ? clump->atomic.geometry.get() : nullptr;
	if (!model || model->verts.empty()) return { 1, 1, 1 };
	for (const Vector3& corner : model->verts) box.mergePoint(corner);
	const Vector3 size = box.highCorner - box.lowCorner;
	return { std::max(1, (int)std::lround(size.x)), std::max(1, (int)std::lround(size.y)), std::max(1, (int)std::lround(size.z)) };
}

void arthuritis::setSizeOfGround(EditorInterface& ui, CKObject* terrain, const std::array<int, 3>& size)
{
	const auto clump = modelOf(terrain);
	const auto parts = partsOfTerrain(terrain);
	CKAnyGeometry* like = modelOfFloor(ui.kenv, ui.kenv.getObjectSector(terrain));
	if (!clump || !like || !isFlatGround(ui.kenv, terrain) || clump->atomic.geometry->colors.empty()) return;
	const RwGeometry& model = *clump->atomic.geometry;
	Shape shape = flatGround({ std::clamp(size[0], 1, LARGEST_GROUND), std::clamp(size[1], 1, HIGHEST_GROUND), std::clamp(size[2], 1, LARGEST_GROUND) });
	for (auto& part : parts) shape.looks.push_back(part.picture);	// the first one is the floor
	shape.look.resize(shape.corners.size(), 0);
	shape.slide.resize(shape.corners.size(), 0);
	std::array<float, 4> color = colorOfFloor(*like->clump->atomic.geometry);
	auto upOf = [](const Vector3& a, const Vector3& b, const Vector3& c) { return (b - a).cross(c - a).normal(); };
	for (auto& one : model.tris) {
		const Vector3 up = upOf(model.verts[one.indices[1]], model.verts[one.indices[0]], model.verts[one.indices[2]]);
		for (size_t face = 0; face + 3 < shape.corners.size(); face += 4)	// the same side as before
			if (up.dot(upOf(shape.corners[face], shape.corners[face + 1], shape.corners[face + 2])) > 0.9f) {
				const uint32_t before = model.colors[one.indices[0]];
				for (size_t i = face; i < face + 4; ++i) shape.look[i] = one.materialId + 1, shape.slide[i] = slidesDown(before);
				if (!face) for (int i = 0; i < 4; ++i) color[i] = (float)((before >> (8 * i)) & 255);	// its top is as bright as the color it was made with
			}
	}
	if (slidesDown((uint32_t)color[3] << 24)) color[3] += 2.0f;
	setParts(ui.kenv, terrain->cast<CNode>(), ui.kenv.getObjectName(terrain), split(wholeOf(shape, pictureScale(*like->clump->atomic.geometry), color), *like->clump));
	ui.progeocache.clear();
	terrainMoved(ui, terrain);
}

bool arthuritis::resizeGround(EditorInterface& ui, CKObject* terrain)
{
	static struct { CKObject* terrain = nullptr; int x = 0, z = 0; bool up = false; std::array<int, 3> size = {}; Matrix place; Vector3 offset; } drag;
	static bool wasDown = false;
	const bool down = ui.g_window->getMouseDown(SDL_BUTTON_LEFT), start = down && !wasDown;
	wasDown = down;
	const bool letGo = drag.terrain == terrain && drag.terrain && !down;	// a click counts when the button is let go: this one selects nothing
	if (!down || drag.terrain != terrain) drag.terrain = nullptr;
	if (!isFlatGround(ui.kenv, terrain)) return false;
	CNode* node = terrain->cast<CNode>();
	const float wide = (float)ui.g_window->getWidth(), high = (float)ui.g_window->getHeight();
	const bool crosshair = ui.g_window->isMouseLook();
	const ImVec2 mouse = crosshair ? ImVec2(wide * 0.5f, high * 0.5f) : ImVec2((float)ui.g_window->getMouseX(), (float)ui.g_window->getMouseY());
	const Vector3 way = mouseWay(ui);

	// Where the mouse points at the top of the ground, as it was when the button was pressed
	auto mouseOn = [&](const Matrix& place, float top, Vector3& result) {
		const Vector3 middle = Vector3(0.0f, top, 0.0f).transform(place), up = (Vector3(1.0f, 0.0f, 0.0f).transform(place) - Vector3(0.0f, 0.0f, 0.0f).transform(place)).cross(Vector3(0.0f, 0.0f, 1.0f).transform(place) - Vector3(0.0f, 0.0f, 0.0f).transform(place));
		const float against = way.dot(up), distance = (middle - ui.camera.position).dot(up) / (std::abs(against) > 1e-6f ? against : 1e-6f);
		if (distance < 0.05f || distance > 1000.0f) return false;
		Matrix whole = place;	// the game keeps other things in the last column
		whole._14 = whole._24 = whole._34 = 0.0f, whole._44 = 1.0f;
		result = (ui.camera.position + way * distance).transform(whole.getInverse4x4());
		return std::isfinite(result.x + result.z);
	};
	// Where the mouse points next to the line up through its middle, in metres above its bottom
	auto mouseUp = [&](const Matrix& place, float& height) {
		const Vector3 start = Vector3(0.0f, 0.0f, 0.0f).transform(place), up = Vector3(0.0f, 1.0f, 0.0f).transform(place) - start, from = start - ui.camera.position;
		const float a = up.dot(up), b = up.dot(way), c = way.dot(way), d = up.dot(from), e = way.dot(from), against = a * c - b * b;
		if (against < 1e-3f * a * c) return false;	// seen from right above
		height = (b * e - c * d) / against;
		return std::isfinite(height) && (a * e - b * d) / against > 0.05f;
	};
	if (drag.terrain && drag.up) {
		if (float at; mouseUp(drag.place, at)) {
			auto size = drag.size;
			size[1] = std::clamp((int)std::lround(at + drag.offset.y), 1, HIGHEST_GROUND);
			if (size != sizeOfGround(terrain)) setSizeOfGround(ui, terrain, size);	// the bottom stays
		}
	}
	else if (drag.terrain) {
		Vector3 at;
		if (mouseOn(drag.place, (float)drag.size[1], at)) {
			at += drag.offset;
			auto size = drag.size;
			if (drag.x) size[0] = std::clamp((int)std::lround(drag.x * at.x + drag.size[0] * 0.5f), 1, LARGEST_GROUND);
			if (drag.z) size[2] = std::clamp((int)std::lround(drag.z * at.z + drag.size[2] * 0.5f), 1, LARGEST_GROUND);
			if (size != sizeOfGround(terrain)) {
				// The opposite side stays
				node->transform = drag.place;
				node->transform.setTranslation(Vector3(drag.x * (size[0] - drag.size[0]) * 0.5f, 0.0f, drag.z * (size[2] - drag.size[2]) * 0.5f).transform(drag.place));
				setSizeOfGround(ui, terrain, size);
			}
		}
	}

	const auto size = sizeOfGround(terrain);
	const Matrix& place = node->transform;
	auto onScreen = [&](const Vector3& point, ImVec2& result) {
		const Matrix& m = ui.camera.sceneMatrix;
		const float w = point.x * m._14 + point.y * m._24 + point.z * m._34 + m._44;
		if (w <= 0.01f) return false;
		result = ImVec2(((point.x * m._11 + point.y * m._21 + point.z * m._31 + m._41) / w + 1.0f) * 0.5f * wide, (1.0f - (point.x * m._12 + point.y * m._22 + point.z * m._32 + m._42) / w) * 0.5f * high);
		return true;
	};
	ImDrawList* draw = ImGui::GetBackgroundDrawList(ImGui::GetMainViewport());
	int overX = 0, overZ = 0;
	bool overTop = false;
	float nearest = 14.0f;
	// A little above the top, so that it is not between the others when the ground is seen from the side
	const Vector3 top = Vector3(0.0f, (float)size[1], 0.0f).transform(place), above = top + (top - Vector3(0.0f, 0.0f, 0.0f).transform(place)).normal() * 1.5f;
	ImVec2 topAt, aboveAt;
	const bool showsTop = onScreen(above, aboveAt);
	auto handles = [&](auto&& what) {
		for (int x = -1; x <= 1; ++x)
			for (int z = -1; z <= 1; ++z)
				if (ImVec2 at; (x || z) && onScreen(Vector3(x * size[0] * 0.5f, (float)size[1], z * size[2] * 0.5f).transform(place), at)) what(x, z, at);
	};
	if (drag.terrain) overX = drag.x, overZ = drag.z, overTop = drag.up;
	else if (!ImGui::GetIO().WantCaptureMouse || crosshair) {
		handles([&](int x, int z, const ImVec2& at) {
			if (const float away = std::hypot(at.x - mouse.x, at.y - mouse.y); away < nearest) nearest = away, overX = x, overZ = z;
		});
		if (showsTop && std::hypot(aboveAt.x - mouse.x, aboveAt.y - mouse.y) < nearest) overX = overZ = 0, overTop = true;
	}
	const bool over = overX || overZ || overTop;
	handles([&](int x, int z, const ImVec2& at) {
		const bool on = over && x == overX && z == overZ;
		const float half = on ? 8.0f : 6.0f;
		draw->AddRectFilled(ImVec2(at.x - half, at.y - half), ImVec2(at.x + half, at.y + half), on ? IM_COL32(255, 220, 60, 255) : IM_COL32(255, 255, 255, 230));
		draw->AddRect(ImVec2(at.x - half, at.y - half), ImVec2(at.x + half, at.y + half), IM_COL32(0, 0, 0, 255));
	});
	if (showsTop) {	// an arrow up
		const ImU32 color = overTop ? IM_COL32(255, 220, 60, 255) : IM_COL32(255, 255, 255, 230);
		const float half = overTop ? 11.0f : 9.0f;
		const ImVec2 tip(aboveAt.x, aboveAt.y - half), left(aboveAt.x - half, aboveAt.y + half * 0.7f), right(aboveAt.x + half, aboveAt.y + half * 0.7f);
		if (onScreen(top, topAt)) draw->AddLine(topAt, aboveAt, IM_COL32(0, 0, 0, 255), 4.0f), draw->AddLine(topAt, aboveAt, color, 2.0f);
		draw->AddTriangleFilled(tip, right, left, color);
		draw->AddTriangle(tip, right, left, IM_COL32(0, 0, 0, 255));
	}
	if (over) {
		const std::string text = overTop ? fmt::format("{} m high", size[1]) : fmt::format("{} x {} m", size[0], size[2]);
		draw->AddText(ImVec2(mouse.x + 17.0f, mouse.y + 9.0f), IM_COL32(0, 0, 0, 255), text.c_str());
		draw->AddText(ImVec2(mouse.x + 16.0f, mouse.y + 8.0f), IM_COL32(255, 255, 255, 255), text.c_str());
	}
	if (over && start)
		if (float height; overTop) {
			if (mouseUp(place, height)) drag = { terrain, 0, 0, true, size, place, Vector3(0.0f, size[1] - height, 0.0f) };
		}
		else if (Vector3 at; mouseOn(place, (float)size[1], at)) drag = { terrain, overX, overZ, false, size, place, Vector3(overX * size[0] * 0.5f - at.x, 0.0f, overZ * size[2] * 0.5f - at.z) };
	return over || letGo;
}

void arthuritis::terrainWindow(EditorInterface& ui, CKObject* terrain)
{
	if (isTestHill(ui.kenv, terrain)) {
		ImGui::TextWrapped("To try out how steep heroes can walk. Each side has its own slope, and the steeper ones are darker: %.0f, %.0f, %.0f and %.0f degrees.", HILL_SLOPES[0], HILL_SLOPES[1], HILL_SLOPES[2], HILL_SLOPES[3]);
		return;
	}
	if (isPile(ui.kenv, terrain)) {
		ImGui::TextWrapped("Made of matter. Heroes can stand on it. The Terrain window changes its shape.");
		return;
	}
	ImGui::TextWrapped("Heroes can stand on it. Lift it with the handles to use it higher up. Smooth and Erase in the Terrain window turn it into a hill.");
	auto size = sizeOfGround(terrain);
	ImGui::PushItemWidth(-ImGui::CalcTextSize("Length").x - ImGui::GetStyle().ItemInnerSpacing.x);
	bool changed = ImGui::SliderInt("Length", &size[0], 1, LARGEST_GROUND, "%d m", ImGuiSliderFlags_AlwaysClamp);
	changed |= ImGui::SliderInt("Width", &size[2], 1, LARGEST_GROUND, "%d m", ImGuiSliderFlags_AlwaysClamp);
	changed |= ImGui::SliderInt("Height", &size[1], 1, HIGHEST_GROUND, "%d m", ImGuiSliderFlags_AlwaysClamp);
	ImGui::PopItemWidth();
	if (changed) setSizeOfGround(ui, terrain, size);
}

// The game takes the first ground of the list that is not above the hero, so higher ones have to come before lower ones.
// The original levels keep to that, new grounds are at the end of the list. See facts/which-ground-the-game-picks.md
int arthuritis::orderGrounds(KEnvironment& kenv)
{
	struct Flat { float ax, ay, az, bx, by, bz, cx, cy, cz, area, lowX, highX, lowZ, highZ; };
	struct Entry {
		CGround* ground = nullptr;
		bool moving = false, terrain = false, planks = false;	// planks: in sectors of the game, everything that was added
		std::vector<Flat> parts;
		float lowX = FLT_MAX, highX = -FLT_MAX, lowZ = FLT_MAX, highZ = -FLT_MAX;
		float heightAt(float x, float z) const
		{
			float best = -FLT_MAX;
			for (const Flat& f : parts) {
				if (x < f.lowX || x > f.highX || z < f.lowZ || z > f.highZ) continue;
				const float u = ((x - f.ax) * (f.cz - f.az) - (f.cx - f.ax) * (z - f.az)) / f.area, v = ((f.bx - f.ax) * (z - f.az) - (x - f.ax) * (f.bz - f.az)) / f.area;
				if (u >= 0.0f && v >= 0.0f && u + v <= 1.0f) best = std::max(best, f.ay + u * (f.by - f.ay) + v * (f.cy - f.ay));
			}
			return best;
		}
	};
	const float SAME = 0.06f;	// the border of a pile is a little below the floor
	int changed = 0;
	const int first = firstOwnSector(kenv);
	for (int sector = 1; sector <= (int)kenv.numSectors; ++sector) {
		// In sectors of the game only added grounds are put in their place. Nothing can be added to most of them, but planks can get there
		CGround* ownFloor = first > 0 && sector >= first ? flatFloor(kenv, sector) : nullptr;
		const bool own = ownFloor && isAdded(kenv, ownFloor);
		CKMeshKluster* meshes = kenv.sectorObjects[sector - 1].getFirst<CKMeshKluster>();
		if (meshes && sector < first && std::none_of(meshes->grounds.begin(), meshes->grounds.end(), [&](auto& ref) { return isFloorOfPlanks(kenv, ref.get()); })) continue;
		if (!meshes || std::none_of(meshes->grounds.begin(), meshes->grounds.end(), [&](auto& ref) { return ref.get() && isAdded(kenv, ref.get()); })) continue;
		std::vector<Entry> entries;
		for (auto& ref : meshes->grounds) {
			Entry& entry = entries.emplace_back();
			entry.ground = ref.get();
			if (!entry.ground) continue;
			CDynamicGround* moving = entry.ground->dyncast<CDynamicGround>();
			entry.moving = moving != nullptr;
			entry.planks = own ? isFloorOfPlanks(kenv, entry.ground) : isAdded(kenv, entry.ground);
			entry.terrain = !moving && (isFloorOfPlanks(kenv, entry.ground) || isGroundOfTerrain(kenv, entry.ground));
			const Matrix place = moving ? moving->getTransform() : Matrix::getIdentity();
			for (auto& triangle : entry.ground->triangles) {
				const Vector3 a = entry.ground->vertices[triangle.indices[0]].transform(place), b = entry.ground->vertices[triangle.indices[1]].transform(place), c = entry.ground->vertices[triangle.indices[2]].transform(place);
				const float area = (b.x - a.x) * (c.z - a.z) - (c.x - a.x) * (b.z - a.z);
				if (std::abs(area) < 1e-5f) continue;
				const Flat f = { a.x, a.y, a.z, b.x, b.y, b.z, c.x, c.y, c.z, area, std::min({ a.x, b.x, c.x }), std::max({ a.x, b.x, c.x }), std::min({ a.z, b.z, c.z }), std::max({ a.z, b.z, c.z }) };
				entry.parts.push_back(f);
				entry.lowX = std::min(entry.lowX, f.lowX), entry.highX = std::max(entry.highX, f.highX);
				entry.lowZ = std::min(entry.lowZ, f.lowZ), entry.highZ = std::max(entry.highZ, f.highZ);
			}
		}

		const size_t count = entries.size();
		std::vector<std::vector<size_t>> after(count);	// which ones have to come later
		std::vector<int> before(count, 0);
		for (size_t i = 0; i < count; ++i)
			for (size_t j = i + 1; j < count; ++j) {
				const Entry &a = entries[i], &b = entries[j];
				if (!own && !a.planks && !b.planks) continue;
				if (a.parts.empty() || b.parts.empty() || a.highX <= b.lowX || b.highX <= a.lowX || a.highZ <= b.lowZ || b.highZ <= a.lowZ) continue;
				float higherA = 0.0f, higherB = 0.0f;
				bool touch = false;
				for (const Entry* one : { &a, &b })
					for (const Flat& f : one->parts) {
						const float x = (f.ax + f.bx + f.cx) / 3.0f, z = (f.az + f.bz + f.cz) / 3.0f, ya = a.heightAt(x, z), yb = b.heightAt(x, z);
						if (ya == -FLT_MAX || yb == -FLT_MAX) continue;
						touch = true;
						higherA = std::max(higherA, ya - yb);
						higherB = std::max(higherB, yb - ya);
					}
				if (!touch) continue;
				bool isFirst;
				if (std::max(higherA, higherB) > SAME) isFirst = higherA >= higherB;
				else if (a.moving != b.moving) isFirst = a.moving;	// it can go up
				else if (a.terrain != b.terrain) isFirst = a.terrain;
				else continue;
				after[isFirst ? i : j].push_back(isFirst ? j : i);
				++before[isFirst ? j : i];
			}

		// Everything else stays in its order
		std::vector<size_t> order;
		std::set<size_t> free, left;
		for (size_t i = 0; i < count; ++i) {
			left.insert(i);
			if (!before[i]) free.insert(i);
		}
		if (!own) {	// the grounds of the game keep their order, planks only slip in before the first one that is below them
			std::vector<bool> done(count, false);
			std::function<void(size_t)> put = [&](size_t i) {
				if (done[i]) return;
				done[i] = true;
				for (size_t p = 0; p < count; ++p)
					if (entries[p].planks && !done[p] && std::find(after[p].begin(), after[p].end(), i) != after[p].end()) put(p);
				order.push_back(i);
			};
			for (size_t i = 0; i < count; ++i)
				if (!entries[i].planks) put(i);
			for (size_t i = 0; i < count; ++i) put(i);
			left.clear();
		}
		while (!left.empty()) {
			const size_t next = free.empty() ? *left.begin() : *free.begin();	// empty: they lie over each other in a circle
			free.erase(next);
			left.erase(next);
			order.push_back(next);
			for (size_t other : after[next])
				if (--before[other] == 0 && left.count(other)) free.insert(other);
		}
		if (std::is_sorted(order.begin(), order.end())) continue;
		auto sorted = meshes->grounds;
		for (size_t i = 0; i < count; ++i) sorted[i] = meshes->grounds[order[i]];
		meshes->grounds = std::move(sorted);
		++changed;
	}
	return changed;
}
