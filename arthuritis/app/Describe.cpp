#include "AddThings.h"
#include "Describe.h"
#include "Names.h"

#include "EditorInterface.h"
#include "EditorUI/EnglishNames.h"
#include "KEnvironment.h"
#include "CoreClasses/CKGroup.h"
#include "CoreClasses/CKHook.h"
#include "CoreClasses/CKLogic.h"
#include "CoreClasses/CKManager.h"
#include "CoreClasses/CKNode.h"
#include "GameClasses/CKGameX2.h"
#include "rwext.h"

#include <fmt/format.h>

#include <algorithm>
#include <map>
#include <set>
#include <string_view>

using namespace arthuritis;
using EditorUI::EditorInterface;

namespace {
	struct Texts {
		std::map<std::pair<int, int>, std::string> types;
		std::map<std::tuple<int, int, std::string>, std::string> events;
		std::map<std::tuple<int, int, std::string>, SettingInfo> settings;	// id -1: the whole category
	};

	const Texts& texts()
	{
		static const Texts all = [] {
			Texts t;
			auto [ptr, size] = GetResourceContent("Details_Arthur.tsv");
			std::string_view rest = ptr ? std::string_view((const char*)ptr, size) : std::string_view();
			while (!rest.empty()) {
				const size_t end = rest.find('\n');
				std::string_view line = rest.substr(0, end);
				rest = end == rest.npos ? std::string_view() : rest.substr(end + 1);
				if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
				if (line.empty() || line[0] == '#') continue;
				std::vector<std::string> cells(1);
				for (char c : line)
					if (c == '\t') cells.emplace_back();
					else cells.back() += c;
				if (cells.size() < 3) continue;
				const size_t comma = cells[1].find(',');
				const int category = atoi(cells[1].c_str()), id = comma == cells[1].npos ? -1 : atoi(cells[1].c_str() + comma + 1);
				if (cells[0] == "text")
					t.types[{ category, id }] = cells[2];
				else if (cells[0] == "event" && cells.size() >= 4)
					t.events[{ category, id, cells[2] }] = cells[3];
				else if (cells[0] == "setting" && cells.size() >= 4)
					t.settings[{ category, id, cells[2] }] = { cells[3], cells.size() > 4 ? cells[4] : "" };
			}
			return t;
		}();
		return all;
	}

	void addShape(DetailSection& section, CMultiGeometryBasic* geometry)
	{
		if (!geometry)
			return;
		if (auto* box = std::get_if<AABoundingBox>(&geometry->mgShape)) {
			const Vector3 size = box->highCorner - box->lowCorner;
			section.rows.push_back({ "Shape", fmt::format("box, {:.1f} x {:.1f} x {:.1f}", std::abs(size.x), std::abs(size.y), std::abs(size.z)) });
		}
		else if (auto* ball = std::get_if<BoundingSphere>(&geometry->mgShape))
			section.rows.push_back({ "Shape", fmt::format("ball, radius {:.1f}", ball->radius) });
		else
			section.rows.push_back({ "Shape", "flat rectangle" });
	}

	void squad(EditorInterface& ui, CKGrpSquadX2* squad, std::vector<DetailSection>& sections)
	{
		DetailSection enemies{ "Enemies", true, true };
		if (!squad->ogThings.empty())
			enemies.rows.push_back({ "Number of enemies", std::to_string(squad->ogThings[0].size()) });
		if (auto* zone = squad->parentGroup.get() ? squad->parentGroup->dyncast<GameX2::CKGrpFightZone>() : nullptr) {
			std::set<CKObject*> seen;
			for (auto& pool : zone->fightData.pools)
				if (pool.pool.get() && seen.insert(pool.pool.get()).second)
					enemies.rows.push_back({ seen.size() == 1 ? "Kinds in this fight zone" : "", "", pool.pool.get() });
		}
		sections.push_back(std::move(enemies));

		DetailSection states{ fmt::format("States and their choreography ({})", squad->phases.size()), squad->phases.size() <= 8 };
		for (size_t i = 0; i < squad->phases.size(); ++i) {
			const std::string name = fmt::format("State {}", i);
			CKObject* choreography = squad->phases[i].choreography.get();
			states.rows.push_back({ name, choreography ? nameOfAny(ui, choreography) : "" });
		}
		if (!states.rows.empty())
			sections.push_back(std::move(states));

		DetailSection times{ "Respawn times (probably)", false };
		for (size_t list = 0; list < squad->ogThings.size(); ++list)
			for (size_t enemy = 0; enemy < squad->ogThings[list].size(); ++enemy) {
				std::string s;
				for (float seconds : squad->ogThings[list][enemy].ogt3)
					s += (s.empty() ? "" : ", ") + fmt::format("{:g}", seconds);
				times.rows.push_back({ (squad->ogThings.size() > 1 ? fmt::format("List {}, enemy {}", list, enemy + 1) : fmt::format("Enemy {}", enemy + 1)), s.empty() ? "" : s + " s" });
			}
		if (!times.rows.empty())
			sections.push_back(std::move(times));
	}

	void fightZone(GameX2::CKGrpFightZone* zone, std::vector<DetailSection>& sections)
	{
		DetailSection fight{ "The fight", true, true };
		for (auto& squad : zone->ogSquads)
			if (squad.get())
				fight.rows.push_back({ fight.rows.empty() ? "Squads" : "", "", squad.get() });
		// A pool can be used several times, with different settings that are not understood
		std::vector<std::pair<CKObject*, int>> pools;
		for (auto& pool : zone->fightData.pools)
			if (pool.pool.get() && std::none_of(pools.begin(), pools.end(), [&](auto& p) { return p.first == pool.pool.get(); }))
				pools.push_back({ pool.pool.get(), 0 });
		for (size_t i = 0; i < pools.size(); ++i)
			fight.rows.push_back({ i == 0 ? "Kinds of enemies" : "", "", pools[i].first });
		fight.rows.push_back({ "Places where enemies appear", std::to_string(zone->fightData.spawnPoints.size() + zone->fightData.constrainedSpawnPoints.size()) });
		sections.push_back(std::move(fight));
	}
}

const char* arthuritis::whatItIs(CKObject* object)
{
	auto it = texts().types.find({ object->getClassCategory(), object->getClassID() });
	return it != texts().types.end() ? it->second.c_str() : nullptr;
}

std::string arthuritis::eventWord(CKObject* object, const std::string& event)
{
	if (!object)
		return event;
	auto it = texts().events.find({ object->getClassCategory(), object->getClassID(), event });
	return it != texts().events.end() ? it->second : event;
}

const SettingInfo* arthuritis::settingInfo(CKObject* object, const char* member)
{
	auto& settings = texts().settings;
	auto it = settings.find({ object->getClassCategory(), object->getClassID(), member });
	if (it == settings.end())
		it = settings.find({ object->getClassCategory(), -1, member });
	return it != settings.end() ? &it->second : nullptr;
}

std::string arthuritis::nameOfAny(EditorInterface& ui, CKObject* object)
{
	if (!object)
		return "(none)";
	if (auto& name = names().of(object); !name.empty())
		return name;
	std::string s = EditorUI::EnglishNames::withoutPath(ui.kenv.getObjectName(object));
	if (const size_t slash = s.rfind('\\'); slash != s.npos)
		s.erase(0, slash + 1);
	s = shortenName(cleanName(s), Names::MAX_CHARS);
	return s.empty() ? "(no name)" : s;
}

bool arthuritis::canVisit(CKObject* object)
{
	// Grounds and effects have an explanation, but there is nothing to see or do
	static const std::set<std::pair<int, int>> boring = { { 12, 18 }, { 12, 131 } };
	return object && whatItIs(object) && !boring.count({ object->getClassCategory(), object->getClassID() });
}

std::vector<DetailSection> arthuritis::sectionsOf(EditorInterface& ui, CKObject* object)
{
	std::vector<DetailSection> sections;
	if (auto* s = object->dyncast<CKGrpSquadX2>())
		squad(ui, s, sections);
	else if (auto* zone = object->dyncast<GameX2::CKGrpFightZone>())
		fightZone(zone, sections);
	else if (auto* detector = object->dyncast<CKDetectorBase>(); detector && !canBeRemoved(ui.kenv, detector)) {	// zones have their own settings
		DetailSection area{ "The area", true, true };
		if (CKDetectedMovable* who = detector->dbMovable.get()) {
			bool first = true;
			for (auto& movable : who->dtmovMovables)
				if (CKObject* node = movable.dtmovSceneNode.bound ? movable.dtmovSceneNode.get() : nullptr) {
					area.rows.push_back({ first ? "Notices" : "", nameOfAny(ui, node) });
					first = false;
				}
		}
		addShape(area, detector->dbGeometry.get());
		if (!area.rows.empty())
			sections.push_back(std::move(area));
	}
	else if (auto* music = object->dyncast<CKMusicPlayList>()) {
		DetailSection pieces{ "Pieces of music" };
		if (CKSoundManager* manager = ui.kenv.levelObjects.getFirst<CKSoundManager>())
			for (auto& stream : music->x2Streams)
				if (stream.streamIndex >= 0 && stream.streamIndex < (int)manager->ksndmgrDings.size()) {
					auto& tune = manager->ksndmgrDings[stream.streamIndex];
					pieces.rows.push_back({ fmt::format("STRA{}.RWS", tune.arValue2), fmt::format("{:.0f} seconds", tune.duration) });
				}
		if (!pieces.rows.empty())
			sections.push_back(std::move(pieces));
	}
	else if (auto* domain = object->dyncast<CKTriggerDomain>()) {
		DetailSection rules{ fmt::format("Triggers in it ({})", domain->triggers.size()), domain->triggers.size() <= 12 }, groups{ fmt::format("Groups in it ({})", domain->subdomains.size()), domain->subdomains.size() <= 12 };
		for (auto& rule : domain->triggers)
			if (rule.get()) rules.rows.push_back({ "", "", rule.get() });
		for (auto& group : domain->subdomains)
			if (group.get()) groups.rows.push_back({ "", "", group.get() });
		if (!rules.rows.empty()) sections.push_back(std::move(rules));
		if (!groups.rows.empty()) sections.push_back(std::move(groups));
	}

	if (CKGroup* group = object->dyncast<CKGroup>()) {
		DetailSection content{ "", false };
		std::set<CKObject*> seen;	// the lists are chains
		for (CKGroup* child = group->childGroup.get(); child && seen.insert(child).second; child = child->nextGroup.get())
			content.rows.push_back({ "", "", child });
		for (CKHook* hook = group->childHook.get(); hook && seen.insert(hook).second; hook = hook->next.get())
			content.rows.push_back({ "", "", hook });
		content.title = fmt::format("Contains ({})", content.rows.size());
		if (!content.rows.empty() && !object->isSubclassOf<GameX2::CKGrpFightZone>())
			sections.push_back(std::move(content));
	}
	return sections;
}
