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
	const char *FENCE_NAME = "new_fence_", *PLANKS_NAME = "new_planks_", *DECO_NAME = "new_scenery_", *WALL_END = "_wall", *FLOOR_END = "_floor", *TEMPLATE = "S--_";
	// Like the invisible walls of the game: nobody can jump over them
	const float WALL_HEIGHT = 6.0f, WALL_BELOW = 0.5f, THINNEST = 0.5f, HERO = 2.5f;
	// Like the floors of the game: a bit above the planks, and a smooth ramp over stairs that starts a little before them
	const float ABOVE_PLANKS = 0.1f, BEFORE_STAIRS = 0.3f;
	const float HANGING = 0.6f;	// vines and ceiling roots have their place at the top: they start above the floor, not below it

	CKAnyGeometry* lender(CKAnyGeometry* geo) { return geo->duplicateGeo ? geo->duplicateGeo.get() : geo; }

	// The level file has one model of each kind. All fences in the sectors borrow it
	CNode* templateOf(KEnvironment& kenv, const SceneryKind& kind)
	{
		const std::string start = std::string(TEMPLATE) + kind.model;
		for (CKObject* object : kenv.levelObjects.getClassType<CNode>().objects)
			if (std::string_view(kenv.getObjectName(object)).starts_with(start))
				if (CNode* node = object->cast<CNode>(); node->geometry && lender(node->geometry.get())->clump) {
					const CMaterial* material = node->geometry->material.get();	// some grass of level 8 is joined with other parts of that level
					if (!material || !(material->arPfxAnotherMaterial || material->arPfxGeometry)) return node;
				}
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

	std::string freeName(KEnvironment& kenv, const char* start)
	{
		std::set<std::string> used;
		for (auto& sector : kenv.sectorObjects)
			for (CKObject* object : sector.getClassType<CNode>().objects) used.insert(kenv.getObjectName(object));
		for (int i = 1;; ++i)
			if (std::string name = fmt::format("{}{:02}", start, i); !used.count(name)) return name;
	}

	bool startsWith(const KEnvironment& kenv, CKObject* object, const char* start) { return object && std::string_view(kenv.getObjectName(object)).starts_with(start); }

	CGround* groundNamed(KEnvironment& kenv, CKObject* scenery, const char* end)
	{
		const int sector = kenv.getObjectSector(scenery);
		if (sector < 0 || !isNewScenery(kenv, scenery)) return nullptr;
		const std::string name = std::string(kenv.getObjectName(scenery)) + end;
		for (CKObject* object : kenv.sectorObjects[sector].getClassType<CGround>().objects)
			if (name == kenv.getObjectName(object)) return object->cast<CGround>();
		return nullptr;
	}

	// The first one of the sector, if it can be walked on: the game takes the first that fits. Saving puts all of them in order
	CGround* newGround(KEnvironment& kenv, CKObject* scenery, const char* end)
	{
		const int sector = kenv.getObjectSector(scenery);
		CKMeshKluster* meshes = kenv.sectorObjects[sector].getFirst<CKMeshKluster>();
		CGround* ground = kenv.createObject<CGround>(sector);
		nameNew(kenv, ground, std::string(kenv.getObjectName(scenery)) + end);
		ground->x2sectorObj = kenv.levelObjects.getClassType<CKSector>().objects.at(sector + 1)->cast<CKSector>();
		meshes->grounds.emplace_back(ground);
		return ground;
	}

	// The floor of planks, in the place of the model: strips of four corners, two on each side
	std::vector<std::pair<Vector3, Vector3>> stripsOf(const SceneryKind& kind, const Vector3& low, const Vector3& high)
	{
		std::vector<std::pair<Vector3, Vector3>> lines;
		if (kind.use == SceneryUse::CURVE) {	// a quarter of a circle around its own place
			const int PARTS = 8;
			const float outer = std::min(high.x, high.z), inner = outer * 0.49f;
			for (int i = 0; i <= PARTS; ++i) {
				const float angle = 1.5707963f * i / PARTS, x = std::sin(angle), z = std::cos(angle);
				lines.push_back({ Vector3(x * inner, ABOVE_PLANKS, z * inner), Vector3(x * outer, ABOVE_PLANKS, z * outer) });
			}
		}
		else {
			const bool stairs = kind.use == SceneryUse::STAIRS;
			const float start = low.z - (stairs ? BEFORE_STAIRS : 0.0f);
			lines.push_back({ Vector3(low.x, stairs ? 0.0f : ABOVE_PLANKS, start), Vector3(high.x, stairs ? 0.0f : ABOVE_PLANKS, start) });
			lines.push_back({ Vector3(low.x, stairs ? high.y + ABOVE_PLANKS : ABOVE_PLANKS, high.z), Vector3(high.x, stairs ? high.y + ABOVE_PLANKS : ABOVE_PLANKS, high.z) });
		}
		return lines;
	}

	// The game may not look outside of these boxes. They only grow
	void growBoxes(KEnvironment& kenv, CGround* ground)
	{
		const int sector = kenv.getObjectSector(ground);
		CKSector* owner = kenv.levelObjects.getClassType<CKSector>().objects.at(sector + 1)->cast<CKSector>();
		for (AABoundingBox* box : { &kenv.sectorObjects[sector].getFirst<CKMeshKluster>()->aabb, &owner->boundaries })
			for (const Vector3& corner : { ground->aabb.lowCorner, ground->aabb.highCorner }) box->mergePoint(corner);
	}

	bool wholeBox(CKObject* object, Vector3& low, Vector3& high)
	{
		const float far = std::numeric_limits<float>::infinity();
		low = Vector3(far, far, far);
		high = Vector3(-far, -far, -far);
		CNode* node = object ? object->dyncast<CNode>() : nullptr;
		for (CKAnyGeometry* geo = node ? node->geometry.get() : nullptr; geo; geo = geo->nextGeo.get())
			if (CKAnyGeometry* owner = lender(geo); owner->clump && owner->clump->atomic.geometry)
				for (const Vector3& v : owner->clump->atomic.geometry->verts) {
					low = Vector3(std::min(low.x, v.x), std::min(low.y, v.y), std::min(low.z, v.z));
					high = Vector3(std::max(high.x, v.x), std::max(high.y, v.y), std::max(high.z, v.z));
				}
		return low.x <= high.x;
	}

	void planksMoved(EditorInterface& ui, CNode* planks, CGround* floor)
	{
		const SceneryKind* kind = sceneryKind(ui.kenv, planks);
		Vector3 low, high;
		if (!kind || !wholeBox(planks, low, high)) return;
		const Matrix place = planks->getGlobalMatrix();
		std::vector<Vector3> corners;
		for (auto& [a, b] : stripsOf(*kind, low, high))
			for (const Vector3& corner : { a.transform(place), b.transform(place) }) {
				if (!std::isfinite(corner.x + corner.y + corner.z)) return;
				corners.push_back(corner);
			}
		floor->editing = std::nullopt;
		floor->vertices = corners;
		floor->triangles.clear();
		floor->aabb = AABoundingBox();
		for (const Vector3& corner : corners) floor->aabb.mergePoint(corner);
		for (size_t i = 0; i + 3 < corners.size(); i += 2)
			for (std::array<uint16_t, 3> t : { std::array<uint16_t, 3>{ (uint16_t)i, (uint16_t)(i + 2), (uint16_t)(i + 1) }, std::array<uint16_t, 3>{ (uint16_t)(i + 1), (uint16_t)(i + 2), (uint16_t)(i + 3) } }) {
				if ((corners[t[1]] - corners[t[0]]).cross(corners[t[2]] - corners[t[0]]).y < 0.0f) std::swap(t[1], t[2]);	// mirrored
				floor->triangles.push_back({ t });
			}
		growBoxes(ui.kenv, floor);
		ui.gndmdlcache.clear();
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

const char* const arthuritis::FENCES = "Fences and barriers";

const std::vector<SceneryKind>& arthuritis::sceneryKinds()
{
	static const std::vector<SceneryKind> kinds = {
		{ "kit_barriere01", "Fence", "Barriere", { 1, 2, 3, 4, 5 }, FENCES, SceneryUse::WALL },
		{ "kit_barriere_travaux01", "Plank barrier", "Barriere de planches", { 4 }, FENCES, SceneryUse::WALL },
		{ "kit_rambarde_droite01", "Branch fence", "Barriere de branches", { 2 }, FENCES, SceneryUse::WALL },
		{ "kit_grille_combat01", "Combat fence (Door)", "Grille de combat (porte)", { 2 }, FENCES, SceneryUse::WALL },
		{ "kit_grilles_combat02", "Combat fence (Narrow)", "Grille de combat (etroite)", { 2, 6, 9, 10, 12, 13 }, FENCES, SceneryUse::WALL },
		{ "kit_grilles_combat03", "Combat fence (Wide)", "Grille de combat (large)", { 2, 6, 9, 10, 12, 13 }, FENCES, SceneryUse::WALL },
		{ "kit_grilles_combat04", "Combat fence (Wheel)", "Grille de combat (roue)", { 2, 6, 9, 10, 12, 13 }, FENCES, SceneryUse::WALL },
		// Planks and stairs
		{ "kit_ponton_droit01_near", "Planks (Short)", "Planches (court)", { 2, 3, 5, 9 }, "Planks and stairs", SceneryUse::FLOOR },
		{ "kit_ponton_droit02_near", "Planks (Long)", "Planches (long)", { 1, 2, 3 }, "Planks and stairs", SceneryUse::FLOOR },
		{ "kit_ponton_rondquart01_near", "Planks (Curve)", "Planches (courbe)", { 2 }, "Planks and stairs", SceneryUse::CURVE },
		{ "kit_plateforme_planches01_near", "Planks (Large floor)", "Planches (grand sol)", { 3 }, "Planks and stairs", SceneryUse::FLOOR },
		{ "kit_planches01_near", "Loose planks", "Planches en vrac", { 2, 3, 5 }, "Planks and stairs", SceneryUse::FLOOR },
		{ "kit_planche_seul01_near", "One plank", "Une planche", { 5 }, "Planks and stairs", SceneryUse::FLOOR },
		{ "kit_escalier_bois01_near", "Wooden stairs", "Escalier en bois", { 3, 5 }, "Planks and stairs", SceneryUse::STAIRS },
		{ "kit_plaque_metal01_near", "Metal plate (Small)", "Plaque de metal (petite)", { 10 }, "Planks and stairs", SceneryUse::FLOOR },
		{ "kit_plaque_metal_trouee02_near", "Metal plate (Holes, small)", "Plaque trouee (petite)", { 10, 12 }, "Planks and stairs", SceneryUse::FLOOR },
		{ "kit_plaque_metal_trouee01_near", "Metal plate (Holes, large)", "Plaque trouee (grande)", { 12 }, "Planks and stairs", SceneryUse::FLOOR },
		// Posts
		{ "kit_poto_h01_near", "Posts (H)", "Poteaux (H)", { 1, 2, 3, 4, 5 }, "Posts", SceneryUse::NOTHING },
		{ "kit_poto_x01_near", "Posts (X)", "Poteaux (X)", { 1, 2, 3, 5 }, "Posts", SceneryUse::NOTHING },
		{ "kit_poto_xseul01_near", "Crossed beams", "Poutres croisees", { 1, 2, 3, 5 }, "Posts", SceneryUse::NOTHING },
		// Village things
		{ "kit_caisse01_near", "Open crate", "Caisse ouverte", { 2, 4, 5 }, "Village things", SceneryUse::NOTHING },
		{ "kit_sacs01_near", "Sacks", "Sacs", { 2, 4, 5 }, "Village things", SceneryUse::NOTHING },
		{ "kit_pot_terre01_near", "Clay pot", "Pot en terre", { 1, 2, 3, 4 }, "Village things", SceneryUse::NOTHING },
		{ "kit_pot_crante01_near", "Notched pot", "Pot crante", { 2 }, "Village things", SceneryUse::NOTHING },
		{ "kit_pots_groupe01_near", "Group of pots", "Groupe de pots", { 1 }, "Village things", SceneryUse::NOTHING },
		{ "kit_puits01_near", "Well", "Puits", { 2 }, "Village things", SceneryUse::WALL },
		{ "kit_etagere01_near", "Shelf", "Etagere", { 5 }, "Village things", SceneryUse::NOTHING },
		{ "kit_pancarte_pied01_near", "Sign post", "Pancarte", { 2 }, "Village things", SceneryUse::NOTHING },
		{ "kit_porte_entree01_near", "Round door", "Porte ronde", { 1, 2, 3, 4 }, "Village things", SceneryUse::NOTHING },
		{ "kit_maison_haute01_near", "House (Tall)", "Maison (haute)", { 2 }, "Village things", SceneryUse::WALL },
		{ "kit_maison_ronde01_near", "House (Round 1)", "Maison (ronde 1)", { 1, 2, 4 }, "Village things", SceneryUse::WALL },
		{ "kit_maison_ronde02_near", "House (Round 2)", "Maison (ronde 2)", { 2 }, "Village things", SceneryUse::WALL },
		{ "kit_maison_detruite01_near", "House (Ruin)", "Maison (ruine)", { 2 }, "Village things", SceneryUse::WALL },
		{ "kit_grue01_near_my", "Crane", "Grue", { 3 }, "Village things", SceneryUse::NOTHING },
		{ "kit_table_kc01_near", "Broken table", "Table cassee", { 9 }, "Village things", SceneryUse::NOTHING },
		{ "kit_boucle_corde01_near", "Loop of rope", "Boucle de corde", { 9, 10, 12, 13 }, "Village things", SceneryUse::NOTHING },
		{ "kit_braisero_seide01_near", "Brazier", "Brasero", { 10 }, "Village things", SceneryUse::NOTHING },
		// Lamps and lights
		{ "kit_lampe_basse01_near", "Lamp (Low)", "Lampe (basse)", { 1, 2, 3, 4 }, "Lamps and lights", SceneryUse::NOTHING },
		{ "kit_lampe_haute01_near", "Lamp (High)", "Lampe (haute)", { 1, 4 }, "Lamps and lights", SceneryUse::NOTHING },
		{ "kit_lampe_mouf01_near", "Lamp (Mouf)", "Lampe (Mouf)", { 2, 4, 5 }, "Lamps and lights", SceneryUse::NOTHING },
		{ "kit_lampe_cage_amour01_near", "Lamp (Flower cage)", "Lampe (cage d'amour)", { 1, 3, 4 }, "Lamps and lights", SceneryUse::NOTHING },
		{ "kit_lampion01_near", "Lantern (Standing)", "Lampion (pose)", { 9 }, "Lamps and lights", SceneryUse::NOTHING },
		{ "kit_lampion_kc01_near", "Lantern (Hanging)", "Lampion (suspendu)", { 9 }, "Lamps and lights", SceneryUse::NOTHING },
		{ "kit_lampadaire_necro01_near", "Street lamp 1", "Lampadaire 1", { 10, 13 }, "Lamps and lights", SceneryUse::NOTHING },
		{ "kit_lampadaire_necro02_near", "Street lamp 2", "Lampadaire 2", { 13 }, "Lamps and lights", SceneryUse::NOTHING },
		{ "kit_rayon_lumineux02_near", "Light beam", "Rayon lumineux", { 5, 6, 7, 9, 10 }, "Lamps and lights", SceneryUse::NOTHING },
		// Totems and stones
		{ "kit_totem_rond01_near", "Totem (Round)", "Totem (rond)", { 1, 2, 4, 5 }, "Totems and stones", SceneryUse::NOTHING },
		{ "kit_totem_duo01_near", "Totem (Two)", "Totem (duo)", { 1, 2, 4, 5 }, "Totems and stones", SceneryUse::NOTHING },
		{ "kit_totem_moyen01_near", "Totem (Middle)", "Totem (moyen)", { 1, 2, 3, 4, 5 }, "Totems and stones", SceneryUse::NOTHING },
		{ "kit_totem_gros01_near", "Totem (Large)", "Totem (gros)", { 1, 2, 3, 4, 5 }, "Totems and stones", SceneryUse::NOTHING },
		{ "kit_totem_fin01_near", "Totem (Thin)", "Totem (fin)", { 2, 3, 5 }, "Totems and stones", SceneryUse::NOTHING },
		{ "kit_totem_encours01_near", "Totem (Unfinished)", "Totem (en cours)", { 2, 5 }, "Totems and stones", SceneryUse::NOTHING },
		{ "kit_caillou_tas01_near", "Small stones", "Petits cailloux", { 1, 4 }, "Totems and stones", SceneryUse::NOTHING },
		{ "kit_tas_caillou01_near", "Heap of stones", "Tas de cailloux", { 6, 8 }, "Totems and stones", SceneryUse::WALL },
		{ "kit_pic_grand_mogoth01_near", "Spike (Large)", "Pic (grand)", { 2, 4, 8 }, "Totems and stones", SceneryUse::NOTHING },
		{ "kit_pic_petit_mogoth01_near", "Spike (Small)", "Pic (petit)", { 2, 8 }, "Totems and stones", SceneryUse::NOTHING },
		{ "kit_pic2x4_mogoth01_near", "Spikes (2 x 4)", "Pics (2 x 4)", { 2, 4 }, "Totems and stones", SceneryUse::WALL },
		{ "kit_pic4x8_mogoth01_near", "Spikes (4 x 8)", "Pics (4 x 8)", { 2, 4 }, "Totems and stones", SceneryUse::WALL },
		// Flowers and plants
		{ "kit_fleur_clochette01_near", "Bellflower 1", "Clochette 1", { 1, 2 }, "Flowers and plants", SceneryUse::NOTHING },
		{ "kit_fleur_clochette02_near", "Bellflower 2", "Clochette 2", { 6 }, "Flowers and plants", SceneryUse::NOTHING },
		{ "kit_fleur_clochette03_near", "Bellflower 3", "Clochette 3", { 6 }, "Flowers and plants", SceneryUse::NOTHING },
		{ "kit_coquelicot01_near", "Poppy 1", "Coquelicot 1", { 6, 7, 8 }, "Flowers and plants", SceneryUse::NOTHING },
		{ "kit_coquelicot02_near", "Poppy 2", "Coquelicot 2", { 6 }, "Flowers and plants", SceneryUse::NOTHING },
		{ "kit_trefle_solo01_near", "Clover (Tall)", "Trefle (haut)", { 1, 2, 3, 4 }, "Flowers and plants", SceneryUse::NOTHING },
		{ "kit_trefle_solo02_near", "Clover (Low)", "Trefle (bas)", { 2, 4 }, "Flowers and plants", SceneryUse::NOTHING },
		{ "kit_trefle_duo01_near", "Clover (Two)", "Trefle (duo)", { 1, 2, 3, 4 }, "Flowers and plants", SceneryUse::NOTHING },
		{ "kit_plante_deco01_near", "Curly plant", "Plante bouclee", { 1 }, "Flowers and plants", SceneryUse::NOTHING },
		{ "kit_plante_herisson01_near", "Hedgehog plant", "Plante herisson", { 1, 2, 3, 4 }, "Flowers and plants", SceneryUse::NOTHING },
		{ "kit_plante_feuillue01_near", "Leafy plant", "Plante feuillue", { 2, 4 }, "Flowers and plants", SceneryUse::NOTHING },
		{ "kit_plante_cornet01_near", "Cone plant", "Plante cornet", { 2, 4 }, "Flowers and plants", SceneryUse::NOTHING },
		{ "kit_plante_mousse01_near", "Moss plant 1", "Plante mousse 1", { 2, 3, 4, 6 }, "Flowers and plants", SceneryUse::NOTHING },
		{ "kit_plante_mousse03_near", "Moss plant 3", "Plante mousse 3", { 1, 3, 4 }, "Flowers and plants", SceneryUse::NOTHING },
		{ "kit_plante_mousse04_near", "Moss plant 4", "Plante mousse 4", { 2, 3, 4, 6 }, "Flowers and plants", SceneryUse::NOTHING },
		{ "kit_plante_mousse05_near", "Moss plant 5", "Plante mousse 5", { 1, 2, 3, 4, 6 }, "Flowers and plants", SceneryUse::NOTHING },
		{ "kit_plante02_modif_near", "Tall flower", "Grande fleur", { 8 }, "Flowers and plants", SceneryUse::NOTHING },
		{ "kit_plant_tomate01_near", "Tomato plant", "Plant de tomate", { 1 }, "Flowers and plants", SceneryUse::NOTHING },
		{ "kit_asperges01_near", "Asparagus", "Asperges", { 1 }, "Flowers and plants", SceneryUse::NOTHING },
		{ "kit_citrouille01_near", "Pumpkin", "Citrouille", { 1 }, "Flowers and plants", SceneryUse::WALL },
		{ "kit_noix01_near", "Walnut", "Noix", { 6 }, "Flowers and plants", SceneryUse::WALL },
		{ "kit_graine_erable01_near", "Maple seed", "Graine d'erable", { 2 }, "Flowers and plants", SceneryUse::NOTHING },
		{ "kit_feuille_moyenne01_near", "Leaf", "Feuille", { 4, 7 }, "Flowers and plants", SceneryUse::NOTHING },
		{ "kit_feuille_branchette01_near", "Twig with a leaf", "Branchette avec feuille", { 1 }, "Flowers and plants", SceneryUse::NOTHING },
		{ "kit_branchette01_near", "Twig", "Branchette", { 2, 5 }, "Flowers and plants", SceneryUse::NOTHING },
		{ "kit_tige_courbe01_near", "Bent grass", "Tige courbe", { 7 }, "Flowers and plants", SceneryUse::NOTHING },
		// Grass
		{ "kit_herbe02_near", "Grass (Small)", "Herbe (petite)", { 2, 4 }, "Grass", SceneryUse::NOTHING },
		{ "kit_ligneherbes01_near", "Row of grass (Long)", "Ligne d'herbes (longue)", { 6, 7, 8 }, "Grass", SceneryUse::NOTHING },
		{ "kit_ligneherbes02_near", "Row of grass (Short)", "Ligne d'herbes (courte)", { 6, 7 }, "Grass", SceneryUse::NOTHING },
		{ "kit_mauvaise_herbe01_near", "Weeds", "Mauvaises herbes", { 6, 7, 8 }, "Grass", SceneryUse::NOTHING },
		{ "kit_touffe_herbe01_near", "Tuft of grass 1", "Touffe d'herbe 1", { 6 }, "Grass", SceneryUse::NOTHING },
		{ "kit_touffe_herbe02_near", "Tuft of grass 2", "Touffe d'herbe 2", { 6, 8 }, "Grass", SceneryUse::NOTHING },
		{ "kit_touffe_herbe03_near", "Tuft of grass 3", "Touffe d'herbe 3", { 1, 6, 7, 8 }, "Grass", SceneryUse::NOTHING },
		{ "kit_touffe_herbe04_near", "Tuft of grass 4", "Touffe d'herbe 4", { 6, 7 }, "Grass", SceneryUse::NOTHING },
		{ "kit_touffe_herbe05_near", "Tuft of grass 5", "Touffe d'herbe 5", { 8 }, "Grass", SceneryUse::NOTHING },
		// Mushrooms and moss
		{ "kit_champi_gros01_near", "Mushroom (Large)", "Champignon (gros)", { 2, 4 }, "Mushrooms and moss", SceneryUse::NOTHING },
		{ "kit_champi_duo_bolet_near", "Mushrooms (Boletus)", "Champignons (bolets)", { 1, 4 }, "Mushrooms and moss", SceneryUse::NOTHING },
		{ "kit_champi_duo_noir01_near", "Mushrooms (Black)", "Champignons (noirs)", { 1, 2, 3, 7 }, "Mushrooms and moss", SceneryUse::NOTHING },
		{ "kit_champi_duo_ombrelle01_near", "Mushrooms (Umbrella)", "Champignons (ombrelles)", { 2, 3, 7 }, "Mushrooms and moss", SceneryUse::NOTHING },
		{ "kit_champi_fin_trio01_near", "Mushrooms (Three thin)", "Champignons (trio fin)", { 2, 3, 4, 5, 7 }, "Mushrooms and moss", SceneryUse::NOTHING },
		{ "kit_champi_lichen_gros01_near", "Lichen (Large)", "Lichen (gros)", { 3 }, "Mushrooms and moss", SceneryUse::NOTHING },
		{ "kit_champi_lichen_petit02_near", "Lichen (Small)", "Lichen (petit)", { 3 }, "Mushrooms and moss", SceneryUse::NOTHING },
		{ "kit_champigon_clochette01_near", "Mushroom (Bell)", "Champignon (clochette)", { 5, 7 }, "Mushrooms and moss", SceneryUse::NOTHING },
		{ "kit_mousse_boule01_near", "Moss (Ball 1)", "Mousse (boule 1)", { 1, 2, 3, 4, 5, 6, 7, 8 }, "Mushrooms and moss", SceneryUse::NOTHING },
		{ "kit_mousse_boule02_near", "Moss (Ball 2)", "Mousse (boule 2)", { 1, 2, 3, 4, 5, 6, 7, 8 }, "Mushrooms and moss", SceneryUse::NOTHING },
		{ "kit_mousse_forme_grande01_near", "Moss (Large)", "Mousse (grande)", { 1, 2, 3, 4, 5, 6, 7, 8 }, "Mushrooms and moss", SceneryUse::NOTHING },
		{ "kit_mousse_forme_petite01_near", "Moss (Small)", "Mousse (petite)", { 1, 2, 3, 4, 5, 6, 7 }, "Mushrooms and moss", SceneryUse::NOTHING },
		{ "kit_mousse_forme_rectangle01_near", "Moss (Long)", "Mousse (rectangle)", { 1, 2, 3, 4, 5, 6, 7, 8 }, "Mushrooms and moss", SceneryUse::NOTHING },
		{ "kit_mousse_forme_ronde01_near", "Moss (Round)", "Mousse (ronde)", { 1, 2, 3, 4, 5, 6, 7, 8 }, "Mushrooms and moss", SceneryUse::NOTHING },
		{ "kit_mousse_forme_murale01_near", "Moss (Wall)", "Mousse (mur)", { 2, 4, 5, 6 }, "Mushrooms and moss", SceneryUse::NOTHING },
		{ "kit_mousse_angle01_near", "Moss (Corner)", "Mousse (angle)", { 1, 3, 5, 6, 7 }, "Mushrooms and moss", SceneryUse::NOTHING },
		// Roots and vines
		{ "kit_racines_entremelees01_near", "Tangled roots", "Racines entremelees", { 1, 2, 3, 4, 5, 6, 7 }, "Roots and vines", SceneryUse::NOTHING },
		{ "kit_racine_bout01_near", "End of a root", "Bout de racine", { 5 }, "Roots and vines", SceneryUse::NOTHING },
		{ "kit_racine_murale01_near", "Root (Wall)", "Racine (mur)", { 4, 5, 7 }, "Roots and vines", SceneryUse::NOTHING },
		{ "kit_racine_plafond", "Root (Ceiling)", "Racine (plafond)", { 5 }, "Roots and vines", SceneryUse::NOTHING },
		{ "kit_lierre01_near", "Ivy", "Lierre", { 1, 2, 3, 4 }, "Roots and vines", SceneryUse::NOTHING },
		{ "kit_liane_spirale01_near", "Vine (Spiral)", "Liane (spirale)", { 2, 5 }, "Roots and vines", SceneryUse::NOTHING },
		{ "kit_liane_spirale_base01_near", "Vine (Simple)", "Liane (simple)", { 5 }, "Roots and vines", SceneryUse::NOTHING },
		// Metal and small finds
		{ "kit_barres_mecano01_near", "Toy bars", "Barres mecano", { 8 }, "Metal and small finds", SceneryUse::NOTHING },
		{ "kit_clou_long01_near", "Nail", "Clou", { 8 }, "Metal and small finds", SceneryUse::NOTHING },
		{ "kit_visse02_near", "Screw", "Vis", { 10 }, "Metal and small finds", SceneryUse::NOTHING },
		{ "kit_boucle_fil_de_fer01_near", "Loop of wire", "Boucle de fil de fer", { 8, 12 }, "Metal and small finds", SceneryUse::NOTHING },
		{ "kit_cable02_near", "Cable", "Cable", { 9 }, "Metal and small finds", SceneryUse::NOTHING },
		{ "kit_plaque_huile_grande01_near", "Oil stain (Large)", "Tache d'huile (grande)", { 13 }, "Metal and small finds", SceneryUse::NOTHING },
		{ "kit_plaque_huile_moyenne01_near", "Oil stain (Middle)", "Tache d'huile (moyenne)", { 13 }, "Metal and small finds", SceneryUse::NOTHING },
		{ "kit_plaque_huile_petite01_near", "Oil stain (Small)", "Tache d'huile (petite)", { 13 }, "Metal and small finds", SceneryUse::NOTHING },
		{ "kit_goutte_eau01_near", "Drop of water", "Goutte d'eau", { 3 }, "Metal and small finds", SceneryUse::NOTHING } };
	return kinds;
}

const SceneryKind* arthuritis::sceneryKind(const KEnvironment& kenv, CKObject* object)
{
	CNode* node = object ? object->dyncast<CNode>() : nullptr;
	if (!node || !node->geometry) return nullptr;
	const std::string_view model = kenv.getObjectName(lender(node->geometry.get()));
	for (auto& kind : sceneryKinds())
		if (model.starts_with(kind.model)) return &kind;
	return nullptr;
}

bool arthuritis::isFenceKind(const SceneryKind* kind) { return kind && kind->group == FENCES; }
bool arthuritis::isPlanksKind(const SceneryKind* kind) { return kind && (kind->use == SceneryUse::FLOOR || kind->use == SceneryUse::STAIRS || kind->use == SceneryUse::CURVE); }

bool arthuritis::levelHasScenery(KEnvironment& kenv, const SceneryKind& kind) { return templateOf(kenv, kind) != nullptr; }

bool arthuritis::isNewPlanks(const KEnvironment& kenv, CKObject* object) { return object && object->isSubclassOf<CNode>() && startsWith(kenv, object, PLANKS_NAME); }

bool arthuritis::isNewScenery(const KEnvironment& kenv, CKObject* object)
{
	return object && object->isSubclassOf<CNode>() && (startsWith(kenv, object, FENCE_NAME) || startsWith(kenv, object, PLANKS_NAME) || startsWith(kenv, object, DECO_NAME));
}

bool arthuritis::isWallOfFence(const KEnvironment& kenv, CGround* ground)
{
	return ground && ground->triangles.size() == 2 && ground->finiteWalls.size() == 4 && (startsWith(kenv, ground, FENCE_NAME) || startsWith(kenv, ground, DECO_NAME));
}

bool arthuritis::isFloorOfPlanks(const KEnvironment& kenv, CGround* ground) { return ground && startsWith(kenv, ground, PLANKS_NAME); }

CGround* arthuritis::wallOfFence(KEnvironment& kenv, CKObject* fence) { return groundNamed(kenv, fence, WALL_END); }
CGround* arthuritis::floorOfPlanks(KEnvironment& kenv, CKObject* planks) { return groundNamed(kenv, planks, FLOOR_END); }

float arthuritis::lowestPoint(CKObject* scenery)
{
	Vector3 low, high;
	return wholeBox(scenery, low, high) ? low.y : 0.0f;
}

CNode* arthuritis::addScenery(EditorInterface& ui, const SceneryKind& kind, const Vector3& place, KEnvironment& source)
{
	auto& kenv = ui.kenv;
	const int to = sectorAt(kenv, place) - 1;
	CNode* original = templateOf(source, kind);
	CKMeshKluster* meshes = to >= 0 ? kenv.sectorObjects[to].getFirst<CKMeshKluster>() : nullptr;
	if (!original || !meshes) return nullptr;
	CNode* fence = copyScenery(ui, original, source, to);
	if (!fence) return nullptr;
	const bool planks = isPlanksKind(&kind), isFence = isFenceKind(&kind);
	const std::string name = freeName(kenv, planks ? PLANKS_NAME : isFence ? FENCE_NAME : DECO_NAME);
	fence->unk1 &= ~1u;	// the originals of all copies have this, models in a sector do not
	nameNew(kenv, fence, name);
	// Across the view, in steps of 90 degrees so that all fences fit together
	Vector3 low, high;
	if (!boxOf(fence, low, high)) low = high = Vector3(0.0f, 0.0f, 0.0f);
	const bool thinInX = high.x - low.x < high.z - low.z;
	fence->transform = (isFence && thinInX != (std::abs(ui.camera.direction.x) > std::abs(ui.camera.direction.z))) ? Matrix::getRotationYMatrix(1.5707963f) : Matrix::getIdentity();
	if (planks) {	// they lead away from the camera
		const Vector3& way = ui.camera.direction;
		const bool alongX = std::abs(way.x) > std::abs(way.z);
		fence->transform = Matrix::getRotationYMatrix(alongX ? (way.x > 0.0f ? 1.5707963f : -1.5707963f) : (way.z > 0.0f ? 0.0f : 3.1415927f));
	}
	const float lowest = lowestPoint(fence);
	fence->transform.setTranslation(planks || lowest < -HANGING ? place - Vector3(0.0f, lowest, 0.0f) : place);
	if (planks) planksMoved(ui, fence, newGround(kenv, fence, FLOOR_END));
	if (kind.use == SceneryUse::WALL) setSolid(ui, fence, true);
	ui.progeocache.clear();
	return fence;
}

void arthuritis::setSolid(EditorInterface& ui, CKObject* scenery, bool solid)
{
	auto& kenv = ui.kenv;
	CGround* wall = wallOfFence(kenv, scenery);
	if (!isNewScenery(kenv, scenery) || isNewPlanks(kenv, scenery) || (wall != nullptr) == solid) return;
	if (solid) {
		wall = newGround(kenv, scenery, WALL_END);
		// The same order of corners as the walls of the game
		wall->triangles = { { { 0, 1, 2 } }, { { 0, 3, 1 } } };
		for (auto [a, b] : { std::pair(3, 0), std::pair(0, 2), std::pair(1, 3), std::pair(2, 1) }) wall->finiteWalls.push_back({ { (uint16_t)a, (uint16_t)b }, { 0.0f, 0.0f } });
		newSceneryMoved(ui, scenery);
		return;
	}
	const std::vector<Vector3> before = wall->vertices;
	std::erase_if(kenv.sectorObjects[kenv.getObjectSector(scenery)].getFirst<CKMeshKluster>()->grounds, [&](auto& ref) { return ref.get() == wall; });
	destroyObjects(kenv, { wall });
	ui.gndmdlcache.clear();
	fencesOnMap(ui, before);
}

bool arthuritis::canGoOn(const KEnvironment& kenv, CKObject* planks)
{
	const SceneryKind* kind = isNewPlanks(kenv, planks) ? sceneryKind(kenv, planks) : nullptr;
	return kind && kind->use != SceneryUse::CURVE;
}

CNode* arthuritis::addNext(EditorInterface& ui, CKObject* object)
{
	Vector3 low, high;
	if (!canGoOn(ui.kenv, object) || !wholeBox(object, low, high)) return nullptr;
	CNode* planks = object->cast<CNode>();
	const SceneryKind& kind = *sceneryKind(ui.kenv, planks);
	const Matrix place = planks->getGlobalMatrix();
	const Vector3 next = Vector3(0.0f, kind.use == SceneryUse::STAIRS ? high.y : 0.0f, high.z - low.z).transform(place);
	const int sector = ui.kenv.getObjectSector(planks);
	CNode* copy = copyScenery(ui, planks, ui.kenv, sector);	// a path stays in its sector, even above the next one
	if (!copy) return nullptr;
	nameNew(ui.kenv, copy, freeName(ui.kenv, PLANKS_NAME));
	copy->transform = place;
	copy->transform.setTranslation(next);
	planksMoved(ui, copy, newGround(ui.kenv, copy, FLOOR_END));
	ui.progeocache.clear();
	return copy;
}

void arthuritis::newSceneryMoved(EditorInterface& ui, CKObject* object)
{
	auto& kenv = ui.kenv;
	CGround* wall = wallOfFence(kenv, object);
	CNode* fence = object->dyncast<CNode>();
	if (CGround* floor = floorOfPlanks(kenv, object)) return planksMoved(ui, fence, floor);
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
	growBoxes(kenv, wall);
	ui.gndmdlcache.clear();
	fencesOnMap(ui, before);
}

int arthuritis::removeScenery(EditorInterface& ui, CKObject* object)
{
	auto& kenv = ui.kenv;
	if (!isNewScenery(kenv, object)) return 0;
	CNode* fence = object->cast<CNode>();
	std::vector<CKObject*> parts = { fence };
	for (CKAnyGeometry* geo = fence->geometry.get(); geo; geo = geo->nextGeo.get()) {
		parts.push_back(geo);
		if (geo->material) parts.push_back(geo->material.get());
	}
	std::vector<Vector3> before;
	CGround* const floor = floorOfPlanks(kenv, fence);
	if (CGround* wall = floor ? floor : wallOfFence(kenv, fence)) {
		if (!floor) before = wall->vertices;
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
	if (const SceneryKind* kind = sceneryKind(kenv, node)) return { kind->english + number, kind->french + number };
	for (char& c : name) c = (char)std::tolower((unsigned char)c);
	if (name.starts_with("kit_"))
		for (const Word& word : WORDS)
			if (name.compare(4, strlen(word.french), word.french) == 0) return { word.english + number, word.frenchText + number };
	const std::string clean = shortenName(cleanName(name.substr(0, name.find(".kif"))), Names::MAX_CHARS);
	return { clean, clean };
}
