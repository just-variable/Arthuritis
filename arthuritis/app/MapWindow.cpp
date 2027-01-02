#include "MapWindow.h"
#include "AddThings.h"
#include "GameGrounds.h"
#include "Fences.h"
#include "Terrain.h"
#include "WalkingMap.h"
#include "Lift.h"
#include "Light.h"
#include "Breakable.h"
#include "Fight.h"
#include "Character.h"
#include "AddWindow.h"
#include "GameClasses/CKGameOG.h"
#include "Names.h"
#include "Describe.h"
#include "RuleEditor.h"
#include "ThingList.h"

#include "EditorInterface.h"
#include "KEnvironment.h"
#include "CoreClasses/CKGroup.h"
#include "CoreClasses/CKHook.h"
#include "CoreClasses/CKLogic.h"
#include "CoreClasses/CKNode.h"
#include "window.h"
#include <SDL2/SDL.h>
#include "../contracts/search.h"
#include "../contracts/text_cut.h"

#include <imgui/imgui.h>
#include <imgui/imgui_internal.h>
#include <fmt/format.h>

#include <algorithm>
#include <cmath>
#include <map>

using namespace arthuritis;
using EditorUI::EditorInterface;

namespace {
	const float BOX_HEIGHT = 44.0f, GAP_Y = 34.0f;
	const int LINE_CHARS = 20;			// of the text on a line
	const size_t PILE_FROM = 4;			// this many similar things become one box
	const size_t MOST_NEW = 6;			// a + adds at most this many boxes, the last one can be "12 more"
	const int LONGEST_CHAIN = 4;		// plate > rule > scene > rule > door
	const float PIN_WIDTH = 14.0f;
	const size_t SHORT_LIST = 5;		// Details shows this many rules for one command, the rest after a click
	const int BUSY = 30;				// things with more links are not worth showing first

	std::string lowerFirstLetter(std::string s)
	{
		if (!s.empty()) s[0] = (char)std::tolower((unsigned char)s[0]);
		return s;
	}

	uint32_t idOf(const CKObject* object) { return (uint32_t)(uintptr_t)object; }

	uint32_t faded(uint32_t color, float alpha)
	{
		return (color & 0x00FFFFFF) | ((uint32_t)(alpha * 255.0f) << 24);
	}

	float distanceToSegment(ImVec2 p, ImVec2 a, ImVec2 b)
	{
		const float dx = b.x - a.x, dy = b.y - a.y, length = dx * dx + dy * dy;
		const float t = length > 0.0f ? std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / length, 0.0f, 1.0f) : 0.0f;
		return std::hypot(a.x + t * dx - p.x, a.y + t * dy - p.y);
	}

	ImVec2 curve(ImVec2 a, ImVec2 b, ImVec2 c, ImVec2 d, float t)
	{
		const float u = 1.0f - t, w0 = u * u * u, w1 = 3 * u * u * t, w2 = 3 * u * t * t, w3 = t * t * t;
		return { w0 * a.x + w1 * b.x + w2 * c.x + w3 * d.x, w0 * a.y + w1 * b.y + w2 * c.y + w3 * d.y };
	}
}

void MapWindow::setPinned(CKObject* object, bool pinned)
{
	if (pinned == isPinned(object))
		return;
	if (pinned) m_pinned.push_back(object);
	else std::erase(m_pinned, object);
	m_anchor = object;
	clickedLine = -1;
	m_dirty = true;
}

CKObject* MapWindow::selected() const
{
	CKObject* object = (CKObject*)(uintptr_t)m_history.current();
	return !m_nothing && logic.find(object) != -1 ? object : nullptr;
}

int MapWindow::boxOf(const CKObject* object) const
{
	auto it = m_shown.find(object);
	return it != m_shown.end() ? it->second : -1;
}

void MapWindow::visit(CKObject* object)
{
	m_nothing = false;
	m_history.visit(idOf(object));
	// Going back to an earlier place shortens the way
	if (auto it = std::find(m_trail.begin(), m_trail.end(), object); it != m_trail.end())
		m_trail.erase(it + 1, m_trail.end());
	else
		m_trail.push_back(object);
	if (m_trail.size() > 8)
		m_trail.erase(m_trail.begin());
}

void MapWindow::startMap(CKObject* object)
{
	visit(object);
	m_root = object;
	m_steps.clear();
	m_opened.clear();
	m_anchor = object;
	clickedLine = -1;
	m_dirty = m_center = m_chooseSteps = true;
}

// Without changing the history
void MapWindow::show(CKObject* object)
{
	clickedLine = -1;
	if (boxOf(object) != -1) {
		m_anchor = object;
		m_reveal = true;
		return;
	}
	m_root = object;
	m_steps.clear();
	m_opened.clear();
	m_anchor = object;
	m_dirty = m_center = m_chooseSteps = true;
}

void MapWindow::select(CKObject* object)
{
	CKObject* before = selected();
	if (boxOf(object) == -1 && before && boxOf(before) != -1) {
		// A neighbour of the selected thing joins the map
		const int from = logic.find(before), to = logic.find(object);
		for (auto& l : logic.links)
			if (l.from == from && l.to == to || l.from == to && l.to == from) {
				m_steps.push_back({ before, l.from == from ? EFFECTS : CAUSES, object });
				visit(object);
				clickedLine = -1;
				m_anchor = before;
				m_dirty = m_reveal = true;
				return;
			}
	}
	visit(object);
	show(object);
}

void MapWindow::selectAny(EditorInterface& ui, CKObject* object)
{
	const int index = logic.include(ui, object);
	if (index != -1 && logic.things[index].object != selected())
		select(logic.things[index].object);
}

void MapWindow::flyTo(EditorInterface& ui, CKObject* object)
{
	Vector3 place;
	if (!placeOfThing(object, place))
		return;
	CKHook* hook = object->dyncast<CKHook>();
	if (hook)
		ui.flyToNode(hook->node.get());
	else {
		ui.camera.position = place - ui.camera.direction * 8.0f;
		if (const int sector = sectorOfThing(ui, object); sector > 0 && sector < (int)ui.shownSectors.size() && !ui.isSectorShown(sector))
			ui.showOnlySector(sector);
	}
	ui.selectEverywhere(selected());	// its sector may have been hidden before
}

void MapWindow::toggle(int index, Side side)
{
	const Box& box = boxes[index];
	const CKObject* object = logic.things[box.things[0]].object;
	if (box.hidden[side] > 0) {
		// Showing everything replaces showing single neighbours
		m_steps.push_back({ object, side, nullptr });
		m_reveal = true;
	}
	else
		std::erase_if(m_steps, [&](const Step& step) { return step.object == object && step.side == side; });
	m_anchor = object;
	clickedLine = -1;
	m_dirty = true;
}

std::string MapWindow::shortName(int thing, int maxChars) const
{
	return cutText(logic.things[thing].name(names().useFrench), maxChars);
}

void MapWindow::goBack()
{
	if (!canGoBack()) return;
	if (m_nothing) m_nothing = false;	// first the thing that was selected before
	else m_history.back();
	if (selected()) show(selected());
}

void MapWindow::goForward()
{
	if (!canGoForward()) return;
	m_nothing = false;
	m_history.forward();
	if (selected()) show(selected());
}

std::vector<CKObject*> MapWindow::recent(int count) const
{
	std::vector<CKObject*> list;
	for (uint32_t id : m_history.recent(count))
		if (CKObject* object = (CKObject*)(uintptr_t)id; logic.find(object) != -1)
			list.push_back(object);
	return list;
}

// One selection for all: what the user clicks in another window or in the 3D view is selected here, and the other way round
void MapWindow::followOtherWindows(EditorInterface& ui)
{
	if (CKObject* object = ui.picked) {
		ui.picked = nullptr;
		if (CKSceneNode* node = object->dyncast<CKSceneNode>()) {
			object = ui.hookOfNode(node);
			if (CKSceneNode* whole = ui.selNode.get(); !object && whole && whole->isSubclassOf<CNode>()) logic.include(ui, object = whole);	// scenery
		}
		if (object && (object->isSubclassOf<CKDetectorBase>() || object->isSubclassOf<CKGroup>()))
			logic.include(ui, object);	// also those that nothing uses
		if (object && object != selected() && logic.find(object) != -1)
			select(object);
		else if (!object)
			deselect();
	}
	else if (ui.pickedNothing)
		deselect();
	ui.pickedNothing = false;
	if (selected() != m_everywhere) {
		m_everywhere = selected();
		ui.selectEverywhere(m_everywhere);
	}
}

void MapWindow::keys(EditorInterface& ui)
{
	const ImGuiIO& io = ImGui::GetIO();
	const bool look = ui.g_window->isMouseLook();	// then the windows get no mouse
	bool back = look ? ui.g_window->getMousePressed(SDL_BUTTON_X1) : ImGui::IsMouseClicked(3);
	bool forward = look ? ui.g_window->getMousePressed(SDL_BUTTON_X2) : ImGui::IsMouseClicked(4);
	if (io.KeyAlt && !io.WantTextInput) {
		back |= ImGui::IsKeyPressed(ImGuiKey_LeftArrow, false);
		forward |= ImGui::IsKeyPressed(ImGuiKey_RightArrow, false);
	}
	if (back) goBack();
	else if (forward) goForward();
}

static bool starButton(const char* id, bool on)
{
	const float size = ImGui::GetFrameHeight();
	const bool clicked = ImGui::InvisibleButton(id, { size, size });
	const ImVec2 a = ImGui::GetItemRectMin(), middle = { a.x + size / 2.0f, a.y + size / 2.0f + 1.0f };
	ImVec2 points[10];
	for (int i = 0; i < 10; ++i) {
		const float angle = i * 3.14159265f / 5.0f, radius = size * (i % 2 ? 0.18f : 0.44f);
		points[i] = { middle.x + std::sin(angle) * radius, middle.y - std::cos(angle) * radius };
	}
	ImDrawList* draw = ImGui::GetWindowDrawList();
	const uint32_t color = on ? 0xFF30C8FF : ImGui::IsItemHovered() ? 0xFFFFFFFF : 0xFF909090;
	if (on) draw->AddConcavePolyFilled(points, 10, color);
	else draw->AddPolyline(points, 10, color, ImDrawFlags_Closed, 1.2f);
	return clicked;
}

CKObject* MapWindow::selectionLists()
{
	CKObject* clicked = nullptr;
	auto list = [&](const char* title, const std::vector<CKObject*>& objects, const char* empty) {
		ImGui::SeparatorText(title);
		if (objects.empty())
			ImGui::TextDisabled("%s", empty);
		for (CKObject* object : objects) {
			const int thing = logic.find(object);
			if (thing == -1)
				continue;
			ImGui::PushID(title);
			ImGui::PushID(object);
			ImGui::PushStyleColor(ImGuiCol_Text, kindColor(logic.things[thing].kind));
			if (ImGui::Selectable(shortName(thing).c_str(), object == selected(), 0, { 240.0f, 0.0f }))
				clicked = object;
			ImGui::PopStyleColor();
			ImGui::SameLine();
			ImGui::TextDisabled("%s", cutText(logic.things[thing].type, 20).c_str());
			ImGui::PopID();
			ImGui::PopID();
		}
	};
	list("Favourites", names().favourites(), "None yet. Click the star next to a thing.");
	list("Recent", recent(12), "Nothing yet.");
	return clicked;
}

void MapWindow::selectionBar()
{
	ImGui::BeginDisabled(!canGoBack());
	if (ImGui::ArrowButton("back", ImGuiDir_Left)) goBack();
	ImGui::EndDisabled();
	ImGui::SetItemTooltip("Back to the thing before (Alt + Left, or the side button of the mouse)");
	ImGui::SameLine();
	ImGui::BeginDisabled(!canGoForward());
	if (ImGui::ArrowButton("forward", ImGuiDir_Right)) goForward();
	ImGui::EndDisabled();
	ImGui::SetItemTooltip("Forward again (Alt + Right, or the other side button)");
	ImGui::SameLine();
	if (ImGui::Button("Recent and favourites"))
		ImGui::OpenPopup("lists");
	if (ImGui::BeginPopup("lists")) {
		if (CKObject* object = selectionLists()) {
			select(object);
			ImGui::CloseCurrentPopup();
		}
		ImGui::EndPopup();
	}
	if (CKObject* object = selected(); object && !names().original(object).empty()) {
		ImGui::SameLine();
		const bool on = names().isFavourite(object);
		if (starButton("favourite", on))
			names().setFavourite(object, !on);
		ImGui::SetItemTooltip(on ? "Is a favourite. Click to remove it." : "Add to the favourites");
	}
}

// Repeats all steps, and finds a place for every box
void MapWindow::build()
{
	boxes.clear();
	lines.clear();
	const int root = logic.find(m_root);
	if (root == -1)
		return;

	std::vector<std::vector<const MapLink*>> neighbours[2];
	neighbours[CAUSES].resize(logic.things.size());
	neighbours[EFFECTS].resize(logic.things.size());
	for (auto& l : logic.links)
		if (l.from != l.to) {
			neighbours[CAUSES][l.to].push_back(&l);
			neighbours[EFFECTS][l.from].push_back(&l);
		}
	std::vector<int> where(logic.things.size(), -1);

	auto addBox = [&](std::vector<int> things, bool mixed, int column, int parent) {
		Box box;
		const Thing& first = logic.things[things[0]];
		box.color = mixed ? 0xFF909090 : kindColor(first.kind);
		if (things.size() == 1) {
			box.title = shortName(things[0], 26);
			box.subtitle = first.type;
		}
		else {
			box.title = mixed ? fmt::format("{} more", things.size()) : fmt::format("{} x {}", things.size(), first.type);
			box.subtitle = "click to show them";
		}
		box.width = std::max({ 100.0f, ImGui::CalcTextSize(box.title.c_str()).x, ImGui::CalcTextSize(box.subtitle.c_str()).x }) + 26.0f + PIN_WIDTH;
		box.height = BOX_HEIGHT;
		box.column = column;
		box.parent = parent;
		for (int thing : things)
			where[thing] = (int)boxes.size();
		box.things = std::move(things);
		boxes.push_back(std::move(box));
	};
	addBox({ root }, false, 0, -1);

	// Puts the boxes from `first` on next to each other at the height of their parent. The others of the column make room, but keep their order
	auto place = [&](int first) {
		const int count = (int)boxes.size() - first, column = boxes[first].column;
		const float distance = BOX_HEIGHT + GAP_Y, center = boxes[boxes[first].parent].y;
		float top = center - (count - 1) * distance / 2.0f, bottom = center + (count - 1) * distance / 2.0f;
		for (int i = 0; i < count; ++i)
			boxes[first + i].y = top + i * distance;
		std::vector<int> above, below;
		for (int i = 0; i < first; ++i)
			if (boxes[i].column == column)
				(boxes[i].y < center ? above : below).push_back(i);
		std::sort(above.begin(), above.end(), [&](int a, int b) { return boxes[a].y > boxes[b].y; });
		std::sort(below.begin(), below.end(), [&](int a, int b) { return boxes[a].y < boxes[b].y; });
		for (int i : above) top = boxes[i].y = std::min(boxes[i].y, top - distance);
		for (int i : below) bottom = boxes[i].y = std::max(boxes[i].y, bottom + distance);
	};

	// Returns false if its box is not in the map (yet)
	auto takeStep = [&](const Step& step) -> bool {
		const int source = logic.find(step.object), only = step.only ? logic.find(step.only) : -1;
		if (source == -1 || where[source] == -1 || boxes[where[source]].things.size() > 1)
			return false;
		if (step.only && only == -1)
			return true;
		const int parent = where[source];
		std::vector<std::pair<int, std::string>> found;		// new things, and what the first link to them says
		for (auto* l : neighbours[step.side][source]) {
			const int other = step.side == EFFECTS ? l->to : l->from;
			if (where[other] == -1 && (only == -1 || only == other)
				&& std::none_of(found.begin(), found.end(), [&](auto& f) { return f.first == other; }))
				found.push_back({ other, l->text });
		}
		if (found.empty())
			return true;

		// Many similar things become a pile, and a long rest becomes one box
		struct Pile { std::vector<int> things; bool mixed = false; };
		std::vector<Pile> piles;
		std::vector<bool> used(found.size(), false);
		auto isPinnedThing = [&](int thing) { return isPinned(logic.things[thing].object); };	// always has its own box
		auto isOpened = [&](int thing) { return m_opened.contains(logic.things[thing].object); };
		for (size_t i = 0; i < found.size(); ++i) {
			if (used[i])
				continue;
			std::vector<size_t> same;
			bool opened = false;
			for (size_t k = i; k < found.size(); ++k)
				if (!used[k] && !isPinnedThing(found[k].first) && found[k].second == found[i].second && logic.things[found[k].first].type == logic.things[found[i].first].type) {
					same.push_back(k);
					opened |= isOpened(found[k].first);
				}
			if (same.size() < PILE_FROM || opened)
				same = { i };
			Pile pile;
			for (size_t k : same) {
				used[k] = true;
				pile.things.push_back(found[k].first);
			}
			piles.push_back(std::move(pile));
		}
		if (piles.size() > MOST_NEW) {
			std::stable_partition(piles.begin() + (MOST_NEW - 1), piles.end(), [&](const Pile& pile) { return isPinnedThing(pile.things[0]); });
			size_t keep = MOST_NEW - 1;
			while (keep < piles.size() && isPinnedThing(piles[keep].things[0])) ++keep;
			Pile rest{ {}, true };
			bool opened = keep + 1 >= piles.size();		// nothing to put together
			for (size_t i = keep; i < piles.size(); ++i)
				for (int thing : piles[i].things) {
					rest.things.push_back(thing);
					opened |= isOpened(thing);
				}
			if (!opened) {
				piles.resize(keep);
				piles.push_back(std::move(rest));
			}
		}

		const int first = (int)boxes.size(), column = boxes[parent].column + (step.side == EFFECTS ? 1 : -1);
		for (auto& pile : piles)
			addBox(std::move(pile.things), pile.mixed, column, parent);
		boxes[parent].open[step.side] = true;
		place(first);
		return true;
	};
	std::vector<const Step*> later;
	auto takeLaterSteps = [&] {
		for (bool progress = true; progress;) {
			progress = false;
			for (size_t i = 0; i < later.size(); ++i)
				if (takeStep(*later[i])) {
					later.erase(later.begin() + i--);
					progress = true;
				}
		}
	};
	for (auto& step : m_steps)
		if (!takeStep(step))
			later.push_back(&step);

	// Pinned things stay in every map. If a short chain leads from one of them to the map, or back, it is shown.
	// Chains over the heroes and other things that nearly everything uses would explain nothing
	for (CKObject* object : m_pinned) {
		const int pinned = logic.find(object);
		if (pinned == -1 || where[pinned] != -1)
			continue;
		// There can be several: a plate closes a gate directly, but opens it with a scene. The one that starts
		// farthest from the middle has the most to tell, and the others are visible as lines
		std::vector<int> chain;		// from the pinned thing to the one that is in the map
		Side toMap = EFFECTS;
		int shortest = LONGEST_CHAIN + 1;
		for (Side side : { EFFECTS, CAUSES }) {
			std::unordered_map<int, int> before = { { pinned, -1 } };
			std::vector<int> open = { pinned };
			int end = -1, farthest = 0, first = 0;
			for (int length = 1; length <= LONGEST_CHAIN; ++length) {
				std::vector<int> next;
				for (int thing : open)
					for (auto* l : neighbours[side][thing]) {
						const int other = side == EFFECTS ? l->to : l->from;
						if (!before.try_emplace(other, thing).second)
							continue;
						if (where[other] != -1) {
							const Box& box = boxes[where[other]];
							const int column = side == EFFECTS ? length - box.column : length + box.column;
							if (box.things.size() == 1 && (end == -1 || column > farthest)) {
								if (end == -1) first = length;
								end = other;
								farthest = column;
							}
						}
						else if (neighbours[CAUSES][other].size() + neighbours[EFFECTS][other].size() <= BUSY)
							next.push_back(other);
					}
				open = std::move(next);
			}
			if (end != -1 && first < shortest) {
				shortest = first;
				toMap = side;
				chain.clear();
				for (int thing = end; thing != -1; thing = before[thing])
					chain.insert(chain.begin(), thing);
			}
		}
		if (chain.empty()) {
			// No connection: a row of its own below everything
			float lowest = 0.0f;
			for (Box& box : boxes) lowest = std::max(lowest, box.y);
			addBox({ pinned }, false, 0, -1);
			boxes.back().y = lowest + 2.0f * (BOX_HEIGHT + GAP_Y);
		}
		else
			for (int i = (int)chain.size() - 2; i >= 0; --i) {
				const int parent = where[chain[i + 1]];
				addBox({ chain[i] }, false, boxes[parent].column + (toMap == EFFECTS ? -1 : 1), parent);
				place((int)boxes.size() - 1);
			}
		takeLaterSteps();
	}

	// One line for each pair of boxes
	std::map<std::pair<int, int>, int> known;
	for (auto& l : logic.links) {
		const int from = where[l.from], to = where[l.to];
		if (from == -1 || to == -1 || from == to)
			continue;
		auto [it, isNew] = known.try_emplace({ from, to }, (int)lines.size());
		if (isNew)
			lines.push_back({ from, to, l.text });
		else if (std::string& text = lines[it->second].text; (", " + text + ", ").find(", " + l.text + ", ") == text.npos && text.size() < 200)
			text += ", " + l.text;
	}

	for (Box& box : boxes)
		if (box.things.size() == 1)
			for (Side side : { CAUSES, EFFECTS }) {
				std::set<int> hidden;
				for (auto* l : neighbours[side][box.things[0]])
					if (const int other = side == EFFECTS ? l->to : l->from; where[other] == -1)
						hidden.insert(other);
				box.hidden[side] = (int)hidden.size();
			}

	// Columns: wide enough for the texts on the lines between them
	int firstColumn = 0, lastColumn = 0;
	for (Box& box : boxes) {
		firstColumn = std::min(firstColumn, box.column);
		lastColumn = std::max(lastColumn, box.column);
	}
	std::map<int, float> width, gap;	// gap: right of the column
	for (Box& box : boxes)
		width[box.column] = std::max(width[box.column], box.width);
	for (Line& line : lines) {
		const int a = boxes[line.from].column, b = boxes[line.to].column;
		if (std::abs(a - b) == 1)
			gap[std::min(a, b)] = std::max(gap[std::min(a, b)], ImGui::CalcTextSize(cutText(line.text, LINE_CHARS).c_str()).x + 90.0f);
	}
	std::map<int, float> left;
	for (int c = 1; c <= lastColumn; ++c)
		left[c] = left[c - 1] + width[c - 1] + std::max(gap[c - 1], 110.0f);
	for (int c = -1; c >= firstColumn; --c)
		left[c] = left[c + 1] - std::max(gap[c], 110.0f) - width[c];
	for (Box& box : boxes)
		box.x = left[box.column];
}

// Boxes that were already visible start at their old place, so that the eye can follow them
void MapWindow::continueFrom(std::vector<Box>&& oldBoxes)
{
	std::unordered_map<const CKObject*, int> shown;
	for (int i = 0; i < (int)boxes.size(); ++i)
		for (int thing : boxes[i].things)
			shown[logic.things[thing].object] = i;
	// Things may have new indices, so old boxes are only found by m_shown
	auto oldBox = [&](const CKObject* object) {
		auto it = m_shown.find(object);
		return it != m_shown.end() && it->second < (int)oldBoxes.size() ? it->second : -1;
	};

	// The clicked box stays where it is on the screen
	const CKObject* anchor = m_anchor;
	if (oldBox(anchor) == -1 || !shown.contains(anchor)) {
		anchor = nullptr;
		for (auto& [object, box] : shown)
			if (oldBox(object) != -1) {
				anchor = object;
				break;
			}
	}
	const bool known = anchor != nullptr;
	if (known) {
		const Box &before = oldBoxes[oldBox(anchor)], &now = boxes[shown[anchor]];
		const float dx = before.shownX - now.x, dy = before.shownY - now.y;
		for (auto* list : { &oldBoxes, &m_leaving })
			for (Box& box : *list) {
				box.shownX -= dx;
				box.shownY -= dy;
			}
		m_offsetX += dx * zoom;
		m_offsetY += dy * zoom;
		m_targetX += dx * m_targetZoom;
		m_targetY += dy * m_targetZoom;
	}
	else {
		// A completely different place, such as a search result: no movement, it only fades in
		oldBoxes.clear();
		m_leaving.clear();
		m_glide = false;
	}

	std::vector<bool> stays(oldBoxes.size(), false);
	for (int i = 0; i < (int)boxes.size(); ++i) {
		Box& box = boxes[i];
		int old = -1;
		for (int thing : box.things)
			if (old = known ? oldBox(logic.things[thing].object) : -1; old != -1)
				break;
		if (old != -1) {
			box.shownX = oldBoxes[old].shownX;
			box.shownY = oldBoxes[old].shownY;
			box.alpha = oldBoxes[old].alpha;
			stays[old] = true;
		}
		else if (known && box.parent != -1) {	// comes out of the box that it belongs to
			box.shownX = boxes[box.parent].shownX;
			box.shownY = boxes[box.parent].shownY;
		}
		else {
			box.shownX = box.x;
			box.shownY = box.y;
		}
	}
	for (size_t i = 0; i < oldBoxes.size(); ++i)
		if (!stays[i])
			m_leaving.push_back(std::move(oldBoxes[i]));
	m_shown = std::move(shown);
}

void MapWindow::layout()
{
	std::vector<Box> oldBoxes = std::move(boxes);
	if (m_chooseSteps) {
		// Start: what is directly before and after the thing. Every rule also gets the most important thing behind it,
		// so that each row reads "plate > rule > door". The rest is behind the +
		m_steps = { { m_root, CAUSES, nullptr }, { m_root, EFFECTS, nullptr } };
		build();
		std::vector<int> uses(logic.things.size(), 0);
		for (auto& l : logic.links) {
			++uses[l.from];
			++uses[l.to];
		}
		auto importance = [&](int thing) {
			switch (logic.things[thing].kind) {
			case Kind::Object: return 5;
			case Kind::Scene: return 4;
			case Kind::Dialogue: case Kind::Sound: case Kind::Timer: case Kind::Detector: return 3;
			case Kind::Rule: case Kind::RuleGroup: return 1;
			default: return uses[thing] > BUSY ? 0 : 2;		// the heroes are nearly everywhere
			}
		};
		std::set<int> shown;
		for (auto& box : boxes)
			shown.insert(box.things.begin(), box.things.end());
		const std::vector<Box> close = boxes;
		for (size_t i = 1; i < close.size(); ++i) {
			const int rule = close[i].things[0];
			if (close[i].parent != 0 || close[i].things.size() != 1 || logic.things[rule].kind != Kind::Rule)
				continue;
			const Side side = close[i].column > 0 ? EFFECTS : CAUSES;
			int best = -1;
			for (auto& l : logic.links)
				if ((side == EFFECTS ? l.from : l.to) == rule)
					if (const int other = side == EFFECTS ? l.to : l.from; !shown.contains(other) && (best == -1 || importance(other) > importance(best)))
						best = other;
			if (best != -1) {
				shown.insert(best);
				m_steps.push_back({ logic.things[rule].object, side, logic.things[best].object });
			}
		}
		m_chooseSteps = false;
	}
	build();
	continueFrom(std::move(oldBoxes));
}

void MapWindow::controls(EditorInterface& ui)
{
	ImGui::BeginDisabled(!m_history.canGoBack());
	if (ImGui::Button("< Back")) goBack();
	ImGui::EndDisabled();
	ImGui::SameLine();
	ImGui::BeginDisabled(!m_history.canGoForward());
	if (ImGui::Button("Forward >")) goForward();
	ImGui::EndDisabled();

	ImGui::SameLine();
	ImGui::SetNextItemWidth(230.0f);
	static char searchText[100] = "";
	const bool typed = ImGui::InputTextWithHint("##search", "Search: gate, plate, music...", searchText, sizeof(searchText), ImGuiInputTextFlags_AutoSelectAll);
	m_search = searchText;
	if (typed && !m_search.empty())
		ImGui::OpenPopup("results", ImGuiPopupFlags_NoReopen);
	const ImVec2 below = { ImGui::GetItemRectMin().x, ImGui::GetItemRectMax().y };
	if (ImGui::IsItemActivated() && !m_search.empty())
		ImGui::OpenPopup("results", ImGuiPopupFlags_NoReopen);
	ImGui::SetNextWindowPos(below);
	ImGui::SetNextWindowSizeConstraints({ 460.0f, 0.0f }, { 460.0f, 360.0f });
	if (ImGui::BeginPopup("results", ImGuiWindowFlags_NoFocusOnAppearing)) {
		// Without focus it stays behind the map if that was clicked since the last search
		ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
		static std::vector<SearchItem> items;
		static std::vector<int> found;
		static std::string lastSearch;
		static size_t lastCount = 0;
		if (lastSearch != m_search || lastCount != logic.things.size() || ImGui::IsWindowAppearing()) {
			items.clear();
			for (auto& t : logic.things)
				items.push_back({ names().isOwn(t.object) ? t.english : "", t.english, t.type, t.full + " " + t.original });
			found = search(items, m_search, 60);
			lastSearch = m_search;
			lastCount = logic.things.size();
		}
		if (found.empty())
			ImGui::TextDisabled("Nothing found.");
		for (int index : found) {
			if (index >= (int)logic.things.size())
				continue;
			ImGui::PushID(index);
			const Thing& t = logic.things[index];
			if (ImGui::Selectable(shortName(index, 40).c_str())) {
				select(t.object);
				ImGui::CloseCurrentPopup();
			}
			if (ImGui::IsItemHovered())
				ImGui::SetTooltip("%s\n%s", t.name(names().useFrench).c_str(), t.original.c_str());
			ImGui::SameLine(300.0f);
			ImGui::TextDisabled("%s", cutText(t.type + (t.sector ? fmt::format(", S{}", t.sector) : ""), 24).c_str());
			ImGui::PopID();
		}
		ImGui::EndPopup();
	}

	ImGui::SameLine();
	if (ImGui::Button(names().useFrench ? "FR" : "EN")) { names().useFrench = !names().useFrench; m_dirty = true; }
	ImGui::SetItemTooltip("Switches all windows between English and French names.");
	ImGui::SameLine();
	if (ImGui::Button("Fit")) m_center = m_showAll = true;
	ImGui::SetItemTooltip("Shows the whole map.");
	ImGui::SameLine();
	if (ImGui::Button(m_large ? "Small" : "Large")) {
		m_large = !m_large;
		m_changeSize = true;
	}
	ImGui::SetItemTooltip("Gives the map as much space as possible, and back.");
	if (!m_pinned.empty()) {
		ImGui::SameLine();
		if (ImGui::Button("Unpin all")) {
			m_pinned.clear();
			clickedLine = -1;
			m_dirty = true;
		}
		ImGui::SetItemTooltip("Removes all pins from the map.");
	}

	// The way of the user: Plate > Grate closing > Door
	const CKObject* current = selected();
	CKObject* clicked = nullptr;
	for (size_t i = 0; i < m_trail.size(); ++i) {
		const int thing = logic.find(m_trail[i]);
		if (thing == -1)
			continue;
		if (i > 0) {
			ImGui::SameLine();
			ImGui::TextDisabled(">");
			ImGui::SameLine();
		}
		const std::string name = shortName(thing, 20);
		if (i > 0 && ImGui::GetContentRegionAvail().x < ImGui::CalcTextSize(name.c_str()).x)
			ImGui::NewLine();
		ImGui::PushID((int)i);
		ImGui::PushStyleColor(ImGuiCol_Text, m_trail[i] == current ? 0xFFFFFFFF : kindColor(logic.things[thing].kind));
		ImGui::TextUnformatted(name.c_str());
		ImGui::PopStyleColor();
		if (ImGui::IsItemHovered())
			ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
		if (ImGui::IsItemClicked())
			clicked = m_trail[i];
		ImGui::PopID();
	}
	if (m_trail.empty())
		ImGui::TextDisabled("The way you take is shown here.");
	if (clicked)
		select(clicked);
}

void MapWindow::canvas(EditorInterface& ui)
{
	const ImVec2 corner = ImGui::GetCursorScreenPos();
	ImVec2 size = ImGui::GetContentRegionAvail();
	size = { std::max(size.x, 50.0f), std::max(size.y, 50.0f) };
	ImGui::InvisibleButton("canvas", size, ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight | ImGuiButtonFlags_MouseButtonMiddle);
	ImGui::SetItemKeyOwner(ImGuiKey_MouseWheelY);
	const bool hovered = ImGui::IsItemHovered(), active = ImGui::IsItemActive();
	const ImGuiIO& io = ImGui::GetIO();
	const ImVec2 mouse = io.MousePos;

	ImDrawList* draw = ImGui::GetWindowDrawList();
	draw->PushClipRect(corner, { corner.x + size.x, corner.y + size.y }, true);
	draw->AddRectFilled(corner, { corner.x + size.x, corner.y + size.y }, 0xFF1C1816);

	if (boxes.empty()) {
		draw->AddText({ corner.x + 16.0f, corner.y + 16.0f }, 0xFFB0B0B0, "Nothing is selected. Search for something above, or use \"Find hook\" on something in the 3D view.");
		draw->PopClipRect();
		return;
	}

	// Everything moves most of the way in the first half second
	const float step = 1.0f - std::exp(-7.0f * std::min(io.DeltaTime, 0.05f));
	for (Box& box : boxes) {
		box.shownX += (box.x - box.shownX) * step;
		box.shownY += (box.y - box.shownY) * step;
		box.alpha += (1.0f - box.alpha) * step;
	}
	for (Box& box : m_leaving)
		box.alpha -= box.alpha * step * 1.5f;
	std::erase_if(m_leaving, [](const Box& box) { return box.alpha < 0.03f; });

	float& offsetX = m_offsetX;
	float& offsetY = m_offsetY;
	if (m_center) {
		// Show the whole map if it stays readable, otherwise the first thing is in the middle
		float left = FLT_MAX, top = FLT_MAX, right = -FLT_MAX, bottom = -FLT_MAX;
		for (auto& box : boxes) {
			left = std::min(left, box.x - 30.0f); right = std::max(right, box.x + box.width + 30.0f);
			top = std::min(top, box.y); bottom = std::max(bottom, box.y + box.height);
		}
		m_targetZoom = std::clamp(std::min((size.x - 24.0f) / (right - left), (size.y - 50.0f) / (bottom - top)), m_showAll ? 0.35f : 0.75f, 1.0f);
		m_showAll = false;
		const bool fitsX = (right - left) * m_targetZoom <= size.x, fitsY = (bottom - top) * m_targetZoom <= size.y;
		m_targetX = size.x / 2.0f - (fitsX ? (left + right) / 2.0f : boxes[0].x + boxes[0].width / 2.0f) * m_targetZoom;
		m_targetY = size.y / 2.0f - (fitsY ? (top + bottom) / 2.0f : boxes[0].y + boxes[0].height / 2.0f) * m_targetZoom;
		// Too big: no empty space at the sides
		if (!fitsX) m_targetX = std::clamp(m_targetX, size.x - 12.0f - right * m_targetZoom, 12.0f - left * m_targetZoom);
		if (!fitsY) m_targetY = std::clamp(m_targetY, size.y - 40.0f - bottom * m_targetZoom, 12.0f - top * m_targetZoom);
		// Nothing visible that the eye could follow: start at the right place
		m_glide = std::any_of(boxes.begin(), boxes.end(), [](const Box& box) { return box.alpha > 0.2f; });
		if (!m_glide) {
			offsetX = m_targetX;
			offsetY = m_targetY;
			zoom = m_targetZoom;
		}
		m_center = m_reveal = false;
	}
	if (m_reveal) {
		// Move only as far as needed to see the clicked box and the ones that belong to it
		if (const int index = boxOf(m_anchor); index != -1) {
			const Box& anchor = boxes[index];
			float left = anchor.x, top = anchor.y, right = anchor.x + anchor.width, bottom = anchor.y + anchor.height;
			for (auto& box : boxes)
				if (box.parent == index) {
					left = std::min(left, box.x); right = std::max(right, box.x + box.width);
					top = std::min(top, box.y); bottom = std::max(bottom, box.y + box.height);
				}
			if (!m_glide) {
				m_targetX = offsetX;
				m_targetY = offsetY;
				m_targetZoom = zoom;
			}
			auto fit = [&](float& target, float low, float high, float space, float middle) {
				const float margin = 40.0f, from = low * m_targetZoom, to = high * m_targetZoom;
				if (to - from > space - 2.0f * margin) target = space / 2.0f - middle * m_targetZoom;
				else if (target + from < margin) target = margin - from;
				else if (target + to > space - margin) target = space - margin - to;
			};
			fit(m_targetX, left, right, size.x, anchor.x + anchor.width / 2.0f);
			fit(m_targetY, top, bottom, size.y, anchor.y + anchor.height / 2.0f);
			m_glide = true;
		}
		m_reveal = false;
	}
	if (m_glide) {
		zoom += (m_targetZoom - zoom) * step;
		offsetX += (m_targetX - offsetX) * step;
		offsetY += (m_targetY - offsetY) * step;
		if (std::abs(m_targetX - offsetX) + std::abs(m_targetY - offsetY) < 0.5f)
			m_glide = false;
	}
	if (active && (ImGui::IsMouseDragging(ImGuiMouseButton_Left) || ImGui::IsMouseDragging(ImGuiMouseButton_Right, 0.0f) || ImGui::IsMouseDragging(ImGuiMouseButton_Middle, 0.0f))) {
		m_glide = false;
		offsetX += io.MouseDelta.x;
		offsetY += io.MouseDelta.y;
	}
	if (hovered && io.MouseWheel != 0.0f) {
		m_glide = false;
		const float before = zoom;
		zoom = std::clamp(zoom * std::pow(1.15f, io.MouseWheel), 0.3f, 2.0f);
		// The point below the mouse stays where it is
		offsetX = mouse.x - corner.x - (mouse.x - corner.x - offsetX) * zoom / before;
		offsetY = mouse.y - corner.y - (mouse.y - corner.y - offsetY) * zoom / before;
	}
	originX = corner.x + offsetX;
	originY = corner.y + offsetY;
	auto screen = [&](float x, float y) { return ImVec2(originX + x * zoom, originY + y * zoom); };

	// The round buttons at the sides of a box
	auto button = [&](const Box& box, int side) { return screen(box.shownX + (side == EFFECTS ? box.width + 13.0f : -13.0f), box.shownY + box.height / 2.0f); };
	auto hasButton = [&](const Box& box, int side) { return box.things.size() == 1 && (box.hidden[side] > 0 || box.open[side]); };
	const float radius = 10.0f * zoom;

	int hoveredBox = -1, hoveredLine = -1, hoveredButton = -1, hoveredSide = 0;
	bool hoveredPin = false;		// the pin of the hovered box
	if (hovered)
		for (int i = 0; i < (int)boxes.size(); ++i)
			for (int side : { CAUSES, EFFECTS })
				if (const ImVec2 c = button(boxes[i], side); hasButton(boxes[i], side) && std::hypot(mouse.x - c.x, mouse.y - c.y) < radius + 2.0f) {
					hoveredButton = i;
					hoveredSide = side;
				}

	// The selected thing with everything that leads to it and that it leads to. The rest is darker
	std::vector<bool> bright(boxes.size(), false);
	const int selectedBox = selected() ? boxOf(selected()) : -1;
	if (selectedBox != -1)
		for (int side : { CAUSES, EFFECTS }) {
			std::vector<int> open = { selectedBox };
			std::vector<bool> seen(boxes.size(), false);
			while (!open.empty()) {
				const int box = open.back();
				open.pop_back();
				if (seen[box]) continue;
				seen[box] = bright[box] = true;
				for (auto& line : lines)
					if ((side == EFFECTS ? line.from : line.to) == box)
						open.push_back(side == EFFECTS ? line.to : line.from);
			}
		}
	else
		bright.assign(boxes.size(), true);

	if (hovered && hoveredButton == -1)
		for (int i = 0; i < (int)boxes.size(); ++i) {
			const ImVec2 a = screen(boxes[i].shownX, boxes[i].shownY), b = screen(boxes[i].shownX + boxes[i].width, boxes[i].shownY + boxes[i].height);
			if (mouse.x >= a.x && mouse.x < b.x && mouse.y >= a.y && mouse.y < b.y)
				hoveredBox = i;
		}
	if (hoveredBox != -1 && boxes[hoveredBox].things.size() == 1) {
		const Box& box = boxes[hoveredBox];
		const ImVec2 a = screen(box.shownX + box.width - PIN_WIDTH - 6.0f, box.shownY), b = screen(box.shownX + box.width, box.shownY + 20.0f);
		hoveredPin = mouse.x >= a.x && mouse.y < b.y;
	}

	// A line is straight below its text, so that lines and texts do not cross
	const float fontSize = ImGui::GetFontSize() * zoom;
	struct Drawn { ImVec2 start, p[4], end; bool forward, textAtEnd; ImVec2 extent; };
	std::vector<Drawn> curves(lines.size());
	std::vector<int> leaving(boxes.size(), 0), arriving(boxes.size(), 0);
	for (auto& line : lines)
		if (boxes[line.to].column == boxes[line.from].column + 1) {
			++leaving[line.from];
			++arriving[line.to];
		}
	float nearest = 6.0f;
	for (int i = 0; i < (int)lines.size(); ++i) {
		const Box &from = boxes[lines[i].from], &to = boxes[lines[i].to];
		const float outside = 26.0f;
		if (to.column > from.column) {
			const ImVec2 a = screen(from.shownX + from.width + (hasButton(from, EFFECTS) ? outside : 0.0f), from.shownY + from.height / 2.0f);
			const ImVec2 d = screen(to.shownX - (hasButton(to, CAUSES) ? outside : 0.0f), to.shownY + to.height / 2.0f);
			const bool textAtEnd = leaving[lines[i].from] >= arriving[lines[i].to];
			const ImVec2 extent = ImGui::GetFont()->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, cutText(lines[i].text, LINE_CHARS).c_str());
			const float straight = std::clamp(d.x - a.x - 50.0f * zoom, 0.0f, extent.x + 22.0f * zoom);
			const ImVec2 b = textAtEnd ? a : ImVec2(a.x + straight, a.y), c = textAtEnd ? ImVec2(d.x - straight, d.y) : d;
			const float bend = std::max(20.0f * zoom, (c.x - b.x) * 0.5f);
			curves[i] = { a, { b, { b.x + bend, b.y }, { c.x - bend, c.y }, c }, d, true, textAtEnd, extent };
		}
		else {
			// Back to an earlier box: a loop below them
			const ImVec2 a = screen(from.shownX + from.width * 0.3f, from.shownY + from.height), d = screen(to.shownX + to.width * 0.7f, to.shownY + to.height);
			const float low = std::max(a.y, d.y) + 45.0f * zoom;
			curves[i] = { a, { a, { a.x, low }, { d.x, low }, d }, d, false, false, {} };
		}
		if (hovered && hoveredBox == -1 && hoveredButton == -1) {
			ImVec2 last = curves[i].start;
			for (int s = 0; s <= 17; ++s) {
				const auto& p = curves[i].p;
				const ImVec2 next = s == 17 ? curves[i].end : curve(p[0], p[1], p[2], p[3], s / 16.0f);
				if (float distance = distanceToSegment(mouse, last, next); distance < nearest) {
					nearest = distance;
					hoveredLine = i;
				}
				last = next;
			}
		}
	}

	// Main lines connect a box with the one it came out of. The others are extra: thinner, and the text only shows below the mouse
	auto isMain = [&](int i) { return boxes[lines[i].to].parent == lines[i].from || boxes[lines[i].from].parent == lines[i].to; };
	auto lineAlpha = [&](int i) {
		const float light = bright[lines[i].from] && bright[lines[i].to] ? isMain(i) ? 0.9f : 0.45f : 0.22f;
		return light * std::min(boxes[lines[i].from].alpha, boxes[lines[i].to].alpha);
	};
	auto isStrong = [&](int i) { return i == hoveredLine || i == clickedLine; };
	for (int i = 0; i < (int)lines.size(); ++i) {
		const auto& p = curves[i].p;
		const bool strong = isStrong(i);
		const uint32_t color = i == clickedLine ? 0xFF40D0FF : strong ? 0xFFFFFFFF : faded(0xFFB0B0B0, lineAlpha(i));
		const ImVec2 end = curves[i].end;
		const ImVec2 start = curves[i].start;
		const float thickness = strong ? 3.0f : isMain(i) ? 1.8f : 1.2f;
		if (curves[i].forward && std::abs(start.y - end.y) < 1.0f)
			draw->AddLine(start, end, color, thickness);
		else {
			// Points that are on top of each other would make the line thicker
			if (std::abs(start.x - p[0].x) > 1.0f) draw->PathLineTo(start);
			draw->PathLineTo(p[0]);
			draw->PathBezierCubicCurveTo(p[1], p[2], p[3]);
			if (std::abs(end.x - p[3].x) > 1.0f) draw->PathLineTo(end);
			draw->PathStroke(color, 0, thickness);
		}
		const float arrow = 8.0f * zoom;
		if (curves[i].forward)
			draw->AddTriangleFilled(end, { end.x - arrow * 1.4f, end.y - arrow * 0.7f }, { end.x - arrow * 1.4f, end.y + arrow * 0.7f }, color);
		else
			draw->AddTriangleFilled(end, { end.x - arrow * 0.7f, end.y + arrow * 1.4f }, { end.x + arrow * 0.7f, end.y + arrow * 1.4f }, color);
	}
	// A text stands above its line, at the end where the lines are apart. Loops only show it below the mouse
	for (int i = 0; i < (int)lines.size(); ++i) {
		const bool strong = isStrong(i);
		if (!strong && (!isMain(i) || zoom < 0.5f))
			continue;
		const std::string text = cutText(lines[i].text, strong ? 70 : LINE_CHARS);
		const ImVec2 extent = ImGui::GetFont()->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, text.c_str());
		ImVec2 at;
		if (!isMain(i)) at = { mouse.x + 12.0f, mouse.y - extent.y - 6.0f };
		else if (curves[i].textAtEnd) at = { curves[i].end.x - extent.x - 15.0f * zoom, curves[i].end.y - extent.y - 3.0f * zoom };
		else at = { curves[i].start.x + 6.0f * zoom, curves[i].start.y - extent.y - 3.0f * zoom };
		if (strong)
			draw->AddRectFilled({ at.x - 3.0f, at.y - 1.0f }, { at.x + extent.x + 3.0f, at.y + extent.y + 1.0f }, 0xF01C1816, 3.0f);
		draw->AddText(ImGui::GetFont(), fontSize, at, i == clickedLine ? 0xFF40D0FF : strong ? 0xFFFFFFFF : faded(0xFFD0D0D0, lineAlpha(i)), text.c_str());
	}

	auto drawBox = [&](const Box& box, bool isSelected, bool isHovered, float light) {
		const ImVec2 a = screen(box.shownX, box.shownY), b = screen(box.shownX + box.width, box.shownY + box.height);
		const uint32_t color = faded(box.color, box.alpha * light), white = faded(0xFFFFFFFF, box.alpha * light);
		if (box.things.size() > 1)
			draw->AddRectFilled({ a.x + 4.0f, a.y + 4.0f }, { b.x + 4.0f, b.y + 4.0f }, faded(box.color, 0.35f * box.alpha), 5.0f * zoom);
		draw->AddRectFilled(a, b, faded(isHovered ? 0xFF4A4038 : 0xFF342C28, box.alpha), 5.0f * zoom);
		draw->AddRectFilled(a, { a.x + 5.0f * zoom, b.y }, color, 5.0f * zoom, ImDrawFlags_RoundCornersLeft);
		draw->AddRect(a, b, isSelected ? white : color, 5.0f * zoom, 0, isSelected ? 3.0f : 1.0f);
		draw->AddText(ImGui::GetFont(), fontSize, { a.x + 12.0f * zoom, a.y + 5.0f * zoom }, white, box.title.c_str());
		draw->AddText(ImGui::GetFont(), fontSize, { a.x + 12.0f * zoom, a.y + 21.0f * zoom }, color, box.subtitle.c_str());
		// The pin: a round head with a needle
		const bool pinned = box.things.size() == 1 && box.things[0] < (int)logic.things.size() && isPinned(logic.things[box.things[0]].object);
		if (pinned || (isHovered && box.things.size() == 1)) {
			const ImVec2 head = { b.x - 11.0f * zoom, a.y + 8.0f * zoom };
			const uint32_t pinColor = pinned ? faded(0xFF30C8FF, box.alpha) : hoveredPin ? 0xFFFFFFFF : 0xFFA0A0A0;
			draw->AddLine({ head.x, head.y + 3.0f * zoom }, { head.x, head.y + 10.0f * zoom }, pinColor, 1.5f);
			if (pinned) draw->AddCircleFilled(head, 4.0f * zoom, pinColor);
			else draw->AddCircle(head, 4.0f * zoom, pinColor, 0, 1.5f);
		}
	};
	for (Box& box : m_leaving) {
		if (box.things.size() == 1) box.things.clear();	// its number can be outdated: no pin
		drawBox(box, false, false, 1.0f);
	}
	// Parents are on top of the boxes that come out of them
	for (int i = (int)boxes.size() - 1; i >= 0; --i) {
		const Box& box = boxes[i];
		const float light = bright[i] || i == hoveredBox ? 1.0f : 0.4f;
		for (int side : { CAUSES, EFFECTS })
			if (hasButton(box, side)) {
				const ImVec2 c = button(box, side);
				const bool isHovered = i == hoveredButton && side == hoveredSide, plus = box.hidden[side] > 0;
				const uint32_t color = faded(isHovered ? 0xFFFFFFFF : plus ? 0xFF60D0FF : 0xFF909090, box.alpha * light);
				draw->AddCircleFilled(c, radius, faded(0xFF1C1816, box.alpha));
				draw->AddCircle(c, radius, color, 0, 1.5f);
				draw->AddLine({ c.x - radius * 0.5f, c.y }, { c.x + radius * 0.5f, c.y }, color, 1.8f);
				if (plus)
					draw->AddLine({ c.x, c.y - radius * 0.5f }, { c.x, c.y + radius * 0.5f }, color, 1.8f);
			}
		drawBox(box, i == selectedBox, i == hoveredBox, light);
	}
	draw->AddText({ corner.x + 8.0f, corner.y + size.y - ImGui::GetFontSize() - 6.0f }, 0xFF909090, "Click: select    + / -: show or hide more    Double-click: new map from here    Drag: move    Wheel: zoom");
	draw->PopClipRect();

	if (hoveredButton != -1 && !active) {
		const Box& box = boxes[hoveredButton];
		if (box.hidden[hoveredSide] > 0)
			ImGui::SetTooltip("Show %s (%d more)", hoveredSide == EFFECTS ? "what it causes" : "what causes it", box.hidden[hoveredSide]);
		else
			ImGui::SetTooltip("Hide these again");
	}
	// The full names, when the mouse rests on a box
	m_resting = hoveredBox == m_restingBox && !active ? m_resting + io.DeltaTime : 0.0f;
	m_restingBox = hoveredBox;
	if (hoveredBox != -1 && !active)
		for (int thing : boxes[hoveredBox].things)
			pointed.push_back(logic.things[thing].object);
	if (hoveredPin && !active)
		ImGui::SetTooltip(isPinned(logic.things[boxes[hoveredBox].things[0]].object) ? "Pinned: stays in every new map. Click to remove the pin."
			: "Pin: keeps this in every new map.\nIf a short chain leads from it to the new map, it is shown.");
	else if (hoveredBox != -1 && m_resting > 0.7f) {
		const Box& box = boxes[hoveredBox];
		ImGui::BeginTooltip();
		for (int i = 0; i < (int)box.things.size() && i < 12; ++i) {
			const Thing& thing = logic.things[box.things[i]];
			ImGui::TextUnformatted(thing.name(names().useFrench).c_str());
			if (box.things.size() == 1)
				ImGui::TextDisabled("%s", thing.original.c_str());
		}
		if (box.things.size() > 12)
			ImGui::TextDisabled("and %d more", (int)box.things.size() - 12);
		ImGui::EndTooltip();
	}

	// A click, not the end of moving the map
	if (hovered && ImGui::IsMouseReleased(ImGuiMouseButton_Left) && io.MouseClickedLastCount[ImGuiMouseButton_Left] < 2 && ImGui::GetMouseDragDelta(ImGuiMouseButton_Left).x == 0.0f && ImGui::GetMouseDragDelta(ImGuiMouseButton_Left).y == 0.0f) {
		if (hoveredButton != -1)
			toggle(hoveredButton, (Side)hoveredSide);
		else if (hoveredPin) {
			CKObject* object = logic.things[boxes[hoveredBox].things[0]].object;
			setPinned(object, !isPinned(object));
		}
		else if (hoveredBox != -1) {
			CKObject* object = logic.things[boxes[hoveredBox].things[0]].object;
			if (boxes[hoveredBox].things.size() > 1) {
				m_opened.insert(object);
				m_anchor = boxes[hoveredBox].parent != -1 ? logic.things[boxes[boxes[hoveredBox].parent].things[0]].object : nullptr;
				m_dirty = m_reveal = true;
				clickedLine = -1;
			}
			else {
				// Selecting does not move anything
				visit(object);
				clickedLine = -1;
			}
		}
		else {
			clickedLine = hoveredLine;
			if (hoveredLine != -1)
				showDetails = true;
		}
	}
	if (hovered && hoveredBox != -1 && hoveredButton == -1 && !hoveredPin && boxes[hoveredBox].things.size() == 1 && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
		startMap(logic.things[boxes[hoveredBox].things[0]].object);
}

bool MapWindow::link(int thing, bool withType)
{
	if (thing < 0 || thing >= (int)logic.things.size()) {
		ImGui::TextDisabled("(nothing)");
		return false;
	}
	const Thing& t = logic.things[thing];
	ImGui::PushStyleColor(ImGuiCol_Text, kindColor(t.kind));
	ImGui::TextUnformatted(shortName(thing, 40).c_str());
	ImGui::PopStyleColor();
	if (ImGui::IsItemHovered()) {
		ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
		const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
		ImGui::GetWindowDrawList()->AddLine({ a.x, b.y }, b, kindColor(t.kind));
		ImGui::SetTooltip("%s\n%s\n%s", t.name(names().useFrench).c_str(), t.type.c_str(), t.original.c_str());
	}
	CKObject* object = t.object;
	if (ImGui::IsItemClicked()) {
		select(object);
		return true;
	}
	if (withType) {
		ImGui::SameLine();
		ImGui::TextDisabled("%s", t.type.c_str());
	}
	return false;
}

bool MapWindow::linkAny(EditorInterface& ui, CKObject* object)
{
	if (const int index = logic.find(object); index != -1)
		return link(index);
	const uint32_t color = ImGui::GetColorU32(ImGuiCol_ButtonHovered);
	ImGui::PushStyleColor(ImGuiCol_Text, color);
	ImGui::TextUnformatted(nameOfAny(ui, object).c_str());
	ImGui::PopStyleColor();
	if (ImGui::IsItemHovered()) {
		ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
		const ImVec2 a = ImGui::GetItemRectMin(), b = ImGui::GetItemRectMax();
		ImGui::GetWindowDrawList()->AddLine({ a.x, b.y }, b, color);
		ImGui::SetTooltip("%s", whatItIs(object));
	}
	if (!ImGui::IsItemClicked())
		return false;
	selectAny(ui, object);
	return true;
}

void MapWindow::details(EditorInterface& ui)
{
	selectionBar();
	const int index = logic.find(selected());
	if (index == -1) {
		ImGui::TextDisabled("Nothing is selected.");
		if (CKObject* object = selectionLists())
			select(object);
		return;
	}

	if (clickedLine >= 0 && clickedLine < (int)lines.size()) {
		const Line line = lines[clickedLine];
		ImGui::SeparatorText("The clicked line");
		for (int end : { line.from, line.to }) {
			const Box& box = boxes[end];
			if (box.things.size() == 1) {
				if (link(box.things[0], true)) return;
			}
			else
				ImGui::TextUnformatted(box.title.c_str());
			if (end == line.from)
				ImGui::TextWrapped("   > %s", line.text.c_str());
		}
		ImGui::Spacing();
	}

	const Thing thing = logic.things[index];
	ImGui::PushStyleColor(ImGuiCol_Text, kindColor(thing.kind));
	ImGui::SeparatorText(thing.type.c_str());
	ImGui::PopStyleColor();
	// The name, or a field to give it another one
	if (m_renaming == thing.object) {
		if (m_startRenaming) ImGui::SetKeyboardFocusHere();
		m_startRenaming = false;
		ImGui::SetNextItemWidth(-60.0f);
		const bool enter = ImGui::InputTextWithHint("##ownname", "empty = normal name", m_newName, sizeof(m_newName), ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll);
		const bool cancel = ImGui::IsItemDeactivated() && ImGui::IsKeyPressed(ImGuiKey_Escape);
		ImGui::SameLine();
		if (ImGui::Button("OK") || enter) {
			names().setOwn(thing.object, m_newName);
			m_renaming = nullptr;
		}
		else if (cancel)
			m_renaming = nullptr;
	}
	else {
		ImGui::TextUnformatted(thing.name(names().useFrench).c_str());
		if (!names().original(thing.object).empty()) {
			ImGui::SameLine();
			if (ImGui::SmallButton("Rename")) {
				m_renaming = thing.object;
				m_startRenaming = true;
				strncpy_s(m_newName, thing.name(names().useFrench).c_str(), _TRUNCATE);
			}
			ImGui::SetItemTooltip("Your own name, only for this editor. The game files stay the same.\nEmpty: back to the normal name.");
		}
	}
	ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
	if (!thing.full.empty() && cleanName(thing.full) != thing.english)
		ImGui::TextWrapped("%s", thing.full.c_str());
	ImGui::TextWrapped("%s%s", thing.original.c_str(), thing.sector ? fmt::format("  (sector {})", thing.sector).c_str() : "");
	ImGui::PopStyleColor();

	if (thing.object->isSubclassOf<CKSceneNode>()) {
		if (isTerrain(ui.kenv, thing.object)) terrainWindow(ui, thing.object);
		else if (isNewPlanks(ui.kenv, thing.object)) {
			ImGui::TextWrapped("One can walk on it: it has an invisible floor that moves and turns with it. Heroes can also walk below it. Triggers cannot use it.");
			if (canGoOn(ui.kenv, thing.object) && ImGui::Button("Go on with the same")) {
				if (CNode* next = addNext(ui, thing.object)) {
					logic.changed();
					updateLogic(ui);
					selectAny(ui, next);
					ui.selNode = next;
					ui.selectEverywhere(next);
				}
				return;
			}
		}
		else if (isNewScenery(ui.kenv, thing.object) && !isFenceKind(sceneryKind(ui.kenv, thing.object))) {
			ImGui::TextWrapped("Only scenery: triggers cannot use it.");
			bool solid = wallOfFence(ui.kenv, thing.object) != nullptr;
			if (ImGui::Checkbox("Nobody can walk through it", &solid)) {
				setSolid(ui, thing.object, solid);
				logic.changed();
			}
			ImGui::SetItemTooltip("An invisible wall around it, 6 metres high, that moves and turns with it.");
		}
		else if (isNewScenery(ui.kenv, thing.object)) ImGui::TextWrapped("Nobody can pass it or jump over it: it has an invisible wall that moves and turns with it. Triggers cannot use it.");
		else if (isFenceKind(sceneryKind(ui.kenv, thing.object))) ImGui::TextWrapped("A fence of the game. It is only scenery: triggers cannot use it, and it never opens. What stops the heroes is an invisible wall in the ground, which stays where it is when you move the fence. You can add fences like this one in the Add window.");
		else if (thing.object->isSubclassOf<CZoneNode>()) ImGui::TextWrapped("One big model for a part of the sector, with houses, planks and more in one piece. Single things in it cannot be moved. What the heroes walk on is an invisible floor. Planks to build with are in the Add window.");
		else if (isPlanksKind(sceneryKind(ui.kenv, thing.object))) ImGui::TextWrapped("Only scenery: the heroes walk on an invisible floor, which stays where it is when you move this. You can add planks with their own floor in the Add window.");
		else ImGui::TextWrapped("Only scenery. It does nothing, and triggers cannot use it.");
	}
	else if (const char* sentence = whatItIs(thing.object))
		ImGui::TextWrapped("%s", sentence);
	CKHook* hook = thing.object->dyncast<CKHook>();
	if (Vector3 place; placeOfThing(thing.object, place)) {
		if (ImGui::Button("Fly there"))
			flyTo(ui, thing.object);
		ImGui::SetItemTooltip("Moves the 3D view to this object.");
		ImGui::SameLine();
	}
	CKGroup* group = thing.object->dyncast<CKGroup>();
	CKTrigger* trigger = thing.object->dyncast<CKTrigger>();
	auto sameLineIfFits = [](const char* text) {
		ImGui::SameLine();
		if (ImGui::GetContentRegionAvail().x < ImGui::CalcTextSize(text).x + ImGui::GetStyle().FramePadding.x * 2.0f) ImGui::NewLine();
	};
	if (ImGui::Button("New map from here"))
		startMap(thing.object);
	ImGui::SameLine();
	if (ImGui::Button(isPinned(thing.object) ? "Unpin" : "Pin"))
		setPinned(thing.object, !isPinned(thing.object));
	ImGui::SetItemTooltip("Pinned things stay in every new map.");
	if (trigger) {
		ImGui::SameLine();
		if (ImGui::Button("Open in Triggers")) triggers.open(trigger);
		ImGui::SetItemTooltip("Change it in the Triggers window.");
	}
	if (canBeRemoved(ui.kenv, thing.object)) {
		sameLineIfFits("Remove");
		if (ImGui::Button("Remove")) removing.ask(ui, thing.object);
		ImGui::SetItemTooltip("Takes it out of the level. It asks first.\nIn the 3D view: the Delete key.");
	}
	if (hook || group) sameLineIfFits("Edit");
	if ((hook || group) && ImGui::Button("Edit")) {
		if (hook) ui.goToHook(hook);
		else ui.goToGroup(group);
	}
	if (hook || group)
		ImGui::SetItemTooltip("Opens the old window for this.");

	if (hook && hook->isSubclassOf<GameOG::CKHkArPushStack>() && isAdded(ui.kenv, hook) && !canBePushed(ui, hook)) {
		ImGui::TextWrapped("Heroes cannot push this block here.");
		if (ImGui::Button("Make it pushable")) makePushable(ui, hook);
		ImGui::SetItemTooltip("Puts the block in the middle of a square of one metre,\nand tells the game where heroes can walk on this floor.\nIt has to stand on a floor.");
	}

	if (GameX2::CKHkPlatform* lift = hook ? hook->dyncast<GameX2::CKHkPlatform>() : nullptr; lift && isAdded(ui.kenv, lift)) liftWindow(lift);
	if (isLight(hook) && canBeRemoved(ui.kenv, hook)) lightWindow(ui.kenv, hook);
	if (auto* character = hook ? hook->dyncast<GameX2::CKHkMovableCharacter>() : nullptr; character && canBeRemoved(ui.kenv, hook)) characterWindow(character);
	if (auto* zone = thing.object->dyncast<CKDetectorEvent>(); zone && canBeRemoved(ui.kenv, zone)) zoneWindow(ui.kenv, zone);
	if (auto* fight = thing.object->dyncast<GameX2::CKGrpFightZone>(); fight && canBeRemoved(ui.kenv, fight) && fightWindow(ui, fight)) logic.changed();
	if (auto* gate = hook ? hook->dyncast<GameOG::CKHkArFightDoor>() : nullptr; gate && canBeRemoved(ui.kenv, gate)) gateWindow(ui, gate);
	if (auto* cage = hook ? hook->dyncast<GameOG::CKHkArHeroCage>() : nullptr; cage && canBeRemoved(ui.kenv, cage)) cageWindow(ui, cage);
	if (auto* breakable = hook ? hook->dyncast<GameX2::CKHkCrumblyZone>() : nullptr; breakable && canBeRemoved(ui.kenv, hook)) breakableWindow(breakable);

	int id = 0;
	auto ruleLines = [&](const std::vector<RuleLine>& list, const char* colon) {
		for (auto& line : list) {
			ImGui::PushID(id++);
			ImGui::Indent(12.0f * (line.depth + 1));
			if (!line.before.empty()) {
				ImGui::TextUnformatted((line.before + (line.thing != -1 ? colon : "")).c_str());
				if (line.thing != -1 || line.after.empty() == false) ImGui::SameLine();
			}
			bool clicked = false;
			if (line.thing != -1) {
				clicked = link(line.thing);
				if (!line.after.empty()) ImGui::SameLine();
			}
			if (!line.after.empty())
				ImGui::TextUnformatted(line.after.c_str());
			ImGui::Unindent(12.0f * (line.depth + 1));
			ImGui::PopID();
			if (clicked) return true;
		}
		return false;
	};

	if (trigger) {
		const auto when = logic.whenLines(ui, index), actions = logic.doLines(ui, index);
		ImGui::SeparatorText("WHEN");
		if (when.empty()) ImGui::TextDisabled("(nothing: the game crashes with this trigger)");
		if (ruleLines(when, "")) return;
		ImGui::SeparatorText("DO");
		if (actions.empty()) ImGui::TextDisabled("(nothing)");
		if (ruleLines(actions, ":")) return;
		return;
	}

	bool left = false;
	auto cell = [&](const std::string& text, CKObject* object, bool nameIsText) {
		ImGui::TableNextColumn();
		if (!object || !canVisit(object)) {
			ImGui::TextWrapped("%s", text.c_str());
			return;
		}
		if (!text.empty() && !nameIsText) {
			ImGui::TextUnformatted(text.c_str());
			ImGui::SameLine();
		}
		left |= linkAny(ui, object);
	};

	const auto sections = sectionsOf(ui, thing.object);
	auto showSections = [&](bool first) { for (auto& section : sections) {
		if (section.first != first) continue;
		ImGui::PushID((int)(&section - sections.data()));
		ImGui::PushID(thing.object);
		bool open = true;
		if (section.open) ImGui::SeparatorText(section.title.c_str());
		else open = ImGui::CollapsingHeader(section.title.c_str());
		const bool onlyLinks = std::all_of(section.rows.begin(), section.rows.end(), [](auto& row) { return row.name.empty() && row.text.empty(); });
		if (open && ImGui::BeginTable("rows", onlyLinks ? 1 : 2, ImGuiTableFlags_Resizable)) {
			for (size_t i = 0; i < section.rows.size() && !left; ++i) {
				auto& row = section.rows[i];
				ImGui::PushID((int)i);
				if (!onlyLinks) {
					ImGui::TableNextColumn();
					ImGui::TextWrapped("%s", row.name.c_str());
				}
				cell(row.text, row.object, false);
				ImGui::PopID();
			}
			ImGui::EndTable();
		}
		ImGui::PopID();
		ImGui::PopID();
		if (left) return;
	} };
	showSections(true);
	if (left) return;

	// Triggers have a window of their own. Here only how many there are
	{
		std::set<int> list;
		for (auto& l : logic.links)
			if (l.from == index || l.to == index)
				if (const int other = l.from == index ? l.to : l.from; logic.things[other].kind == Kind::Rule) list.insert(other);
		if (!list.empty() || !eventSlots(ui, thing.object).empty()) {
			ImGui::Spacing();
			if (ImGui::Button(list.empty() ? "Triggers (none yet)" : fmt::format("Triggers ({})", list.size()).c_str())) triggers.show = true;
			ImGui::SetItemTooltip("Opens the Triggers window: what starts this thing, what it starts, and new triggers.");
		}
	}

	// The other connections, such as cutscenes: one line for each command or event
	for (const bool causes : { true, false }) {
		std::vector<std::pair<std::string, std::vector<int>>> groups;	// text -> other ends of the links
		int count = 0;
		for (auto& l : logic.links)
			if ((causes ? l.to : l.from) == index && logic.things[causes ? l.from : l.to].kind != Kind::Rule) {
				auto it = std::find_if(groups.begin(), groups.end(), [&](auto& g) { return g.first == l.text; });
				if (it == groups.end()) it = groups.insert(groups.end(), { l.text, {} });
				if (const int other = causes ? l.from : l.to; std::find(it->second.begin(), it->second.end(), other) == it->second.end()) {
					it->second.push_back(other);
					++count;
				}
			}
		// "state number 2" before "state number 10"
		std::stable_sort(groups.begin(), groups.end(), [](auto& a, auto& b) {
			auto split = [](const std::string& s) { size_t n = s.find_last_not_of("0123456789") + 1; return std::make_pair(s.substr(0, n), n < s.size() ? atoi(s.c_str() + n) : -1); };
			return split(a.first) < split(b.first);
		});
		if (count == 0) continue;
		ImGui::SeparatorText(causes ? "What else tells it to do something" : "What else it sets off");
		for (auto& [text, others] : groups) {
			ImGui::PushID(causes);
			ImGui::PushID(text.c_str());
			ImGui::Bullet();
			ImGui::TextWrapped("%s", text.empty() ? "(no text)" : text.c_str());
			if (!causes && !text.starts_with("if ")) {
				ImGui::SameLine();
				if (ImGui::SmallButton("What happens?")) whatIf.ask(ui, *this, thing.object, text);
				ImGui::SetItemTooltip("Shows step by step what follows.");
			}
			const std::string key = (causes ? "to " : "off ") + text;
			const bool all = others.size() <= SHORT_LIST + 1 || m_unfolded.count(key);
			ImGui::Indent(28.0f);
			for (size_t i = 0; i < (all ? others.size() : SHORT_LIST); ++i) {
				ImGui::PushID((int)i);
				ImGui::TextDisabled(causes ? "by" : "in");
				ImGui::SameLine();
				const bool clicked = link(others[i]);
				ImGui::PopID();
				if (clicked) { ImGui::Unindent(28.0f); ImGui::PopID(); ImGui::PopID(); return; }
			}
			if (!all && ImGui::SmallButton(fmt::format("{} more", others.size() - SHORT_LIST).c_str()))
				m_unfolded.insert(key);
			ImGui::Unindent(28.0f);
			ImGui::PopID();
			ImGui::PopID();
		}
	}

	showSections(false);
	if (left) return;

	const auto settings = logic.settings(ui, index);
	auto table = [&](const char* name, bool known) {
		if (ImGui::BeginTable(name, 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable)) {
			for (size_t i = 0; i < settings.size() && !left; ++i)
				if (auto& s = settings[i]; s.known == known) {
					ImGui::PushID((int)i);
					ImGui::TableNextColumn();
					ImGui::TextWrapped("%s", s.name.c_str());
					cell(s.value, s.object, true);
					ImGui::PopID();
				}
			ImGui::EndTable();
		}
	};
	const size_t known = std::count_if(settings.begin(), settings.end(), [](auto& s) { return s.known; });
	if (known) {
		ImGui::SeparatorText("Settings");
		table("known", true);
	}
	if (!left && settings.size() > known && ImGui::CollapsingHeader(fmt::format("Not understood yet ({})###unknown", settings.size() - known).c_str()))
		table("unknown", false);
}

void MapWindow::updateLogic(EditorInterface& ui, bool periodic)
{
	if (logic.update(ui, periodic)) {
		m_dirty = true;
		levelLines.logicChanged();
		whatIf.logicChanged();
		m_renaming = logic.find(m_renaming) != -1 ? m_renaming : nullptr;
		for (uint32_t id : m_history.recent(200))
			if (logic.find((CKObject*)(uintptr_t)id) == -1)
				m_history.forget(id);
		std::erase_if(m_pinned, [&](CKObject* object) { return logic.find(object) == -1; });
		std::erase_if(m_trail, [&](CKObject* object) { return logic.find(object) == -1; });
		if (logic.find(m_root) == -1) {
			m_root = nullptr;
			m_steps.clear();
			m_opened.clear();
			m_shown.clear();
			m_anchor = nullptr;
			if (CKObject* object = selected())
				show(object);
		}
	}
}

void MapWindow::windows(EditorInterface& ui)
{
	if (m_levelLoads != ui.levelLoads) {
		// Everything points to objects of the old level
		m_levelLoads = ui.levelLoads;
		m_history = History();
		m_trail.clear();
		m_pinned.clear();
		m_everywhere = m_renaming = nullptr;
		m_nothing = false;
		triggers.forget();
		pointed.clear();
		restoreFloors(ui.kenv);	// the level file has holes below the hills
		if (const int walls = repairBarriers(ui))
			printf("Repaired the invisible wall of %d gates\n", walls);
		if (const int cameras = repairCameras(ui))
			printf("Removed %d leftover cameras\n", cameras);
		whatIf.levelChanged();
	}
	updateLogic(ui, showMap || showDetails || logicNeeded || triggers.show || whatIf.show || levelLines.show && selected());
	keys(ui);
	followOtherWindows(ui);
	levelLines.draw(ui, logic, selected(), pointed);
	pointed.clear();	// the windows find them again below
	whatIf.window(ui, *this);
	triggers.window(ui, *this);
	if (!showMap && !showDetails)
		return;
	if (m_dirty) {
		const size_t count = lines.size();
		layout();
		if (lines.size() != count)
			clickedLine = -1;
		m_dirty = false;
	}

	const ImVec2 screen = ImGui::GetMainViewport()->Size;
	const float detailsWidth = std::clamp(screen.x * 0.27f, 300.0f, 460.0f), detailsLeft = screen.x - detailsWidth - 5.0f;
	if (showMap) {
		ImGui::SetNextWindowPos({ 352.0f, 105.0f }, ImGuiCond_FirstUseEver);
		ImGui::SetNextWindowSize({ std::max(400.0f, detailsLeft - 357.0f), std::clamp(screen.y - 165.0f, 400.0f, 750.0f) }, ImGuiCond_FirstUseEver);
		if (m_changeSize) {
			const bool outside = m_screen[2] > 0.0f;
			const ImVec2 largePos = outside ? ImVec2(m_screen[0], m_screen[1]) : ImVec2(5.0f, 105.0f);
			const ImVec2 largeSize = outside ? ImVec2(m_screen[2], m_screen[3]) : ImVec2(detailsLeft - 10.0f, screen.y - 145.0f);
			ImGui::SetNextWindowPos(m_large ? largePos : ImVec2(m_normal[0], m_normal[1]));
			ImGui::SetNextWindowSize(m_large ? largeSize : ImVec2(m_normal[2], m_normal[3]));
			m_changeSize = false;
			m_center = true;
		}
		if (ImGui::Begin("Logic map", &showMap, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
			if (!m_large) {
				const ImVec2 at = ImGui::GetWindowPos(), size = ImGui::GetWindowSize();
				m_normal[0] = at.x; m_normal[1] = at.y; m_normal[2] = size.x; m_normal[3] = size.y;
			}
			m_screen[2] = 0.0f;
			if (ImGui::GetWindowViewport() != ImGui::GetMainViewport())
				if (const ImGuiPlatformMonitor* monitor = ImGui::GetViewportPlatformMonitor(ImGui::GetWindowViewport())) {
					m_screen[0] = monitor->WorkPos.x; m_screen[1] = monitor->WorkPos.y; m_screen[2] = monitor->WorkSize.x; m_screen[3] = monitor->WorkSize.y;
				}
			controls(ui);
			if (m_dirty) { layout(); m_dirty = false; }
			canvas(ui);
		}
		ImGui::End();
	}
	if (showDetails) {
		ImGui::SetNextWindowPos({ detailsLeft, 105.0f }, ImGuiCond_FirstUseEver);
		ImGui::SetNextWindowSize({ detailsWidth, 570.0f }, ImGuiCond_FirstUseEver);
		if (ImGui::Begin("Details", &showDetails))
			details(ui);
		ImGui::End();
	}
}

void MapWindow::changeRule(EditorInterface& ui, CKTrigger* rule)
{
	logic.changed();
	updateLogic(ui);
	forgetOldName(rule);
	triggers.open(rule);
}

void MapWindow::thingsRemoved(EditorInterface& ui)
{
	pointed.clear();
	m_everywhere = nullptr;
	m_anchor = nullptr;
	m_leaving.clear();
	whatIf.levelChanged();	// it may show an event of a removed thing
	triggers.forget();
	logic.changed();
	updateLogic(ui);
	std::erase_if(m_steps, [&](const Step& step) { return logic.find(step.object) == -1 || step.only && logic.find(step.only) == -1; });
	std::erase_if(m_opened, [&](const CKObject* object) { return logic.find(object) == -1; });
}
