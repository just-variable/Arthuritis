#include "Logic.h"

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

#include <SDL2/SDL_timer.h>
#include <fmt/format.h>
#include <nlohmann/json.hpp>

#include <cctype>
#include <cstring>

using namespace arthuritis;
using EditorUI::EditorInterface;
namespace EnglishNames = EditorUI::EnglishNames;

const char* arthuritis::kindName(Kind kind)
{
	static const char* names[] = { "Object", "Rule", "Group of rules", "Group", "Scene", "Dialogue", "Sound", "Timer or counter", "Detector", "Camera", "Effect", "Other" };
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
		{ 12, 142, Kind::Rule, "Rule" }, { 12, 163, Kind::RuleGroup, "Group of rules" },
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

	bool isDigit(char c) { return c >= '0' && c <= '9'; }

	// Sector prefix such as "S01_" or "s01_", or 0
	int sectorOf(const std::string& name)
	{
		if (name.size() > 3 && (name[0] == 's' || name[0] == 'S') && isDigit(name[1]) && isDigit(name[2]) && !isDigit(name[3]))
			return (name[1] - '0') * 10 + (name[2] - '0');
		return 0;
	}

	// Removes codes, so that only the words stay
	std::string clean(std::string s)
	{
		if (sectorOf(s)) {
			s.erase(0, 3);
			while (!s.empty() && (s[0] == '_' || s[0] == ' ' || s[0] == '-'))
				s.erase(0, 1);
		}
		else if (s.starts_with("S00_") || s.starts_with("s00_"))
			s.erase(0, 4);
		for (const char* prefix : { "mec_", "vie_", "her_", "MEC_", "VIE_", "Dct_", "Dom_" })
			if (s.starts_with(prefix))
				s.erase(0, strlen(prefix));
		std::string r;
		for (char c : s) {
			if (c == '_') c = ' ';
			if (c != ' ' || (!r.empty() && r.back() != ' '))
				r += c;
		}
		while (!r.empty() && r.back() == ' ')
			r.pop_back();
		if (!r.empty())
			r[0] = (char)std::toupper((unsigned char)r[0]) ;
		return r;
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
		std::string s = english ? EnglishNames::translate(kenv, kenv.getObjectName(data)) : std::string();
		if (s.empty())
			s = EnglishNames::withoutPath(kenv.getObjectName(data));
		if (size_t sep = s.find(" :: "); sep != s.npos)
			s.erase(0, sep + 4);
		return lowerFirst(clean(s));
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
	std::string comparisonText(const KEnvironment& kenv, CKComparator* cmp)
	{
		static const char* words[6] = { "at most", "less than", "at least", "more than", "is", "is not" };
		CKComparedData *left = cmp->leftCmpData.get(), *right = cmp->rightCmpData.get();
		if (!left || !right)
			return "(incomplete)";
		const unsigned int op = cmp->condNodeType >> 1;
		const std::string what = eventText(kenv, left, true), value = constantText(kenv, right);
		if (op == 4 && value == "yes" || op == 5 && value == "no") return what;
		if (op == 4 && value == "no" || op == 5 && value == "yes") return "not " + what;
		return what + " " + (op < 6 ? words[op] : "?") + " " + value;
	}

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
		if (const size_t one = s.find(" (1) or "), zero = s.find(" (0)"); one != s.npos && zero != s.npos && one < zero) {
			int value = -1;
			if (auto* v = std::get_if<uint32_t>(&act.value)) value = (int)*v;
			else if (auto* v = std::get_if<uint8_t>(&act.value)) value = *v;
			if (value == 1) return s.substr(0, one);
			if (value == 0) return s.substr(one + 8, zero - one - 8);
		}
		if (auto* i = std::get_if<uint32_t>(&act.value)) s += " " + std::to_string((int32_t)*i);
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
		std::vector<const CKComparedData*> events;
		void take(EventNode& node) { for (auto& d : node.enx2.datas) if (d.get()) events.push_back(d.get()); }
		void reflect(uint8_t& ref, const char* name) override {}
		void reflect(uint16_t& ref, const char* name) override {}
		void reflect(uint32_t& ref, const char* name) override {}
		void reflect(float& ref, const char* name) override {}
		void reflectAnyRef(kanyobjref& ref, int clfid, const char* name) override {}
		void reflect(Vector3& ref, const char* name) override {}
		void reflect(MarkerIndex& ref, const char* name) override {}
		void reflect(std::string& ref, const char* name) override {}
		void reflect(EventNode& ref, const char* name, CKObject* user) override { take(ref); }
	};

	struct SettingCollector : MemberListener {
		const KEnvironment& kenv;
		const nlohmann::json* properties;
		std::vector<Logic::Setting> settings;
		SettingCollector(const KEnvironment& kenv, const nlohmann::json* properties) : kenv(kenv), properties(properties) {}
		void put(const char* name, std::string value)
		{
			if (properties)
				if (auto it = properties->find(name); it != properties->end()) {
					settings.push_back({ it->is_string() ? it->get<std::string>() : it->is_object() ? it->value<std::string>("name", name) : name, std::move(value), true });
					return;
				}
			settings.push_back({ name, std::move(value), false });
		}
		void reflect(uint8_t& ref, const char* name) override { put(name, std::to_string(ref)); }
		void reflect(uint16_t& ref, const char* name) override { put(name, std::to_string(ref)); }
		void reflect(uint32_t& ref, const char* name) override { put(name, std::to_string((int32_t)ref)); }
		void reflect(float& ref, const char* name) override { put(name, fmt::format("{:g}", ref)); }
		void reflectAnyRef(kanyobjref& ref, int clfid, const char* name) override { put(name, ref.get() ? clean(EnglishNames::withoutPath(kenv.getObjectName(ref.get()))) : "(none)"); }
		void reflect(Vector3& ref, const char* name) override { put(name, fmt::format("{:g}, {:g}, {:g}", ref.x, ref.y, ref.z)); }
		void reflect(MarkerIndex& ref, const char* name) override {}
		void reflect(std::string& ref, const char* name) override { put(name, ref); }
		void reflect(EventNode& ref, const char* name, CKObject* user) override {}	// shown as "sets off"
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
		t.french = clean(t.original);
		t.english = clean(EnglishNames::translate(kenv, kenv.getObjectName(object)));
		const TypeInfo* info = findType(object);
		const char* type = info && info->name ? info->name : EnglishNames::typeName(kenv, object);
		t.type = type ? type : object->getClassName();
		t.sector = sectorOf(t.original);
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
			for (EventNode* node : { &scene->onSceneEnded, &scene->ogOnSceneStart, &scene->spyroOnSceneSkipped })
				collector.take(*node);
		if (CKFlaggedPath* path = object->dyncast<CKFlaggedPath>())
			for (EventNode& node : path->pntEvents)
				collector.take(node);
		if (CKSector* sector = object->dyncast<CKSector>())
			for (EventNode* node : { &sector->evt1, &sector->evt2 })
				collector.take(*node);
		// Types that are not decoded yet: look for ids of events in the raw data
		std::span<const uint8_t> raw = object->getUndecodedData();
		if (auto* unknown = dynamic_cast<CKUnknown*>(object))
			raw = unknown->mem;
		for (size_t i = 0; i + 4 <= raw.size(); ++i) {
			uint32_t id;
			memcpy(&id, raw.data() + i, 4);
			if ((id & 0x1FFFF) == (uint32_t)CKComparedData::FULL_ID && (id >> 17) < all.size())
				collector.events.push_back(all[id >> 17]->cast<CKComparedData>());
		}
		for (auto* event : collector.events)
			m_owners.try_emplace(event, object);
	};
	for (int category : { 2, 4, 8, 12, 9, 13 })
		for (auto& type : kenv.levelObjects.categories[category].type)
			for (CKObject* object : type.objects)
				if (!object->isSubclassOf<CKComparedData>() && !object->isSubclassOf<CKConditionNode>() && !object->isSubclassOf<CKTrigger>())
					search(object);
}

CKObject* Logic::subject(CKComparedData* data) const
{
	if (!data)
		return nullptr;
	if (auto* prop = std::get_if<CKComparedData::CmpDataObjectProperty>(&data->cmpdatValue))
		return prop->cmpdatT0Ref.get();
	if (std::holds_alternative<CKComparedData::CmpDataEventNode>(data->cmpdatValue)) {
		auto it = m_owners.find(data);
		return it != m_owners.end() ? it->second : nullptr;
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
			links.push_back({ from, rule, (isEvent ? "" : "if ") + comparisonText(ui.kenv, cmp) });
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
}

bool Logic::update(EditorInterface& ui)
{
	// Loading a level, or adding and removing objects, changes the lists
	size_t signature = 0;
	for (auto& category : ui.kenv.levelObjects.categories)
		for (auto& type : category.type)
			signature = signature * 31 + (size_t)type.objects.data() + type.objects.size() + (type.objects.empty() ? 0 : (size_t)type.objects.front() ^ (size_t)type.objects.back());
	const double now = SDL_GetTicks() / 1000.0;
	const bool levelChanged = signature != m_signature;
	if (!levelChanged && now - m_lastBuild < 1.0)
		return false;
	if (levelChanged)
		findOwners(ui);
	m_signature = signature;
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
			lines.push_back({ depth, type < 5 ? combiners[type] : "(unknown rule)", "", -1 });
			++depth;
		}
		for (auto& child : comb->condNodeChildren)
			conditionLines(ui, child.get(), depth, lines);
	}
	else if (CKComparator* cmp = node->dyncast<CKComparator>())
		lines.push_back({ depth, "", comparisonText(ui.kenv, cmp), add(ui, subject(cmp->leftCmpData.get())) });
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

std::vector<Logic::Setting> Logic::settings(EditorInterface& ui, int thing)
{
	CKObject* object = things.at(thing).object;
	const nlohmann::json* properties = nullptr;
	if (auto* js = ui.g_encyclo.getClassJson(object->getClassFullID()))
		if (auto it = js->find("properties"); it != js->end())
			properties = &it.value();
	SettingCollector collector(ui.kenv, properties);
	reflectObject(collector, ui.kenv, object);
	return std::move(collector.settings);
}
