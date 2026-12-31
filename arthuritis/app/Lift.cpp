#include "Lift.h"

#include "CoreClasses/CKHook.h"
#include "CoreClasses/CKNode.h"
#include "GameClasses/CKGameX2.h"

#include <fmt/format.h>
#include <imgui/imgui.h>

#include <algorithm>
#include <cmath>

using GameX2::CKHkPlatform;

namespace {
	// Bits of the first number of the hook
	const uint32_t ALWAYS = 0x80004, TILTS = 0x60;
	const uint32_t BACK_AND_FORTH = 2;	// 0: waits for a command
	uint32_t modes(uint32_t mode) { return mode << 10 | mode << 14 | mode << 22; }	// at the start, when the game puts it back, now

	// Places in ckhpUnk3 and ckhpUnk4
	enum { SPEED = 0, PAUSE = 1, FASTER = 2, START = 3, LENGTH = 11, SLOWER = 14, SPEED_BACK = 15, START_AGAIN = 16 };
	enum { OFFSET = 0, TRAVEL = 6 };

	// The way it faces, flat on the floor and one metre long, also for slanted platforms
	void facing(const CKHkPlatform* lift, float& x, float& z)
	{
		const Matrix place = lift->node->getGlobalMatrix();
		x = place._31; z = place._33;
		if (std::hypot(x, z) < 0.1f) { x = -place._13; z = place._11; }
		const float length = std::hypot(x, z);
		if (length < 1e-4f) { x = 0.0f; z = 1.0f; }
		else { x /= length; z /= length; }
	}
}

arthuritis::LiftSettings arthuritis::liftSettings(const CKHkPlatform* lift)
{
	LiftSettings settings;
	float x, z;
	facing(lift, x, z);
	const Vector3 way(lift->ckhpUnk4[TRAVEL], lift->ckhpUnk4[TRAVEL + 1], lift->ckhpUnk4[TRAVEL + 2]);
	settings.up = way.y;
	settings.forward = way.x * x + way.z * z;
	settings.side = way.x * z - way.z * x;
	settings.speed = lift->ckhpUnk3[SPEED];
	settings.back = lift->ckhpUnk3[SPEED_BACK];
	settings.pause = lift->ckhpUnk3[PAUSE];
	settings.byItself = (lift->x2UnkA >> 10 & 7) == BACK_AND_FORTH;
	return settings;
}

void arthuritis::setLift(CKHkPlatform* lift, const LiftSettings& settings)
{
	float x, z;
	facing(lift, x, z);
	const Vector3 way(settings.forward * x + settings.side * z, settings.up, settings.forward * z - settings.side * x);
	const float length = way.len3();
	lift->ckhpUnk4[TRAVEL] = way.x;
	lift->ckhpUnk4[TRAVEL + 1] = way.y;
	lift->ckhpUnk4[TRAVEL + 2] = way.z;
	lift->ckhpUnk3[LENGTH] = length;
	lift->ckhpUnk3[SPEED] = settings.speed;
	lift->ckhpUnk3[SPEED_BACK] = settings.back;
	lift->ckhpUnk3[PAUSE] = settings.pause;
	lift->ckhpUnk3[FASTER] = lift->ckhpUnk3[SLOWER] = std::min(0.5f, length * 0.25f);
	// Without a way there is nothing to do, it would report its arrival again and again
	lift->x2UnkA = (lift->x2UnkA & ~modes(7)) | modes(settings.byItself && length > 0.01f ? BACK_AND_FORTH : 0);
}

bool arthuritis::tilts(const CKHkPlatform* lift) { return (lift->x2UnkA & TILTS) != 0; }

std::string arthuritis::liftSize(const CKHkPlatform* lift)
{
	AABoundingBox box;
	for (auto& ground : lift->ckhpGrounds)
		if (ground.bound && ground.get()) box.merge(ground->aabb);
	const Vector3 size = box.highCorner - box.lowCorner;
	return fmt::format("{:.0f} x {:.0f} m", std::max(1.0f, size.x), std::max(1.0f, size.z));
}

void arthuritis::newLift(CKHkPlatform* lift)
{
	lift->ckhpSpline = nullptr;
	lift->x2UnkA = ALWAYS;	// also without tilting
	for (int i = OFFSET; i < OFFSET + 3; ++i) lift->ckhpUnk4[i] = 0.0f;
	lift->ckhpUnk3[START] = lift->ckhpUnk3[START_AGAIN] = 0.0f;
	LiftSettings settings;
	settings.up = 4.0f;
	setLift(lift, settings);
}

void arthuritis::liftWindow(CKHkPlatform* lift)
{
	LiftSettings settings = liftSettings(lift);
	ImGui::SeparatorText("Movement");
	bool changed = false;
	auto number = [&](const char* text, float& value, float low, float high, const char* help) {
		ImGui::SetNextItemWidth(90.0f);
		float shown = std::round(value * 1000.0f) / 1000.0f;
		if (ImGui::InputFloat(text, &shown, 0.0f, 0.0f, "%g") && std::isfinite(shown)) {
			value = std::clamp(shown, low, high);
			changed = true;
		}
		ImGui::SetItemTooltip("%s", help);
	};
	number("metres up", settings.up, -200.0f, 200.0f, "How far it goes up from the place where it stands.\nA number below 0 goes down.");
	number("metres forward", settings.forward, -200.0f, 200.0f, "Along the way it faces. To turn it: hold Ctrl and drag the ring.\nA number below 0 goes backward.");
	number("metres sideways", settings.side, -200.0f, 200.0f, "A number below 0 goes to the other side.");
	number("metres per second", settings.speed, 0.05f, 30.0f, "How fast it goes. The lifts of the game have 1 to 10.");
	if (changed) settings.back = settings.speed;
	number("seconds of pause", settings.pause, 0.0f, 600.0f, "How long it waits at both ends, when it moves by itself.");
	changed |= ImGui::Checkbox("Moves by itself", &settings.byItself);
	ImGui::SetItemTooltip("On: it goes back and forth all the time.\nOff: it waits until a trigger moves it.");
	bool tilting = tilts(lift);
	if (ImGui::Checkbox("Tilts under a hero", &tilting))
		lift->x2UnkA = tilting ? lift->x2UnkA | TILTS : lift->x2UnkA & ~TILTS;
	ImGui::SetItemTooltip("On: it leans to the side where a hero stands.\nOff: it stays level, better for a lift.");
	if (!settings.byItself)
		ImGui::TextWrapped("It waits for a trigger. The commands are \"move platform to the end of its path\" and \"move platform back to the start\".");
	if (changed) setLift(lift, settings);
}
