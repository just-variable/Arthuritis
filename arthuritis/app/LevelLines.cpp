#include "LevelLines.h"
#include "Names.h"
#include "ThingList.h"

#include "EditorInterface.h"
#include "KEnvironment.h"
#include "CoreClasses/CKHook.h"
#include "CoreClasses/CKLogic.h"
#include "CoreClasses/CKNode.h"
#include "../contracts/text_cut.h"

#include <imgui/imgui.h>
#include <imgui/imgui_internal.h>
#include <fmt/format.h>

#include <algorithm>
#include <cmath>
#include <set>
#include <unordered_map>

using namespace arthuritis;
using EditorUI::EditorInterface;

namespace {
	const int LONGEST_CHAIN = 4;	// plate > rule > scene > rule > door
	const size_t BUSY = 30;			// chains over things with more links would connect everything with everything
	const size_t MOST_LINES = 16;
	const float NEAREST = 0.1f;		// things closer to the camera, or behind it, cannot be drawn

	struct View {
		const Matrix& m;
		ImVec2 size;

		struct Point { float x, y, w; };
		Point transform(const Vector3& p) const
		{
			return { p.x * m._11 + p.y * m._21 + p.z * m._31 + m._41, p.x * m._12 + p.y * m._22 + p.z * m._32 + m._42, p.x * m._14 + p.y * m._24 + p.z * m._34 + m._44 };
		}
		ImVec2 screen(const Point& p) const { return { (p.x / p.w + 1.0f) * 0.5f * size.x, (1.0f - p.y / p.w) * 0.5f * size.y }; }
		bool contains(const ImVec2& p) const { return p.x >= 0.0f && p.y >= 0.0f && p.x < size.x && p.y < size.y; }

		// The visible part of a line. Returns false if there is none
		bool line(const Vector3& from, const Vector3& to, ImVec2& a, ImVec2& b) const
		{
			Point p = transform(from), q = transform(to);
			if (p.w < NEAREST && q.w < NEAREST)
				return false;
			auto cut = [](const Point& behind, const Point& front) {
				const float t = (NEAREST - behind.w) / (front.w - behind.w);
				return Point{ behind.x + (front.x - behind.x) * t, behind.y + (front.y - behind.y) * t, NEAREST };
			};
			if (p.w < NEAREST) p = cut(p, q);
			else if (q.w < NEAREST) q = cut(q, p);
			a = screen(p);
			b = screen(q);
			// Cut at the edges of the screen
			float start = 0.0f, end = 1.0f;
			const float dx = b.x - a.x, dy = b.y - a.y;
			for (auto [d, room] : { std::pair(-dx, a.x), std::pair(dx, size.x - a.x), std::pair(-dy, a.y), std::pair(dy, size.y - a.y) }) {
				if (d == 0.0f) {
					if (room < 0.0f) return false;
				}
				else if (d < 0.0f) start = std::max(start, room / d);
				else end = std::min(end, room / d);
			}
			if (start >= end)
				return false;
			const ImVec2 first = a;
			a = { first.x + dx * start, first.y + dy * start };
			b = { first.x + dx * end, first.y + dy * end };
			return true;
		}
	};

	bool isShown(EditorInterface& ui, CKObject* object)
	{
		if (CKHook* hook = object->dyncast<CKHook>(); hook && hook->node.bound && hook->node.get())
			return ui.isSectorShown(ui.sectorOfNode(hook->node.get()));
		return ui.isSectorShown(sectorOfThing(ui, object));
	}

	// The part of the 3D view that no window covers. Windows on another screen do not count
	struct Free {
		std::vector<ImRect> covered;
		ImRect area;	// the largest free strip

		Free(const ImVec2& size) : area(0.0f, 0.0f, size.x, size.y)
		{
			covered.push_back({ 0.0f, 0.0f, size.x, 105.0f });	// toolbar
			for (const char* name : { "Logic map", "Details", "Find", "What happens if...?" })
				if (ImGuiWindow* w = ImGui::FindWindowByName(name); w && w->WasActive && w->Viewport == ImGui::GetMainViewport())
					covered.push_back(w->Rect());
			for (ImRect& c : covered) {
				if (!c.Overlaps(area))
					continue;
				const ImRect whole = area;
				float best = 0.0f;
				for (const ImRect& strip : { ImRect(whole.Min.x, whole.Min.y, whole.Max.x, c.Min.y), ImRect(whole.Min.x, c.Max.y, whole.Max.x, whole.Max.y),
						ImRect(whole.Min.x, whole.Min.y, c.Min.x, whole.Max.y), ImRect(c.Max.x, whole.Min.y, whole.Max.x, whole.Max.y) })
					if (const float room = std::max(0.0f, strip.GetWidth()) * std::max(0.0f, strip.GetHeight()); room > best) {
						best = room;
						area = strip;
					}
			}
		}
		bool contains(const ImVec2& p) const { return std::none_of(covered.begin(), covered.end(), [&](auto& c) { return c.Contains(p); }); }
	};

	// The heroes move around, and most of the level is connected to them
	bool isHero(CKObject* object) { return object->getClassCategory() == 2 && object->getClassID() == 10; }
}

void LevelLines::prepare(const Logic& logic)
{
	// A click on scenery or on an unused zone adds a thing without a new list of links
	if (m_ready && m_links[0].size() == logic.things.size())
		return;
	for (auto& list : m_links)
		list.assign(logic.things.size(), {});
	for (int i = 0; i < (int)logic.links.size(); ++i) {
		const MapLink& link = logic.links[i];
		if (link.from == link.to)
			continue;
		m_links[0][link.to].push_back(i);
		m_links[1][link.from].push_back(i);
	}
	m_ready = true;
}

std::vector<LevelLines::End> LevelLines::findEnds(const Logic& logic, int thing)
{
	prepare(logic);
	std::vector<End> ends;
	std::unordered_map<int, size_t> endOf;
	for (int side : { 0, 1 }) {
		std::unordered_map<int, int> steps = { { thing, 0 } };
		std::vector<int> queue = { thing };
		for (size_t q = 0; q < queue.size(); ++q) {
			const int current = queue[q], next = steps[current] + 1;
			for (int l : m_links[side][current]) {
				const MapLink& link = logic.links[l];
				const int other = side ? link.to : link.from;
				if (other == thing)
					continue;
				CKObject* object = logic.things[other].object;
				Vector3 place;
				if (placeOfThing(object, place)) {
					if (isHero(object))
						continue;
					auto [it, isNew] = endOf.insert({ other, ends.size() });
					if (isNew) ends.push_back({ other, next });
					End& end = ends[it->second];
					end.steps = std::min(end.steps, next);
					(side ? end.effect : end.cause) = true;
					if (!link.text.empty() && std::find(end.texts.begin(), end.texts.end(), link.text) == end.texts.end())
						end.texts.push_back(link.text);
				}
				else if (next < LONGEST_CHAIN && m_links[0][other].size() + m_links[1][other].size() <= BUSY && steps.insert({ other, next }).second)
					queue.push_back(other);
			}
		}
	}
	std::stable_sort(ends.begin(), ends.end(), [](auto& a, auto& b) { return a.steps < b.steps; });
	return ends;
}

void LevelLines::draw(EditorInterface& ui, const Logic& logic, CKObject* selected, const std::vector<CKObject*>& pointed)
{
	drawnLines = drawnMarks = hiddenEnds = 0;
	drawnThings.clear();
	const View view{ ui.camera.sceneMatrix, ImGui::GetMainViewport()->Size };
	ImDrawList* draw = ImGui::GetBackgroundDrawList(ImGui::GetMainViewport());

	// Texts move down until they do not cover each other
	std::vector<std::pair<ImVec2, ImVec2>> used;
	auto label = [&](const ImVec2& below, const std::string& name, const std::string& text, uint32_t color) {
		const ImVec2 n = ImGui::CalcTextSize(name.c_str()), t = text.empty() ? ImVec2() : ImGui::CalcTextSize(text.c_str());
		const ImVec2 size = { std::max(n.x, t.x) + 10.0f, n.y + t.y + 4.0f };
		ImVec2 at = { std::floor(below.x - size.x / 2.0f), std::floor(below.y + 14.0f) };
		for (int tries = 0; tries < 20; ++tries) {
			auto other = std::find_if(used.begin(), used.end(), [&](auto& u) { return at.x < u.second.x && u.first.x < at.x + size.x && at.y < u.second.y && u.first.y < at.y + size.y; });
			if (other == used.end()) break;
			at.y = other->second.y + 2.0f;
		}
		used.push_back({ at, { at.x + size.x, at.y + size.y } });
		draw->AddRectFilled(at, used.back().second, 0xB0000000, 4.0f);
		draw->AddText({ at.x + 5.0f, at.y + 2.0f }, 0xFFFFFFFF, name.c_str());
		if (!text.empty())
			draw->AddText({ at.x + 5.0f, at.y + 2.0f + n.y }, color, text.c_str());
	};
	auto nameOf = [&](int thing) { return cutText(logic.things[thing].name(names().useFrench), 30); };
	auto dot = [&](const Vector3& place, uint32_t color) {
		const View::Point p = view.transform(place);
		if (p.w < NEAREST) return;
		if (const ImVec2 s = view.screen(p); view.contains(s)) {
			draw->AddCircleFilled(s, 6.0f, 0xC0000000);
			draw->AddCircleFilled(s, 4.0f, color);
		}
	};
	auto line = [&](const Vector3& from, const Vector3& to, uint32_t color, bool forward, bool backward) {
		ImVec2 a, b;
		if (!view.line(from, to, a, b))
			return;
		draw->AddLine(a, b, 0x90000000, 4.5f);
		draw->AddLine(a, b, color, 2.0f);
		++drawnLines;
		const float length = std::hypot(b.x - a.x, b.y - a.y);
		if (length < 30.0f)
			return;
		const ImVec2 d = { (b.x - a.x) / length, (b.y - a.y) / length };
		auto arrow = [&](float where, float sign) {
			const ImVec2 tip = { a.x + d.x * (length * where + sign * 8.0f), a.y + d.y * (length * where + sign * 8.0f) };
			const ImVec2 back = { tip.x - d.x * sign * 16.0f, tip.y - d.y * sign * 16.0f };
			const ImVec2 left = { back.x - d.y * 7.0f, back.y + d.x * 7.0f }, right = { back.x + d.y * 7.0f, back.y - d.x * 7.0f };
			draw->AddTriangleFilled(tip, left, right, color);
			draw->AddTriangle(tip, left, right, 0xC0000000);
		};
		if (forward) arrow(backward ? 0.65f : 0.5f, 1.0f);
		if (backward) arrow(forward ? 0.35f : 0.5f, -1.0f);
	};

	// The name of the selected thing comes first, so it stays below it
	const int index = logic.find(selected);
	Vector3 here;
	const bool hasPlace = index != -1 && placeOfThing(selected, here) && isShown(ui, selected);

	struct Text { int thing; ImVec2 below; std::string name, text; uint32_t color; };
	std::vector<Text> texts;
	int hidden = 0, more = 0;
	std::set<std::pair<int, int>> connected;	// the selected thing and the one below the mouse can share lines
	auto isNewLine = [&](int a, int b) { return connected.insert(std::minmax(a, b)).second; };
	auto connect = [&](int thing, bool isSelected) {
		Vector3 start;
		CKObject* object = logic.things[thing].object;
		const bool placed = placeOfThing(object, start);
		if (placed && !isShown(ui, object))
			return;
		std::vector<std::pair<End, Vector3>> ends;
		for (End& end : findEnds(logic, thing)) {
			Vector3 place;
			placeOfThing(logic.things[end.thing].object, place);
			if (!isShown(ui, logic.things[end.thing].object)) { if (isSelected) ++hidden; }
			else if (ends.size() < MOST_LINES) ends.push_back({ std::move(end), place });
			else if (isSelected) ++more;
		}
		auto colorOf = [&](const End& end) { return kindColor(logic.things[end.thing].kind); };
		if (placed)
			for (auto& [end, place] : ends) {
				if (isNewLine(thing, end.thing))
					line(start, place, colorOf(end), end.effect, end.cause);
			}
		else {
			// A rule or cutscene has no place: lines go from what starts it to what it changes
			for (auto& [from, a] : ends)
				for (auto& [to, b] : ends)
					if (from.cause && to.effect && from.thing != to.thing && drawnLines < (int)MOST_LINES && isNewLine(from.thing, to.thing))
						line(a, b, colorOf(to), true, false);
		}
		for (auto& [end, place] : ends) {
			dot(place, colorOf(end));
			drawnThings.push_back(end.thing);
			const View::Point p = view.transform(place);
			if (p.w < NEAREST || hasPlace && end.thing == index || std::any_of(texts.begin(), texts.end(), [&](auto& t) { return t.thing == end.thing; })) continue;
			if (const ImVec2 s = view.screen(p); view.contains(s)) {
				std::string text;
				for (size_t i = 0; i < end.texts.size() && i < 3; ++i)
					text += (i ? ", " : "") + end.texts[i];
				if (end.texts.size() > 3) text += ", ...";
				texts.push_back({ end.thing, s, nameOf(end.thing), cutText(text, 50), colorOf(end) });
			}
		}
	};
	if (show && index != -1)
		connect(index, true);
	hiddenEnds = hidden;

	// What the mouse points at in the map
	std::vector<int> marked;
	for (CKObject* object : pointed) {
		const int thing = logic.find(object);
		if (thing == -1) continue;
		if (Vector3 place; placeOfThing(object, place)) marked.push_back(thing);
		else if (thing != index || !show) {
			const size_t before = drawnThings.size();
			connect(thing, false);
			marked.insert(marked.end(), drawnThings.begin() + before, drawnThings.end());
		}
		else marked.insert(marked.end(), drawnThings.begin(), drawnThings.end());
	}

	if (hasPlace)
		if (const View::Point p = view.transform(here); p.w >= NEAREST)
			if (const ImVec2 s = view.screen(p); view.contains(s)) {
				std::string note;
				if (more) note = fmt::format("{} more connections", more);
				if (hidden) note += fmt::format("{}{} in hidden sectors", note.empty() ? "" : ", ", hidden);
				label(s, nameOf(index), note, 0xFFB0B0B0);
			}

	std::sort(marked.begin(), marked.end());
	marked.erase(std::unique(marked.begin(), marked.end()), marked.end());
	const Free free(view.size);
	for (int thing : marked) {
		CKObject* object = logic.things[thing].object;
		Vector3 place;
		placeOfThing(object, place);
		const uint32_t color = kindColor(logic.things[thing].kind);
		const View::Point p = view.transform(place);
		ImVec2 s = p.w >= NEAREST ? view.screen(p) : ImVec2(-1.0f, -1.0f);
		const bool sectorShown = isShown(ui, object);
		const std::string where = sectorShown ? "" : "its sector is hidden";
		++drawnMarks;
		if (view.contains(s) && free.contains(s)) {
			const float radius = std::clamp(view.size.y / std::max(p.w, 1.0f), 16.0f, 70.0f);
			draw->AddCircleFilled(s, radius, (color & 0x00FFFFFF) | 0x50000000);
			draw->AddCircle(s, radius, 0xC0000000, 0, 6.0f);
			draw->AddCircle(s, radius, 0xFFFFFFFF, 0, 3.0f);
			if (std::none_of(texts.begin(), texts.end(), [&](auto& t) { return t.thing == thing; }) && thing != index)
				label({ s.x, s.y + radius - 10.0f }, nameOf(thing), where, 0xFFB0B0B0);
			continue;
		}
		// Not in the picture, or behind a window: an arrow at the edge of the free part says where it is
		const ImVec2 middle = free.area.GetCenter();
		ImVec2 d = p.w >= NEAREST ? ImVec2(s.x - middle.x, s.y - middle.y) : ImVec2(p.x < 0.0f ? -1.0f : 1.0f, 0.0f);	// behind the camera: turn left or right
		const float length = std::hypot(d.x, d.y);
		d = length < 0.001f ? ImVec2(0.0f, 1.0f) : ImVec2(d.x / length, d.y / length);
		const float toEdge = std::min(std::max(free.area.GetWidth() * 0.5f - 90.0f, 0.0f) / std::max(std::abs(d.x), 0.001f), std::max(free.area.GetHeight() * 0.5f - 55.0f, 0.0f) / std::max(std::abs(d.y), 0.001f));
		s = { middle.x + d.x * toEdge, middle.y + d.y * toEdge };
		draw->AddTriangleFilled({ s.x + d.x * 16.0f, s.y + d.y * 16.0f }, { s.x - d.y * 10.0f, s.y + d.x * 10.0f }, { s.x + d.y * 10.0f, s.y - d.x * 10.0f }, 0xFFFFFFFF);
		label(s, nameOf(thing), where, 0xFFB0B0B0);
	}
	for (auto& t : texts)
		label(t.below, t.name, t.text, t.color);
}
