#include "Light.h"
#include "AddThings.h"
#include "Names.h"

#include "KEnvironment.h"
#include "CoreClasses/CKHook.h"
#include "CoreClasses/CKLogic.h"
#include "CoreClasses/CKNode.h"
#include "GameClasses/CKGameOG.h"
#include "GameClasses/CKGameX2.h"

#include <imgui/imgui.h>

#include <algorithm>
#include <cmath>
#include <set>

using namespace arthuritis;
using GameOG::CKArLight;
using GameOG::CKHkArFixedMirror;
using GameOG::CKHkArTurningMirror;
using GameOG::CKHkArLightRay;
using GameOG::CKHkArReceptacle;

static const uint8_t STAYS_ON = 0x20;

bool arthuritis::isLight(CKHook* hook)
{
	return hook && (hook->isSubclassOf<CKHkArLightRay>() || hook->isSubclassOf<CKHkArReceptacle>() || hook->isSubclassOf<CKHkArFixedMirror>() || hook->isSubclassOf<CKHkArTurningMirror>());
}

static Vector3 placeOf(CSGHotSpot* spot)
{
	return Vector3(spot->csghsUnk2[0], spot->csghsUnk2[1], spot->csghsUnk2[2]).transform(spot->csghsUnk0->getGlobalMatrix());
}

static CKHook* gateOf(KEnvironment& kenv, int sector, CGround* ground)
{
	if (!ground) return nullptr;
	for (CKObject* object : kenv.levelObjects.getClassType<GameX2::CKHkDoor>().objects) {
		auto* door = object->cast<GameX2::CKHkDoor>();
		if ((int)door->x2Sector == sector && door->ckhdGround.bound && door->ckhdGround.get() == ground) return door;
	}
	return nullptr;
}

// How far it is to the first ground or wall, also the invisible ones
static float wayFree(KEnvironment& kenv, int sector, const Vector3& start, const Vector3& way, float range, CGround*& blockedBy)
{
	float nearest = range;
	blockedBy = nullptr;
	// Upright walls on a line. Heights below 0 hang down, no heights: up without end (466280 and 462150 in the game)
	auto wall = [&](const Vector3& a, const Vector3& b, const std::array<float, 2>* heights) {
		const float ex = b.x - a.x, ez = b.z - a.z, det = way.x * ez - way.z * ex;
		if (det > -1e-8f) return;	// light from behind gets through
		const float distance = ((a.x - start.x) * ez - (a.z - start.z) * ex) / det;
		const float along = ((a.x - start.x) * way.z - (a.z - start.z) * way.x) / det;
		if (along < 0.0f || along > 1.0f || distance <= 0.01f || distance >= nearest) return;
		const float y = start.y + way.y * distance, base = a.y + (b.y - a.y) * along;
		const float height = heights ? (*heights)[0] + ((*heights)[1] - (*heights)[0]) * along : 0.0f;
		if (!heights ? y >= base : (y >= std::min(base, base + height) && y <= std::max(base, base + height))) nearest = distance;
	};
	auto triangle = [&](const Vector3& a, const Vector3& b, const Vector3& c) {
		const Vector3 ab = b - a, ac = c - a, p = way.cross(ac);
		const float det = ab.dot(p);
		if (std::abs(det) < 1e-8f) return;
		const Vector3 s = start - a, q = s.cross(ab);
		const float u = s.dot(p) / det, v = way.dot(q) / det, distance = ac.dot(q) / det;
		if (u >= 0.0f && v >= 0.0f && u + v <= 1.0f && distance > 0.01f && distance < nearest) nearest = distance;
	};
	for (int list = 0; list < 2; ++list) {
		if (list && (sector < 1 || sector > (int)kenv.sectorObjects.size())) break;
		CKMeshKluster* kluster = (list ? kenv.sectorObjects[sector - 1] : kenv.levelObjects).getFirst<CKMeshKluster>();
		if (!kluster) continue;
		for (auto& ref : kluster->grounds) {
			CGround* ground = ref.get();
			if (!ground) continue;
			// Switched off. A gate switches its wall itself, so that one always counts
			if (!(ground->param2 & 1) && !gateOf(kenv, sector, ground)) continue;
			const float before = nearest;
			CDynamicGround* moving = ground->dyncast<CDynamicGround>();
			const Matrix place = moving ? moving->getTransform() : Matrix::getIdentity();
			for (auto& tri : ground->triangles) {
				Vector3 p[3];
				for (int i = 0; i < 3; ++i) p[i] = moving ? ground->vertices[tri.indices[i]].transform(place) : ground->vertices[tri.indices[i]];
				triangle(p[0], p[1], p[2]);
			}
			auto point = [&](uint16_t index) { return moving ? ground->vertices[index].transform(place) : ground->vertices[index]; };
			for (auto& finite : ground->finiteWalls) wall(point(finite.baseIndices[0]), point(finite.baseIndices[1]), &finite.heights);
			for (auto& infinite : ground->infiniteWalls) wall(point(infinite.baseIndices[0]), point(infinite.baseIndices[1]), nullptr);
			if (nearest < before) blockedBy = ground;
		}
	}
	return nearest;
}

std::vector<LightLine> arthuritis::lightLines(KEnvironment& kenv, CKObject* selected)
{
	std::vector<LightLine> lines;
	CKHook* chosen = selected ? selected->dyncast<CKHook>() : nullptr;
	if (!isLight(chosen)) chosen = nullptr;
	struct Target { CKHook* hook; CKArLight* light; Vector3 place; };
	std::vector<Target> targets;
	for (CKObject* object : kenv.levelObjects.getClassType<CKHkArReceptacle>().objects)
		if (auto* receptacle = object->cast<CKHkArReceptacle>(); receptacle->lightTarget && receptacle->node.bound && receptacle->node.get()) targets.push_back({ receptacle, receptacle, placeOf(receptacle->lightTarget.get()) });
	for (CKObject* object : kenv.levelObjects.getClassType<CKHkArFixedMirror>().objects)
		if (auto* mirror = object->cast<CKHkArFixedMirror>(); mirror->lightTarget && mirror->lightExit && mirror->node.bound && mirror->node.get()) targets.push_back({ mirror, mirror, placeOf(mirror->lightTarget.get()) });
	for (CKObject* object : kenv.levelObjects.getClassType<CKHkArTurningMirror>().objects)
		if (auto* mirror = object->cast<CKHkArTurningMirror>(); mirror->lightTarget && mirror->lightExit && mirror->turnRay && mirror->turnRay->node.bound && mirror->turnRay->node.get()) targets.push_back({ mirror, mirror, placeOf(mirror->lightTarget.get()) });
	for (CKObject* object : kenv.levelObjects.getClassType<CKHkArLightRay>().objects) {
		CKHkArLightRay* ray = object->cast<CKHkArLightRay>();
		if (ray->lightOwner || !ray->node.bound || !ray->node.get()) continue;	// mirrors send theirs below
		const int sector = (int)ray->x2Sector;
		if (!isAdded(kenv, ray) && !(chosen && (int)chosen->x2Sector == sector)) continue;
		const Matrix node = ray->node->getGlobalMatrix();
		Vector3 start = node.getTranslationVector(), way = Vector3(node._21, node._22, node._23).normal();
		float range = ray->lightRange;
		CKHook* source = nullptr;
		std::set<CKHook*> seen;
		for (int steps = 0; steps < 20; ++steps) {
			CGround* blockedBy = nullptr;
			float distance = wayFree(kenv, sector, start, way, range, blockedBy);
			const Target* hit = nullptr;
			for (auto& target : targets) {
				const float there = (target.place - start).len3();
				if (target.hook == source || (int)target.hook->x2Sector != sector || there >= distance) continue;
				if ((start + way * there - target.place).len3() > target.light->lightRadius) continue;
				distance = there;
				hit = &target;
			}
			lines.push_back({ start, hit ? hit->place : start + way * distance, sector, hit ? hit->hook : nullptr, hit ? nullptr : gateOf(kenv, sector, blockedBy), ray, source ? source : ray });
			CKHkArFixedMirror* mirror = hit ? hit->hook->dyncast<CKHkArFixedMirror>() : nullptr;
			// Light may come from any side. It leaves to the front, until a hero turns the mirror
			if (CKHkArTurningMirror* turning = hit ? hit->hook->dyncast<CKHkArTurningMirror>() : nullptr; turning && seen.insert(turning).second) {
				const Matrix out = turning->turnRay->node->getGlobalMatrix();
				start = placeOf(turning->lightExit.get());
				way = Vector3(out._21, out._22, out._23).normal();
				range = turning->turnRay->lightRange;
				source = turning;
				continue;
			}
			if (!mirror || !seen.insert(mirror).second) break;
			const Matrix glass = mirror->node->getGlobalMatrix();
			const Vector3 front = Vector3(glass._31, glass._32, glass._33).normal();
			const float cosine = -front.dot(way);
			if (std::acos(std::clamp(cosine, -1.0f, 1.0f)) * 57.29578f > mirror->mirrorAngle) break;	// from behind
			start = placeOf(mirror->lightExit.get());
			way = way + front * (2.0f * cosine);
			CKHook* aim = mirror->mirrorAim.get();
			if (aim && aim->node.bound && aim->node.get()) {
				Vector3 there = aim->node->getGlobalMatrix().getTranslationVector();
				for (auto& target : targets)
					if (target.hook == aim) there = target.place;
				way = (there - start).normal();
			}
			range = mirror->mirrorRays[0] ? mirror->mirrorRays[0]->lightRange : mirror->lightRange;
			source = mirror;
		}
	}
	return lines;
}

static void seconds(CKArLight* light, const char* text, const char* help)
{
	ImGui::SetNextItemWidth(90.0f);
	float shown = std::round(light->lightDelay * 1000.0f) / 1000.0f;
	if (ImGui::InputFloat(text, &shown, 0.0f, 0.0f, "%g") && std::isfinite(shown)) light->lightDelay = std::clamp(shown, 0.1f, 600.0f);
	ImGui::SetItemTooltip("%s", help);
}

void arthuritis::lightWindow(KEnvironment& kenv, CKHook* hook)
{
	ImGui::SeparatorText("Light");
	if (CKHkArLightRay* ray = hook->dyncast<CKHkArLightRay>()) {
		bool shines = ray->rayStart != 0;
		if (ImGui::Checkbox("Shines from the beginning", &shines)) ray->rayStart = shines ? 3 : 0;
		ImGui::SetItemTooltip("Off: it waits until a trigger switches it on.");
	}
	else if (CKHkArReceptacle* receptacle = hook->dyncast<CKHkArReceptacle>()) {
		seconds(receptacle, "seconds until it is on", "How long a ray has to shine on it.");
		bool stays = receptacle->lightFlags & STAYS_ON;
		if (ImGui::Checkbox("Stays on", &stays))
			receptacle->lightFlags = stays ? receptacle->lightFlags | STAYS_ON : receptacle->lightFlags & ~STAYS_ON;
		ImGui::SetItemTooltip("On: once it got light, it stays on.\nOff: it goes off when the ray is gone.");
	}
	else if (CKHkArFixedMirror* mirror = hook->dyncast<CKHkArFixedMirror>()) {
		seconds(mirror, "seconds until it sends light", "How long a ray has to shine on it.");
		CKHook* aim = mirror->mirrorAim.get();
		const char* real = "Wherever it reflects";
		if (ImGui::BeginCombo("sends light to", aim ? names().of(aim).c_str() : real)) {
			if (ImGui::Selectable(real, !aim)) mirror->mirrorAim = nullptr;
			ImGui::SetItemTooltip("Like a real mirror. Turn the mirror to aim: hold Ctrl and drag the ring.");
			for (int type : { 4, 5, 8 })
				for (CKObject* object : kenv.levelObjects.getClassType(2, type).objects) {
					CKHook* other = object->dyncast<CKHook>();
					if (!other || other == hook || other->x2Sector != hook->x2Sector) continue;
					ImGui::PushID(object);
					if (ImGui::Selectable(names().of(other).c_str(), other == aim)) mirror->mirrorAim = other;
					ImGui::PopID();
				}
			ImGui::EndCombo();
		}
		ImGui::SetItemTooltip("The game aims all its mirrors at a receptacle or at another mirror.\nThe ray still has to come from the front of this mirror.");
	}
	else if (CKHkArTurningMirror* mirror = hook->dyncast<CKHkArTurningMirror>()) {
		auto degrees = [](const char* text, float& value, float most, const char* help) {
			ImGui::SetNextItemWidth(90.0f);
			float shown = value;
			if (ImGui::InputFloat(text, &shown, 0.0f, 0.0f, "%g") && std::isfinite(shown)) value = std::clamp(shown, 0.0f, most);
			ImGui::SetItemTooltip("%s", help);
		};
		degrees("degrees left and right", mirror->turnSides, 360.0f, "How far a hero can turn it, from one end to the other. The game uses 40 to 140.");
		degrees("degrees up and down", mirror->turnUpDown, 170.0f, "How far a hero can tilt it, from one end to the other. The game uses 60 to 80.");
		degrees("degrees in a second", mirror->turnSpeed, 720.0f, "How fast it turns. The game uses 10 to 80.");
		ImGui::TextWrapped("It takes light 3.6 m above its foot, from any side. A ray that shines down on it from above is best. The light leaves to the front, 1.2 m above its foot.");
	}
	const auto lines = lightLines(kenv, hook);
	const bool reached = hook->isSubclassOf<CKHkArLightRay>() || std::any_of(lines.begin(), lines.end(), [&](auto& line) { return line.hits == hook; });
	ImGui::TextWrapped(reached ? "The yellow line in the 3D view shows the way of the light." : "No ray hits it yet. The yellow line in the 3D view shows the way of the light.");
	// Any gate in the way counts as closed
	std::set<CKHook*> gates, own;	// own: the rays whose light comes here. Without light, any gate can be the reason
	for (auto& line : lines)
		if (line.hits == hook || line.leaves == hook) own.insert(line.ray);
	ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.6f, 0.2f, 1.0f));
	for (auto& line : lines)
		if (line.gate && line.sector == (int)hook->x2Sector && (own.empty() || own.count(line.ray)) && gates.insert(line.gate).second)
			ImGui::TextWrapped("%s stops the light while it is closed.", names().of(line.gate).c_str());
	ImGui::PopStyleColor();
}
