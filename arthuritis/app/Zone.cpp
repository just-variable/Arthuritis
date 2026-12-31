#include "AddThings.h"

#include "KEnvironment.h"
#include "CoreClasses/CKLogic.h"

#include <imgui/imgui.h>

#include <algorithm>
#include <cmath>

void arthuritis::zoneWindow(KEnvironment& kenv, CKDetectorEvent* zone)
{
	ImGui::SeparatorText("Zone");
	const auto list = whoCanBeNoticed(kenv);
	const char* now = "something else";
	for (auto& [word, who] : list)
		if (who == zone->dbMovable.get()) now = word.c_str();
	ImGui::SetNextItemWidth(190.0f);
	if (ImGui::BeginCombo("is noticed", now)) {
		for (auto& [word, who] : list)
			if (ImGui::Selectable(word.c_str(), who == zone->dbMovable.get())) zone->dbMovable = who;
		ImGui::EndCombo();
	}
	auto metres = [](const char* text, float& value) {
		ImGui::SetNextItemWidth(90.0f);
		float shown = std::round(value * 100.0f) / 100.0f;
		if (!ImGui::InputFloat(text, &shown, 0.0f, 0.0f, "%g") || !std::isfinite(shown)) return false;
		value = std::clamp(shown, 0.1f, 500.0f);
		return true;
	};
	auto& shape = zone->dbGeometry->mgShape;
	if (auto* ball = std::get_if<BoundingSphere>(&shape))
		metres("metres from the middle to the edge", ball->radius);
	else if (auto* box = std::get_if<AABoundingBox>(&shape)) {
		const Vector3 middle = (box->highCorner + box->lowCorner) * 0.5f;
		Vector3 size = box->highCorner - box->lowCorner;
		bool changed = metres("metres along the red arrow", size.x);
		changed |= metres("metres high", size.y);
		changed |= metres("metres along the blue arrow", size.z);
		if (changed) {
			box->highCorner = middle + size * 0.5f;
			box->lowCorner = middle - size * 0.5f;
		}
	}
	ImGui::TextWrapped("Players cannot see it. Triggers can wait until somebody enters or leaves.");
}
