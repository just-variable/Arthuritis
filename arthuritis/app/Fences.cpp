#include "Fences.h"
#include "AddThings.h"
#include "Names.h"
#include "Terrain.h"
#include "WalkingMap.h"

#include "EditorInterface.h"
#include "KEnvironment.h"
#include "CoreClasses/CKGeometry.h"
#include "CoreClasses/CKGraphical.h"
#include "CoreClasses/CKLogic.h"
#include "CoreClasses/CKNode.h"

#include <fmt/format.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <limits>
#include <set>
#include <string_view>

using namespace arthuritis;
using EditorUI::EditorInterface;

namespace {
	const char *FENCE_NAME = "new_fence_", *WALL_END = "_wall", *TEMPLATE = "S--_";
	// Like the invisible walls of the game: nobody can jump over them
	const float WALL_HEIGHT = 6.0f, WALL_BELOW = 0.5f, THINNEST = 0.5f, HERO = 2.5f;

	CKAnyGeometry* lender(CKAnyGeometry* geo) { return geo->duplicateGeo ? geo->duplicateGeo.get() : geo; }

	// The level file has one model of each kind. All fences in the sectors borrow it
	CNode* templateOf(KEnvironment& kenv, const FenceKind& kind)
	{
		const std::string start = std::string(TEMPLATE) + kind.model;
		for (CKObject* object : kenv.levelObjects.getClassType<CNode>().objects)
			if (std::string_view(kenv.getObjectName(object)).starts_with(start))
				if (CNode* node = object->cast<CNode>(); node->geometry && lender(node->geometry.get())->clump) return node;
		return nullptr;
	}

	// Around the part of the model that is as low as a hero. high.y: of the whole model
	bool boxOf(CNode* node, Vector3& low, Vector3& high)
	{
		const float far = std::numeric_limits<float>::infinity();
		low = Vector3(far, far, far);
		high = Vector3(-far, -far, -far);
		for (CKAnyGeometry* geo = node->geometry.get(); geo; geo = geo->nextGeo.get())
			if (CKAnyGeometry* owner = lender(geo); owner->clump && owner->clump->atomic.geometry)
				for (const Vector3& v : owner->clump->atomic.geometry->verts) {
					high.y = std::max(high.y, v.y);
					if (v.y > HERO) continue;
					low = Vector3(std::min(low.x, v.x), std::min(low.y, v.y), std::min(low.z, v.z));
					high = Vector3(std::max(high.x, v.x), high.y, std::max(high.z, v.z));
				}
		return low.x <= high.x;
	}

	std::string freeFence(KEnvironment& kenv)
	{
		std::set<std::string> used;
		for (auto& sector : kenv.sectorObjects)
			for (CKObject* object : sector.getClassType<CNode>().objects) used.insert(kenv.getObjectName(object));
		for (int i = 1;; ++i)
			if (std::string name = fmt::format("{}{:02}", FENCE_NAME, i); !used.count(name)) return name;
	}

	// Scenery of the game, with the French words in the names of its models
	struct Word { const char *french, *english, *frenchText; };
	const Word WORDS[] = {
		{ "champi", "Mushroom", "Champignon" }, { "mousse", "Moss", "Mousse" }, { "racine", "Root", "Racine" }, { "touffe", "Grass", "Herbe" }, { "herbe", "Grass", "Herbe" },
		{ "trefle", "Clover", "Trefle" }, { "tulipe", "Tulip", "Tulipe" }, { "coquelicot", "Poppy", "Coquelicot" }, { "fleur", "Flower", "Fleur" }, { "lierre", "Ivy", "Lierre" },
		{ "liane", "Vine", "Liane" }, { "plante", "Plant", "Plante" }, { "plant_", "Plant", "Plante" }, { "feuille", "Leaf", "Feuille" }, { "branch", "Branch", "Branche" },
		{ "lampadaire", "Street lamp", "Lampadaire" }, { "lampe", "Lamp", "Lampe" }, { "lampion", "Lantern", "Lampion" }, { "totem", "Totem", "Totem" }, { "poto", "Post", "Poteau" },
		{ "ponton", "Jetty", "Ponton" }, { "planche", "Planks", "Planches" }, { "plateforme", "Platform", "Plateforme" }, { "plaque", "Metal plate", "Plaque" }, { "caisse", "Crate", "Caisse" },
		{ "sacs", "Sacks", "Sacs" }, { "pot_", "Pot", "Pot" }, { "pots", "Pots", "Pots" }, { "maison", "House", "Maison" }, { "caillou", "Stones", "Cailloux" }, { "escalier", "Stairs", "Escalier" },
		{ "puits", "Well", "Puits" }, { "table", "Table", "Table" }, { "etagere", "Shelf", "Etagere" }, { "corde", "Rope", "Corde" }, { "cable", "Cable", "Cable" }, { "fil_de_fer", "Wire", "Fil de fer" },
		{ "arche", "Arch", "Arche" }, { "porte", "Doorway", "Porte" }, { "pic", "Spikes", "Pics" }, { "rayon", "Light beam", "Rayon lumineux" }, { "citrouille", "Pumpkin", "Citrouille" },
		{ "sas", "Loading tunnel", "Sas" }, { "clou", "Nail", "Clou" }, { "visse", "Screw", "Vis" }, { "agrafe", "Staple", "Agrafe" }, { "pancarte", "Sign", "Pancarte" }, { "graine", "Seed", "Graine" } };
}

const std::vector<FenceKind>& arthuritis::fenceKinds()
{
	static const std::vector<FenceKind> kinds = {
		{ "kit_barriere01", "Fence", "Barriere", { 1, 2, 3, 4, 5 } },
		{ "kit_barriere_travaux01", "Plank barrier", "Barriere de planches", { 4 } },
		{ "kit_rambarde_droite01", "Branch fence", "Barriere de branches", { 2 } },
		{ "kit_grille_combat01", "Combat fence (Door)", "Grille de combat (porte)", { 2 } },
		{ "kit_grilles_combat02", "Combat fence (Narrow)", "Grille de combat (etroite)", { 2, 6, 9, 10, 12, 13 } },
		{ "kit_grilles_combat03", "Combat fence (Wide)", "Grille de combat (large)", { 2, 6, 9, 10, 12, 13 } },
		{ "kit_grilles_combat04", "Combat fence (Wheel)", "Grille de combat (roue)", { 2, 6, 9, 10, 12, 13 } } };
	return kinds;
}

const FenceKind* arthuritis::fenceKind(const KEnvironment& kenv, CKObject* object)
{
	CNode* node = object ? object->dyncast<CNode>() : nullptr;
	if (!node || !node->geometry) return nullptr;
	const std::string_view model = kenv.getObjectName(lender(node->geometry.get()));
	for (auto& kind : fenceKinds())
		if (model.starts_with(kind.model)) return &kind;
	return nullptr;
}

bool arthuritis::levelHasFence(KEnvironment& kenv, const FenceKind& kind) { return templateOf(kenv, kind) != nullptr; }

bool arthuritis::isNewFence(const KEnvironment& kenv, CKObject* object)
{
	return object && object->isSubclassOf<CNode>() && std::string_view(kenv.getObjectName(object)).starts_with(FENCE_NAME);
}

bool arthuritis::isWallOfFence(const KEnvironment& kenv, CGround* ground)
{
	return ground && ground->triangles.size() == 2 && ground->finiteWalls.size() == 4 && std::string_view(kenv.getObjectName(ground)).starts_with(FENCE_NAME);
}

CGround* arthuritis::wallOfFence(KEnvironment& kenv, CKObject* fence)
{
	const int sector = kenv.getObjectSector(fence);
	if (sector < 0 || !isNewFence(kenv, fence)) return nullptr;
	const std::string name = std::string(kenv.getObjectName(fence)) + WALL_END;
	for (CKObject* object : kenv.sectorObjects[sector].getClassType<CGround>().objects)
		if (name == kenv.getObjectName(object)) return object->cast<CGround>();
	return nullptr;
}

CNode* arthuritis::addFence(EditorInterface& ui, const FenceKind& kind, const Vector3& place, KEnvironment& source)
{
	auto& kenv = ui.kenv;
	const int to = sectorAt(kenv, place) - 1;
	CNode* original = templateOf(source, kind);
	CKMeshKluster* meshes = to >= 0 ? kenv.sectorObjects[to].getFirst<CKMeshKluster>() : nullptr;
	if (!original || !meshes) return nullptr;
	CNode* fence = copyScenery(ui, original, source, to);
	if (!fence) return nullptr;
	const std::string name = freeFence(kenv);
	fence->unk1 &= ~1u;	// the originals of all copies have this, models in a sector do not
	nameNew(kenv, fence, name);
	// Across the view, in steps of 90 degrees so that all fences fit together
	Vector3 low, high;
	if (!boxOf(fence, low, high)) low = high = Vector3(0.0f, 0.0f, 0.0f);
	const bool thinInX = high.x - low.x < high.z - low.z;
	fence->transform = thinInX != (std::abs(ui.camera.direction.x) > std::abs(ui.camera.direction.z)) ? Matrix::getRotationYMatrix(1.5707963f) : Matrix::getIdentity();
	fence->transform.setTranslation(place);

	CGround* wall = kenv.createObject<CGround>(to);
	nameNew(kenv, wall, name + WALL_END);
	wall->x2sectorObj = kenv.levelObjects.getClassType<CKSector>().objects.at(to + 1)->cast<CKSector>();
	// The same order of corners as the walls of the game
	wall->triangles = { { { 0, 1, 2 } }, { { 0, 3, 1 } } };
	for (auto [a, b] : { std::pair(3, 0), std::pair(0, 2), std::pair(1, 3), std::pair(2, 1) }) wall->finiteWalls.push_back({ { (uint16_t)a, (uint16_t)b }, { 0.0f, 0.0f } });
	meshes->grounds.emplace_back(wall);
	fenceMoved(ui, fence);
	ui.progeocache.clear();
	return fence;
}

void arthuritis::fenceMoved(EditorInterface& ui, CKObject* object)
{
	auto& kenv = ui.kenv;
	CGround* wall = wallOfFence(kenv, object);
	CNode* fence = object->dyncast<CNode>();
	Vector3 low, high;
	if (!wall || !boxOf(fence, low, high)) return;
	const Matrix place = fence->getGlobalMatrix();
	// Thin fences get a thicker wall, so that nobody slips through
	const Vector3 size = place.getScalingVector();
	for (auto [from, to, scale] : { std::tuple(&low.x, &high.x, size.x), std::tuple(&low.z, &high.z, size.z) })
		if (const float missing = THINNEST / std::max(std::abs(scale), 0.01f) - (*to - *from); missing > 0.0f) *from -= missing * 0.5f, *to += missing * 0.5f;
	std::vector<Vector3> corners;
	for (auto [x, z] : { std::pair(high.x, high.z), std::pair(low.x, low.z), std::pair(low.x, high.z), std::pair(high.x, low.z) }) corners.push_back(Vector3(x, 0.0f, z).transform(place));
	float bottom = std::numeric_limits<float>::infinity(), top = -bottom;
	for (const Vector3& corner : corners) {
		if (!std::isfinite(corner.x + corner.y + corner.z)) return;
		bottom = std::min(bottom, corner.y);
		top = std::max(top, corner.y);
	}
	const Vector3 a = corners[0] - corners[2], b = corners[3] - corners[2];
	const float area = a.x * b.z - a.z * b.x;
	if (std::abs(area) < 1e-4f) return;	// squeezed flat, or lying on its side
	top += std::max(WALL_HEIGHT, high.y * size.y);
	const std::vector<Vector3> before = wall->vertices;
	// A mirrored fence would have its walls inside out
	if (area * ((high.x - low.x) * (low.z - high.z)) < 0.0f) std::swap(corners[0], corners[2]), std::swap(corners[1], corners[3]);
	wall->editing = std::nullopt;
	wall->vertices.clear();
	wall->aabb = AABoundingBox();
	for (const Vector3& corner : corners) {
		wall->vertices.push_back(Vector3(corner.x, top, corner.z));
		wall->aabb.mergePoint(wall->vertices.back());
	}
	wall->param3 = bottom - WALL_BELOW - top;
	for (auto& side : wall->finiteWalls) side.heights = { wall->param3, wall->param3 };
	ui.gndmdlcache.clear();
	fencesOnMap(ui, before);
}

int arthuritis::removeFence(EditorInterface& ui, CKObject* object)
{
	auto& kenv = ui.kenv;
	if (!isNewFence(kenv, object)) return 0;
	CNode* fence = object->cast<CNode>();
	std::vector<CKObject*> parts = { fence };
	for (CKAnyGeometry* geo = fence->geometry.get(); geo; geo = geo->nextGeo.get()) {
		parts.push_back(geo);
		if (geo->material) parts.push_back(geo->material.get());
	}
	std::vector<Vector3> before;
	if (CGround* wall = wallOfFence(kenv, fence)) {
		before = wall->vertices;
		std::erase_if(kenv.sectorObjects[kenv.getObjectSector(fence)].getFirst<CKMeshKluster>()->grounds, [&](auto& ref) { return ref.get() == wall; });
		parts.push_back(wall);
	}
	if (CSGBranch* parent = fence->parent ? fence->parent->dyncast<CSGBranch>() : nullptr) parent->removeChild(fence);
	const int left = destroyObjects(kenv, parts);
	ui.progeocache.clear();	// it finds models by their address, which can be used again
	ui.gndmdlcache.clear();
	if (!before.empty()) fencesOnMap(ui, before);
	return left;
}

std::pair<std::string, std::string> arthuritis::sceneryName(const KEnvironment& kenv, CKObject* node)
{
	std::string name = kenv.getObjectName(node);
	name = name.substr(0, name.find(" ("));
	// Copies of a model have a number at the end
	std::string number;
	if (const size_t line = name.rfind('_'); line != name.npos && line + 1 < name.size() && std::all_of(name.begin() + line + 1, name.end(), [](unsigned char c) { return std::isdigit(c) != 0; }))
		number = " " + std::to_string(atoi(name.c_str() + line + 1));
	if (isPile(kenv, node)) return { "Hill" + number, "Colline" + number };
	if (isTerrain(kenv, node)) return isTestHill(kenv, node) ? std::pair("Test hill" + number, "Colline d'essai" + number) : std::pair("Ground" + number, "Sol" + number);
	if (const FenceKind* kind = fenceKind(kenv, node)) return { kind->english + number, kind->french + number };
	for (char& c : name) c = (char)std::tolower((unsigned char)c);
	if (name.starts_with("kit_"))
		for (const Word& word : WORDS)
			if (name.compare(4, strlen(word.french), word.french) == 0) return { word.english + number, word.frenchText + number };
	const std::string clean = shortenName(cleanName(name.substr(0, name.find(".kif"))), Names::MAX_CHARS);
	return { clean, clean };
}
