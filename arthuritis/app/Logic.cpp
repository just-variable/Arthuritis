#include "Logic.h"
#include "SquadWords.h"
#include "AddThings.h"
#include "Fences.h"
#include "Terrain.h"
#include "Names.h"
#include "Describe.h"
#include "RuleEditor.h"

#include "EditorInterface.h"
#include "EditorUI/EnglishNames.h"
#include "KEnvironment.h"
#include "CKUtils.h"
#include "Events.h"
#include "CoreClasses/CKCamera.h"
#include "CoreClasses/CKCinematicNode.h"
#include "CoreClasses/CKComponent.h"
#include "CoreClasses/CKGroup.h"
#include "CoreClasses/CKHook.h"
#include "CoreClasses/CKLogic.h"
#include "CoreClasses/CKNode.h"

#include <unordered_set>
#include <SDL2/SDL_timer.h>
#include <fmt/format.h>
#include <nlohmann/json.hpp>

#include <cctype>
#include <cstring>
#include <tuple>

using namespace arthuritis;
using EditorUI::EditorInterface;
namespace EnglishNames = EditorUI::EnglishNames;

const char* arthuritis::kindName(Kind kind)
{
	static const char* names[] = { "Object", "Trigger", "Group of triggers", "Group", "Scene", "Dialogue", "Sound", "Timer or counter", "Detector", "Camera", "Effect", "Other" };
	return names[(int)kind];
}

uint32_t arthuritis::kindColor(Kind kind)
{
	// 0xAABBGGRR
	static const uint32_t colors[] = { 0xFFE0A040, 0xFF50B050, 0xFF3C7C3C, 0xFFB07830, 0xFFC060C0, 0xFFD080A0, 0xFF40A0E0, 0xFF40C8D8, 0xFF5060E0, 0xFFB0B060, 0xFF9090D0, 0xFF909090 };
	return colors[(int)kind];
}

namespace {
	struct TypeInfo { int category, id; Kind kind; const char* name; };
	// Types that have no entry in Types_Arthur.tsv, or that need another kind than "Other"
	const TypeInfo g_types[] = {
		{ 12, 142, Kind::Rule, "Trigger" }, { 12, 163, Kind::RuleGroup, "Group of triggers" },
		{ 12, 37, Kind::Scene, "Scene" }, { 12, 61, Kind::Dialogue, "Dialogue" },
		{ 12, 171, Kind::Sound, "Sound" }, { 12, 187, Kind::Sound, "Music" },
		{ 12, 135, Kind::Timer, "Timer" }, { 12, 136, Kind::Timer, "Counter" },
		{ 12, 160, Kind::Detector, "Detector" }, { 12, 189, Kind::Detector, "Music area" },
		{ 12, 8, Kind::Camera, "Camera area" }, { 1, 3, Kind::Camera, "Camera service" },
		{ 12, 2, Kind::Other, "Path for characters" }, { 12, 4, Kind::Other, "Sector" }, { 12, 23, Kind::Other, "Movement path" },
		{ 12, 10, Kind::Effect, nullptr }, { 12, 60, Kind::Effect, nullptr }, { 12, 92, Kind::Effect, nullptr }, { 12, 104, Kind::Effect, nullptr },
		{ 12, 106, Kind::Effect, nullptr }, { 12, 153, Kind::Effect, nullptr }, { 12, 26, Kind::Other, "Mission" },
	};

	const TypeInfo* findType(CKObject* object)
	{
		for (auto& t : g_types)
			if (t.category == object->getClassCategory() && t.id == object->getClassID())
				return &t;
		return nullptr;
	}

	Kind kindOf(CKObject* object)
	{
		if (auto* t = findType(object))
			return t->kind;
		switch (object->getClassCategory()) {
		case 2: return Kind::Object;
		case 4: return Kind::Group;
		case 7: return Kind::Camera;
		case 8: return Kind::Scene;
		}
		return Kind::Other;
	}

	std::string lowerFirst(std::string s)
	{
		if (s.size() > 1 && std::isupper((unsigned char)s[0]) && !std::isupper((unsigned char)s[1]))
			s[0] = (char)std::tolower((unsigned char)s[0]);
		return s;
	}

	// "Name of the object :: what happened (path)" -> "what happened"
	std::string eventText(const KEnvironment& kenv, CKComparedData* data, bool english)
	{
		// States have the same names as in "Add condition"
		if (auto* state = std::get_if<CKComparedData::CmpDataObjectProperty>(&data->cmpdatValue); state && english && data->getDataType() == 0)
			for (auto& known : statesOf(state->cmpdatT0Ref.get()))
				if (known.first == state->cmpdatT0Unk1 && known.second == state->cmpdatT0Unk2) return known.english;
		std::string s = english ? EnglishNames::translate(kenv, kenv.getObjectName(data)) : std::string();
		if (s.empty())
			s = EnglishNames::withoutPath(kenv.getObjectName(data));
		if (size_t sep = s.find(" :: "); sep != s.npos)
			s.erase(0, sep + 4);
		return lowerFirst(cleanName(s));
	}

	std::string constantText(const KEnvironment& kenv, CKComparedData* data)
	{
		if (auto* c = std::get_if<CKComparedData::CmpDataConstant>(&data->cmpdatValue)) {
			if (data->getDataType() == 1) {
				if (auto* b = std::get_if<uint8_t>(&c->value)) return *b ? "yes" : "no";
				if (auto* i = std::get_if<uint32_t>(&c->value)) return std::to_string((int32_t)*i);
				if (auto* f = std::get_if<float>(&c->value)) return fmt::format("{:g}", *f);
			}
		}
		return eventText(kenv, data, true);
	}

	// "released", "value is 0", "not finished"
	std::string comparisonText(const KEnvironment& kenv, CKComparator* cmp, CKObject* subject)
	{
		static const char* words[6] = { "at most", "less than", "at least", "more than", "is", "is not" };
		CKComparedData *left = cmp->leftCmpData.get(), *right = cmp->rightCmpData.get();
		if (!left || !right)
			return "(incomplete)";
		const unsigned int op = cmp->condNodeType >> 1;
		const std::string what = eventWord(subject, eventText(kenv, left, true)), value = constantText(kenv, right);
		if (op == 4 && value == "yes" || op == 5 && value == "no") return what;
		if (op == 4 && value == "no" || op == 5 && value == "yes") return "not " + what;
		return what + " " + (op < 6 ? words[op] : "?") + " " + value;
	}

	std::string inBrackets(const std::string& text) { return text.empty() ? "" : " (" + text + ")"; }

	std::string actionText(EditorInterface& ui, CKTrigger::Action& act, CKObject* target)
	{
		const nlohmann::json* js = target ? ui.g_encyclo.getEventJson(target->getClassHierarchy(), act.event) : nullptr;
		std::string s = js ? js->value<std::string>("name", "") : "";
		if (s.empty())
			return fmt::format("command {:04X}", act.event);
		if (size_t p = s.find(" (probably)"); p != s.npos)
			s.replace(p, 11, "?");
		s = lowerFirst(s);
		// "show (1) or hide (0)?" with the value 1 -> "show"
		if (std::string yes, no; onOffWords(js->value<std::string>("name", ""), yes, no)) {
			int value = -1;
			if (auto* v = std::get_if<uint32_t>(&act.value)) value = (int)*v;
			else if (auto* v = std::get_if<uint8_t>(&act.value)) value = *v;
			if (value == 0 || value == 1) return lowerFirst(value ? yes : no);
		}
		if (auto* i = std::get_if<uint32_t>(&act.value); i && (*i != 0 || js->contains("parameter"))) s += " " + std::to_string((int32_t)*i) + inBrackets(squadChoice(ui.kenv, target, act.event, (int)*i));
		else if (auto* f = std::get_if<float>(&act.value)) s += fmt::format(" {:g}", *f);
		else if (auto* b = std::get_if<uint8_t>(&act.value); b && js->contains("parameter")) s += *b ? " (yes)" : " (no)";
		return s;
	}

	// Runs through the members of an object, for all types that can list them
	template <class T, class... Rest> bool reflectAny(MemberListener& ml, KEnvironment& kenv, CKObject* object)
	{
		if (T* t = object->dyncast<T>()) {
			t->virtualReflectMembers(ml, &kenv);
			return true;
		}
		if constexpr (sizeof...(Rest) > 0)
			return reflectAny<Rest...>(ml, kenv, object);
		return false;
	}
	bool reflectObject(MemberListener& ml, KEnvironment& kenv, CKObject* object)
	{
		return reflectAny<CKHook, CKGroup, CKComponent, CKCameraBase, CKCinematicNode, CKReflectableLogic>(ml, kenv, object);
	}

	struct EventCollector : MemberListener {
		std::vector<std::pair<const CKComparedData*, std::string>> events;	// with the name of the slot
		int unnamed = 0;
		void take(EventNode& node, const std::string& slot) { for (auto& d : node.enx2.datas) if (d.get()) events.push_back({ d.get(), slot }); }
		void reflect(uint8_t& ref, const char* name) override {}
		void reflect(uint16_t& ref, const char* name) override {}
		void reflect(uint32_t& ref, const char* name) override {}
		void reflect(float& ref, const char* name) override {}
		void reflectAnyRef(kanyobjref& ref, int clfid, const char* name) override {}
		void reflect(Vector3& ref, const char* name) override {}
		void reflect(MarkerIndex& ref, const char* name) override {}
		void reflect(std::string& ref, const char* name) override {}
		void reflect(EventNode& ref, const char* name, CKObject* user) override { take(ref, name && *name ? name : "event " + std::to_string(unnamed)); ++unnamed; }
	};

	struct SettingCollector : MemberListener {
		EditorInterface& ui;
		CKObject* object;
		const nlohmann::json* properties;
		std::vector<Logic::Setting> settings;
		std::vector<std::string> unusedEvents;
		SettingCollector(EditorInterface& ui, CKObject* object, const nlohmann::json* properties) : ui(ui), object(object), properties(properties) {}
		void put(const char* name, std::string value, CKObject* target = nullptr)
		{
			if (auto* info = settingInfo(object, name)) {
				if (info->format == "yesno") value = value == "0" ? "no" : "yes";
				else if (info->format == "seconds") value += " s";
				settings.push_back({ info->name, std::move(value), true, target });
				return;
			}
			if (properties)
				if (auto it = properties->find(name); it != properties->end()) {
					settings.push_back({ it->is_string() ? it->get<std::string>() : it->is_object() ? it->value<std::string>("name", name) : name, std::move(value), true, target });
					return;
				}
			settings.push_back({ name, std::move(value), false, target });
		}
		void reflect(uint8_t& ref, const char* name) override { put(name, std::to_string(ref)); }
		void reflect(uint16_t& ref, const char* name) override { put(name, std::to_string(ref)); }
		void reflect(uint32_t& ref, const char* name) override { put(name, std::to_string((int32_t)ref)); }
		void reflect(float& ref, const char* name) override { put(name, fmt::format("{:g}", ref)); }
		void reflectAnyRef(kanyobjref& ref, int clfid, const char* name) override { put(name, nameOfAny(ui, ref.get()), ref.get()); }
		void reflect(Vector3& ref, const char* name) override { put(name, fmt::format("{:g}, {:g}, {:g}", ref.x, ref.y, ref.z)); }
		void reflect(MarkerIndex& ref, const char* name) override {}
		void reflect(std::string& ref, const char* name) override { put(name, ref); }
		// Used events are shown as "sets off"
		void reflect(EventNode& ref, const char* name, CKObject* user) override
		{
			if (!properties || std::any_of(ref.enx2.datas.begin(), ref.enx2.datas.end(), [](auto& d) { return d.get(); }))
				return;
			if (auto it = properties->find(name); it != properties->end())
				unusedEvents.push_back(it->is_string() ? it->get<std::string>() : it->is_object() ? it->value<std::string>("name", name) : name);
		}
	};
}

int Logic::find(const CKObject* object) const
{
	auto it = indices.find(object);
	return it != indices.end() ? it->second : -1;
}

int Logic::add(EditorInterface& ui, CKObject* object)
{
	if (!object)
		return -1;
	// A step of a scene stands for its scene
	if (CKCinematicNode* step = object->dyncast<CKCinematicNode>())
		if (step->cnScene.get())
			object = step->cnScene.get();
	auto [it, isNew] = indices.try_emplace(object, (int)things.size());
	if (isNew) {
		auto& kenv = ui.kenv;
		Thing t;
		t.object = object;
		t.kind = kindOf(object);
		t.original = EnglishNames::withoutPath(kenv.getObjectName(object));
		t.french = names().get(object, true);
		t.english = names().get(object, false);
		t.full = names().full(object);
		const TypeInfo* info = findType(object);
		const char* type = info && info->name ? info->name : EnglishNames::typeName(kenv, object);
		t.type = type ? type : object->getClassName();
		t.sector = sectorOfName(t.original);
		if (CKSceneNode* node = object->dyncast<CKSceneNode>()) {	// models have no names of their own in the lists
			std::tie(t.english, t.french) = sceneryName(kenv, node);
			t.type = isTerrain(kenv, node) ? "Ground" : isFenceKind(sceneryKind(kenv, node)) ? "Fence or barrier" : "Scenery";
			t.sector = std::max(0, ui.sectorOfNode(node));
		}
		if (t.french.empty())
			t.french = shortenName(cleanName(t.original), Names::MAX_CHARS);
		if (t.french.empty())
			t.french = t.type;
		things.push_back(std::move(t));
	}
	return it->second;
}

// Which object sends an event? The object holds a list of (12,141) objects for each of its events
void Logic::findOwners(EditorInterface& ui)
{
	auto& kenv = ui.kenv;
	m_owners.clear();
	auto& all = kenv.levelObjects.getClassType<CKComparedData>().objects;
	auto search = [&](CKObject* object) {
		EventCollector collector;
		reflectObject(collector, kenv, object);
		if (CKCinematicScene* scene = object->dyncast<CKCinematicScene>())
			for (auto [node, slot] : { std::pair(&scene->onSceneEnded, "ended"), std::pair(&scene->ogOnSceneStart, "started"), std::pair(&scene->spyroOnSceneSkipped, "skipped") })
				collector.take(*node, slot);
		if (CKFlaggedPath* path = object->dyncast<CKFlaggedPath>())
			for (size_t i = 0; i < path->pntEvents.size(); ++i)
				collector.take(path->pntEvents[i], "point " + std::to_string(i));
		if (CKSector* sector = object->dyncast<CKSector>())
			for (auto [node, slot] : { std::pair(&sector->evt1, "evt1"), std::pair(&sector->evt2, "evt2") })
				collector.take(*node, slot);
		// Types that are not decoded yet: look for ids of events in the raw data
		std::span<const uint8_t> raw = object->getUndecodedData();
		if (auto* unknown = dynamic_cast<CKUnknown*>(object))
			raw = unknown->mem;
		for (size_t i = 0; i + 4 <= raw.size(); ++i) {
			uint32_t id;
			memcpy(&id, raw.data() + i, 4);
			if ((id & 0x1FFFF) == (uint32_t)CKComparedData::FULL_ID && (id >> 17) < all.size()) {
				CKComparedData* data = all[id >> 17]->cast<CKComparedData>();
				collector.events.push_back({ data, "~" + eventText(kenv, data, false) });	// the slot is not known, but rules for the same event use the same words
			}
		}
		for (auto& [event, slot] : collector.events)
			m_owners.try_emplace(event, EventSource{ object, slot });
	};
	for (int category : { 2, 4, 8, 12, 9, 13 })
		for (auto& type : kenv.levelObjects.categories[category].type)
			for (CKObject* object : type.objects)
				if (!object->isSubclassOf<CKComparedData>() && !object->isSubclassOf<CKConditionNode>() && !object->isSubclassOf<CKTrigger>())
					search(object);
}

const Logic::EventSource* Logic::sourceOf(const CKComparedData* data) const
{
	auto it = m_owners.find(data);
	return it != m_owners.end() ? &it->second : nullptr;
}

CKObject* Logic::subject(CKComparedData* data) const
{
	if (!data)
		return nullptr;
	if (auto* prop = std::get_if<CKComparedData::CmpDataObjectProperty>(&data->cmpdatValue))
		return prop->cmpdatT0Ref.get();
	if (std::holds_alternative<CKComparedData::CmpDataEventNode>(data->cmpdatValue)) {
		auto it = m_owners.find(data);
		return it != m_owners.end() ? it->second.owner : nullptr;
	}
	return nullptr;
}

void Logic::conditionLinks(EditorInterface& ui, CKConditionNode* node, int rule)
{
	if (!node)
		return;
	if (CKCombiner* comb = node->dyncast<CKCombiner>()) {
		for (auto& child : comb->condNodeChildren)
			conditionLinks(ui, child.get(), rule);
	}
	else if (CKComparator* cmp = node->dyncast<CKComparator>()) {
		CKComparedData* left = cmp->leftCmpData.get();
		if (left && std::holds_alternative<CKComparedData::CmpDataEventNode>(left->cmpdatValue)) {
			++eventsTotal;
			if (subject(left)) ++eventsWithOwner;
			else withoutOwner.push_back(left);
		}
		if (int from = add(ui, subject(left)); from != -1) {
			const bool isEvent = std::holds_alternative<CKComparedData::CmpDataEventNode>(left->cmpdatValue);
			links.push_back({ from, rule, (isEvent ? "" : "if ") + comparisonText(ui.kenv, cmp, subject(left)) });
		}
	}
}

void Logic::build(EditorInterface& ui)
{
	auto& kenv = ui.kenv;
	things.clear();
	links.clear();
	indices.clear();
	eventsTotal = eventsWithOwner = 0;
	withoutOwner.clear();
	for (int category : { CKHook::CATEGORY, CKGroup::CATEGORY })
		for (auto& type : kenv.levelObjects.categories[category].type)
			for (CKObject* object : type.objects)
				add(ui, object);
	for (CKObject* object : kenv.levelObjects.getClassType<CKTrigger>().objects) {
		CKTrigger* trigger = object->cast<CKTrigger>();
		const int rule = add(ui, trigger);
		conditionLinks(ui, trigger->condition.get(), rule);
		for (auto& act : trigger->actions) {
			CKObject* target = act.target.bound ? act.target.get() : nullptr;
			if (int to = add(ui, target); to != -1)
				links.push_back({ rule, to, actionText(ui, act, target) });
		}
	}
	for (CKObject* object : m_included)
		add(ui, object);
}

int Logic::include(EditorInterface& ui, CKObject* object)
{
	if (int index = find(object); index != -1)
		return index;
	m_included.push_back(object);
	return add(ui, object);
}

bool Logic::update(EditorInterface& ui, bool periodic)
{
	// Loading a level, or adding and removing objects, changes the lists
	size_t signature = 0;
	for (auto& category : ui.kenv.levelObjects.categories)
		for (auto& type : category.type)
			signature = signature * 31 + (size_t)type.objects.data() + type.objects.size() + (type.objects.empty() ? 0 : (size_t)type.objects.front() ^ (size_t)type.objects.back());
	const double now = SDL_GetTicks() / 1000.0;
	const bool levelChanged = signature != m_signature;
	names().update(ui);
	if (!levelChanged && names().version() == m_namesVersion && (!periodic || now - m_lastBuild < 1.0))
		return false;
	if (levelChanged || names().version() != m_namesVersion)
		++m_version;
	if (levelChanged) {
		findOwners(ui);
		// Some of them may be deleted
		if (!m_included.empty()) {
			std::unordered_set<CKObject*> existing;
			for (auto& category : ui.kenv.levelObjects.categories)
				for (auto& type : category.type)
					existing.insert(type.objects.begin(), type.objects.end());
			for (auto& sector : ui.kenv.sectorObjects)	// scenery
				for (auto& type : sector.categories[CKSceneNode::CATEGORY].type)
					existing.insert(type.objects.begin(), type.objects.end());
			std::erase_if(m_included, [&](CKObject* object) { return !existing.contains(object); });
		}
	}
	m_signature = signature;
	m_namesVersion = names().version();
	build(ui);
	m_lastBuild = SDL_GetTicks() / 1000.0;
	return true;
}

void Logic::conditionLines(EditorInterface& ui, CKConditionNode* node, int depth, std::vector<RuleLine>& lines)
{
	static const char* combiners[5] = { "all of these:", "not all of these:", "at least one of these:", "none of these:", "exactly one of these:" };
	if (!node)
		return;
	if (CKCombiner* comb = node->dyncast<CKCombiner>()) {
		const unsigned int type = comb->condNodeType >> 1;
		// "all" at the start needs no words: the lines simply belong together
		if (depth > 0 || type != 0) {
			lines.push_back({ depth, type < 5 ? combiners[type] : "(unknown trigger)", "", -1 });
			++depth;
		}
		for (auto& child : comb->condNodeChildren)
			conditionLines(ui, child.get(), depth, lines);
	}
	else if (CKComparator* cmp = node->dyncast<CKComparator>())
		lines.push_back({ depth, "", comparisonText(ui.kenv, cmp, subject(cmp->leftCmpData.get())), add(ui, subject(cmp->leftCmpData.get())) });
}

CKObject* Logic::subjectOf(CKComparator* cmp) const
{
	return subject(cmp->leftCmpData.get());
}

std::string Logic::whatText(EditorInterface& ui, CKComparator* cmp) const
{
	CKComparedData* left = cmp->leftCmpData.get();
	return left ? eventWord(subject(left), eventText(ui.kenv, left, true)) : "(incomplete)";
}

std::string Logic::compareText(EditorInterface& ui, CKComparator* cmp) const
{
	return comparisonText(ui.kenv, cmp, subject(cmp->leftCmpData.get()));
}

std::string Logic::valueText(EditorInterface& ui, CKComparator* cmp) const
{
	CKComparedData* right = cmp->rightCmpData.get();
	return right ? constantText(ui.kenv, right) : "(incomplete)";
}

std::vector<RuleLine> Logic::whenLines(EditorInterface& ui, int rule)
{
	std::vector<RuleLine> lines;
	if (CKTrigger* trigger = things.at(rule).object->dyncast<CKTrigger>())
		conditionLines(ui, trigger->condition.get(), 0, lines);
	return lines;
}

std::vector<RuleLine> Logic::doLines(EditorInterface& ui, int rule)
{
	std::vector<RuleLine> lines;
	if (CKTrigger* trigger = things.at(rule).object->dyncast<CKTrigger>())
		for (auto& act : trigger->actions) {
			CKObject* target = act.target.bound ? act.target.get() : nullptr;
			lines.push_back({ 0, actionText(ui, act, target), "", add(ui, target) });
		}
	return lines;
}

static SettingCollector collect(EditorInterface& ui, CKObject* object)
{
	const nlohmann::json* properties = nullptr;
	if (auto* js = ui.g_encyclo.getClassJson(object->getClassFullID()))
		if (auto it = js->find("properties"); it != js->end())
			properties = &it.value();
	SettingCollector collector(ui, object, properties);
	reflectObject(collector, ui.kenv, object);
	return collector;
}

std::vector<Logic::Setting> Logic::settings(EditorInterface& ui, int thing)
{
	return collect(ui, things.at(thing).object).settings;
}

std::vector<std::string> Logic::unusedEvents(EditorInterface& ui, int thing)
{
	return collect(ui, things.at(thing).object).unusedEvents;
}
