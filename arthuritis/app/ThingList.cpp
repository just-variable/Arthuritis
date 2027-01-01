#define NOMINMAX
#include "ThingList.h"
#include "Names.h"

#include "EditorInterface.h"
#include "EditorUI/EnglishNames.h"
#include "KEnvironment.h"
#include "CoreClasses/CKLogic.h"
#include "CoreClasses/CKHook.h"
#include "CoreClasses/CKNode.h"

#include <imgui/imgui.h>
#include <imgui/imgui_internal.h>
#include <fmt/format.h>

#include <algorithm>
#include <numeric>
#include <tuple>

using namespace EditorUI;
using namespace arthuritis;

static const char* g_categoryNames[CATEGORY_COUNT] = {
	"Doors and bridges", "Plates and switches", "Platforms and obstacles", "Breakable things", "Heroes and mounts", "Characters and enemies", "Cutscenes", "Dialogues",
	"Sounds and music", "Cameras", "Areas", "Triggers", "Timers and counters", "Effects", "Level and progress", "Other", "Steps of cutscenes", "Internal parts"
};

// Names only where the type list has none
const std::vector<TypeInfo> arthuritis::targetTypes = {
	{ 2, 101, DOORS }, { 2, 56, DOORS }, { 2, 45, DOORS },
	{ 2, 21, SWITCHES }, { 2, 13, SWITCHES }, { 2, 17, SWITCHES }, { 2, 68, SWITCHES }, { 2, 58, SWITCHES }, { 2, 104, SWITCHES }, { 2, 8, SWITCHES }, { 2, 4, SWITCHES }, { 2, 3, SWITCHES },
	{ 2, 233, PLATFORMS }, { 2, 16, PLATFORMS }, { 2, 42, PLATFORMS }, { 2, 86, PLATFORMS }, { 4, 20, PLATFORMS }, { 2, 256, PLATFORMS }, { 2, 29, PLATFORMS }, { 2, 38, PLATFORMS }, { 2, 33, PLATFORMS }, { 2, 83, PLATFORMS },
	{ 2, 102, BREAKABLES }, { 2, 79, BREAKABLES }, { 2, 73, BREAKABLES },
	{ 4, 5, HEROES }, { 2, 10, HEROES }, { 2, 11, HEROES }, { 2, 40, HEROES }, { 2, 34, HEROES },
	{ 2, 208, CHARACTERS }, { 4, 24, CHARACTERS }, { 4, 94, CHARACTERS }, { 4, 95, CHARACTERS }, { 2, 28, CHARACTERS }, { 2, 26, CHARACTERS }, { 2, 64, CHARACTERS }, { 2, 30, CHARACTERS },
	{ 2, 63, CHARACTERS }, { 2, 65, CHARACTERS }, { 2, 66, CHARACTERS }, { 2, 74, CHARACTERS }, { 2, 92, CHARACTERS }, { 2, 37, CHARACTERS }, { 2, 91, CHARACTERS },
	{ 12, 37, CUTSCENES, "Cutscene" }, { 8, 1, STEPS, "Cutscene step: wait for all" }, { 8, 3, STEPS, "Cutscene step: animation" }, { 8, 5, STEPS, "Cutscene step: walk a path" },
	{ 8, 7, STEPS, "Cutscene step: group" }, { 8, 20, STEPS, "Cutscene step: dialogue" }, { 8, 23, STEPS, "Cutscene step: camera" }, { 8, 25, STEPS, "Cutscene step: send event" },
	{ 8, 28, STEPS, "Cutscene step: sound" }, { 8, 29, STEPS, "Cutscene step: pause" }, { 8, 30, STEPS, "Cutscene step: teleport" }, { 8, 31, STEPS, "Cutscene step: end" }, { 8, 36, STEPS, "Cutscene step: lock or unlock" },
	{ 12, 61, DIALOGUES, "Dialogue" }, { 1, 10, DIALOGUES, "All dialogues" },
	{ 12, 187, SOUNDS, "Music" }, { 12, 171, SOUNDS, "Sound" }, { 12, 189, SOUNDS, "Music area" }, { 1, 20, SOUNDS, "All music" },
	{ 12, 8, CAMERAS, "Camera area" }, { 7, 10, CAMERAS, "Camera on a track" }, { 2, 22, CAMERAS }, { 1, 3, CAMERAS, "Main camera" },
	{ 12, 160, AREAS, "Detector" }, { 12, 156, AREAS, "Simple detector" }, { 12, 2, AREAS, "Path for characters" }, { 12, 18, AREAS, "Ground" },
	{ 12, 163, RULES, "Group of triggers" },
	{ 12, 135, TIMERS, "Timer" }, { 12, 136, TIMERS, "Counter" },
	{ 12, 106, EFFECTS }, { 12, 131, EFFECTS, "Particle settings" }, { 2, 251, EFFECTS }, { 12, 10, EFFECTS }, { 12, 153, EFFECTS }, { 12, 92, EFFECTS }, { 12, 60, EFFECTS }, { 12, 104, EFFECTS }, { 2, 48, EFFECTS },
	{ 12, 26, LEVEL, "Mission" }, { 12, 35, LEVEL }, { 12, 4, LEVEL, "Sector" }, { 12, 22, LEVEL }, { 2, 55, LEVEL }, { 4, 15, LEVEL }, { 2, 100, LEVEL },
	{ 2, 61, OTHER },
};

const std::vector<TypeInfo> arthuritis::valueTypes = {
	{ 11, 3, OTHER, "3D object" }, { 11, 21, OTHER, "Animated 3D object" }, { 12, 214, OTHER, "Type 12,214" }, { 12, 11, OTHER, "Curve" }, { 2, 231, OTHER },
};

// Other words that somebody could search for. Each line: a word in names, and what it also stands for
static std::string otherWords(const std::string& text)
{
	static const char* const words[][2] = {
		{ "grille", "gate" }, { "grate", "gate" }, { "porte", "gate" }, { "dalle", "plate flagstone button" }, { "slab", "plate flagstone button" },
		{ "cine", "cutscene scene" }, { "zik", "music" }, { "sas", "airlock" }, { "ascenseur", "elevator lift" }, { "coffre", "chest" }, { "levier", "lever" },
		{ "ennemi", "enemy" }, { "squad", "enemies" }, { "pont", "bridge" }, { "bouton", "button" }, { "sekens", "dialogue voice" }, { "caisse", "crate box" },
		{ "pressure plate", "flagstone slab button" }, { "door", "gate" },
	};
	std::string lower = text, result;
	for (char& c : lower)
		if (c >= 'A' && c <= 'Z') c += 32;
	for (auto& [word, others] : words)
		if (lower.find(word) != lower.npos)
			result += std::string(" ") + others;
	return result;
}

ClassId arthuritis::classOf(CKObject* object)
{
	return { object->getClassCategory(), object->getClassID() };
}

const TypeInfo* arthuritis::findType(ClassId id)
{
	static const TypeInfo rule{ 12, 142, RULES, "Trigger" };	// never a target
	if (id == ClassId{ 12, 142 })
		return &rule;
	for (auto* list : { &targetTypes, &valueTypes })
		for (auto& t : *list)
			if (t.category == id.first && t.id == id.second) return &t;
	return nullptr;
}

std::string arthuritis::typeText(const KEnvironment& kenv, CKObject* object)
{
	if (const TypeInfo* info = findType(classOf(object)); info && info->name)
		return info->name;
	if (const char* name = EnglishNames::typeName(kenv, object))
		return name;
	if (dynamic_cast<CKUnknown*>(object))
		return fmt::format("Type {},{}", object->getClassCategory(), object->getClassID());
	return object->getClassName();
}

std::string arthuritis::nameText(const KEnvironment& kenv, CKObject* object)
{
	if (const std::string& name = names().of(object); !name.empty())
		return name;
	const std::string original = EnglishNames::withoutPath(kenv.getObjectName(object));
	std::string name = shortenName(cleanName(original), Names::MAX_CHARS);
	return !name.empty() ? name : !original.empty() ? original : "(no name)";
}

int arthuritis::sectorOfThing(EditorInterface& ui, CKObject* object)
{
	if (!object)
		return 0;
	// 1: the code in front of its name
	const std::string name = ui.kenv.getObjectName(object);
	if (int sector = sectorOfName(EnglishNames::withoutPath(name.c_str())))
		return sector;
	// 2: where its 3D object is
	if (CKHook* hook = object->dyncast<CKHook>(); hook && hook->node.bound && hook->node.get())
		if (int sector = ui.sectorOfNode(hook->node.get()); sector > 0)
			return sector;
	if (CKSceneNode* node = object->dyncast<CKSceneNode>())
		if (int sector = ui.sectorOfNode(node); sector > 0)
			return sector;
	// 3: the folder it is in, such as "(/S00_Domaine racine/S01_Secteur_01/...)"
	int result = 0;
	if (const size_t path = name.find("(/"); path != name.npos)
		for (size_t p = path + 1; p != name.npos && result == 0; p = name.find('/', p + 1))
			result = sectorOfName(name.substr(p + 1, name.find('/', p + 1) - p - 1));
	return result;
}

bool arthuritis::placeOfThing(CKObject* object, Vector3& place)
{
	if (CKHook* hook = object->dyncast<CKHook>()) {
		if (!hook->node.bound || !hook->node.get())
			return false;
		place = hook->node->getGlobalMatrix().getTranslationVector();
		return true;
	}
	if (CKSceneNode* node = object->dyncast<CKSceneNode>()) {
		place = node->getGlobalMatrix().getTranslationVector();
		return true;
	}
	if (CKDetectorBase* detector = object->dyncast<CKDetectorBase>(); detector && detector->dbGeometry.get()) {
		auto& shape = detector->dbGeometry->mgShape;
		if (auto* box = std::get_if<AABoundingBox>(&shape)) place = (box->highCorner + box->lowCorner) * 0.5f;
		else if (auto* sphere = std::get_if<BoundingSphere>(&shape)) place = sphere->center;
		else if (auto* rectangle = std::get_if<AARectangle>(&shape)) place = rectangle->center;
		else return false;
		return true;
	}
	return false;
}

void ThingList::collect(EditorInterface& ui, const std::vector<CKObject*>& objects)
{
	auto& kenv = ui.kenv;
	struct Entry { Item item; std::string name, type; };
	std::vector<Entry> entries;
	entries.reserve(objects.size());
	for (CKObject* object : objects) {
		const TypeInfo* info = findType(classOf(object));
		const Category group = info ? info->group : object->getClassCategory() == 2 || object->getClassCategory() == 4 ? OTHER : object->getClassCategory() == 8 ? STEPS : INTERNAL;
		entries.push_back({ { object, group, sectorOfThing(ui, object) }, nameText(kenv, object), typeText(kenv, object) });
	}
	std::stable_sort(entries.begin(), entries.end(), [](auto& a, auto& b) { return std::tie(a.item.category, a.type, a.name) < std::tie(b.item.category, b.type, b.name); });
	items.clear();
	m_texts.clear();
	m_types.clear();
	found.clear();
	shown.clear();
	for (auto& e : entries) {
		CKObject* object = e.item.object;
		items.push_back(e.item);
		const std::string original = EnglishNames::withoutPath(kenv.getObjectName(object)) + " " + names().full(object);
		m_texts.push_back({ names().isOwn(object) ? e.name : "", e.name, e.type + otherWords(e.type) + " " + g_categoryNames[e.item.category], original + otherWords(original) });
		m_types.push_back(std::move(e.type));
	}
}

void ThingList::show()
{
	shown.clear();
	for (int i : found)
		if (category == -1 || items[i].category == category)
			shown.push_back(i);
}

void ThingList::filter(const std::function<bool(const Item&)>& keep)
{
	found = search(m_texts, query, (int)items.size());
	std::erase_if(found, [&](int i) { return !keep(items[i]); });
	// Thousands of small steps with names such as "Start music" would hide the real music
	std::stable_partition(found.begin(), found.end(), [&](int i) { return items[i].category < STEPS; });
	std::fill(std::begin(m_counts), std::end(m_counts), 0);
	for (int i : found)
		++m_counts[items[i].category];
	show();
	m_cursor = 0;
	m_scrollUp = true;
}

void ThingList::sortByDistance()
{
	std::stable_sort(found.begin(), found.end(), [&](int a, int b) { return items[a].distance < items[b].distance; });
	show();
}

bool ThingList::drawSearch(const char* hint)
{
	if (focusSearch) ImGui::SetKeyboardFocusHere();
	focusSearch = false;
	ImGui::SetNextItemWidth(-1.0f);
	const bool changed = ImGui::InputTextWithHint("##search", hint, query, sizeof(query));
	if (replaceSearch && ImGui::IsItemActive())
		if (ImGuiInputTextState* state = ImGui::GetInputTextState(ImGui::GetItemID())) {
			state->SelectAll();
			replaceSearch = false;
		}
	m_typing = ImGui::IsItemActive() || ImGui::IsItemDeactivated();
	return changed;
}

bool ThingList::drawCategories()
{
	bool changed = false;
	ImGui::BeginChild("categories", { 225.0f, 0.0f }, ImGuiChildFlags_Borders);
	auto line = [&](const char* name, int index, int count) {
		ImGui::BeginDisabled(count == 0 && index != category);
		if (ImGui::Selectable(fmt::format("{}###cat{}", name, index).c_str(), category == index)) {
			category = index;
			focusSearch = changed = true;
		}
		const std::string number = std::to_string(count);
		ImGui::SameLine(ImGui::GetContentRegionMax().x - ImGui::CalcTextSize(number.c_str()).x);
		ImGui::TextDisabled("%s", number.c_str());
		ImGui::EndDisabled();
	};
	line("All", -1, (int)found.size());
	for (int i = 0; i < CATEGORY_COUNT; ++i)
		if (m_counts[i] || i == category || std::any_of(items.begin(), items.end(), [&](const Item& item) { return item.category == i; }))
			line(g_categoryNames[i], i, m_counts[i]);
	ImGui::EndChild();
	return changed;
}

bool ThingList::drawRow(EditorInterface& ui, int index, bool marked, bool withDistance)
{
	const Item& item = items[index];
	ImGui::TableNextRow();
	ImGui::TableNextColumn();
	ImGui::PushID(item.object);
	const bool clicked = ImGui::Selectable(m_texts[index].shortName.c_str(), marked, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick);
	if (ImGui::IsItemHovered())
		ImGui::SetTooltip("%s\n%s", EnglishNames::withoutPath(ui.kenv.getObjectName(item.object)).c_str(), names().full(item.object).c_str());
	ImGui::PopID();
	ImGui::TableNextColumn();
	ImGui::TextDisabled("%s", m_types[index].c_str());
	ImGui::TableNextColumn();
	if (item.sector) ImGui::TextDisabled("%d", item.sector);
	if (withDistance) {
		ImGui::TableNextColumn();
		if (item.distance >= 0.0f) ImGui::TextDisabled("%.0f", item.distance);
	}
	return clicked;
}

static void setupColumns(bool withDistance)
{
	ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch, 1.2f);
	ImGui::TableSetupColumn("What it is", ImGuiTableColumnFlags_WidthStretch, 1.0f);
	ImGui::TableSetupColumn("Sector", ImGuiTableColumnFlags_WidthFixed, 45.0f);
	if (withDistance) ImGui::TableSetupColumn("Distance", ImGuiTableColumnFlags_WidthFixed, 60.0f);
}

int ThingList::drawRows(EditorInterface& ui, const char* id, const std::vector<int>& rows, CKObject* current)
{
	int clicked = -1;
	if (ImGui::BeginTable(id, 3)) {
		setupColumns(false);
		for (int i : rows)
			if (drawRow(ui, i, items[i].object == current, false)) clicked = i;
		ImGui::EndTable();
	}
	return clicked;
}

int ThingList::drawTable(EditorInterface& ui, CKObject* current, bool withDistance)
{
	const int count = (int)shown.size();
	int clicked = -1;
	bool cursorMoved = false;
	if (count == 0) {
		ImGui::TextDisabled("Nothing found here.");
		if (category != -1 && !found.empty() && ImGui::Button(fmt::format("Show {} results in other categories", found.size()).c_str())) {
			category = -1;
			show();
		}
		return -1;
	}
	if (m_typing) {
		if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) m_cursor = std::min(m_cursor + 1, count - 1), cursorMoved = true;
		if (ImGui::IsKeyPressed(ImGuiKey_UpArrow)) m_cursor = std::max(m_cursor - 1, 0), cursorMoved = true;
		if (query[0] && (ImGui::IsKeyPressed(ImGuiKey_Enter, false) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false)))
			clicked = shown[std::min(m_cursor, count - 1)];
	}
	if (ImGui::BeginTable("list", withDistance ? 4 : 3, ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg)) {
		setupColumns(withDistance);
		ImGui::TableSetupScrollFreeze(0, 1);
		ImGui::TableHeadersRow();
		if (m_scrollUp) ImGui::SetScrollY(0.0f);
		m_scrollUp = false;
		ImGuiListClipper clipper;
		clipper.Begin(count);
		if (cursorMoved) clipper.IncludeItemByIndex(m_cursor);
		while (clipper.Step())
			for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
				const int index = shown[i];
				if (drawRow(ui, index, items[index].object == current || query[0] && i == m_cursor, withDistance)) {
					clicked = index;
					m_cursor = i;
				}
				if (cursorMoved && i == m_cursor) ImGui::SetScrollHereY();
			}
		ImGui::EndTable();
	}
	return clicked;
}
