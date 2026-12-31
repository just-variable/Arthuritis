#include "SquadWords.h"
#include "AddThings.h"
#include "Names.h"

#include "EditorUI/EnglishNames.h"
#include "KEnvironment.h"
#include "CoreClasses/CKGroup.h"
#include "CoreClasses/CKHook.h"
#include "CoreClasses/CKLogic.h"
#include "GameClasses/CKGameOG.h"
#include "GameClasses/CKGameX2.h"

#include <fmt/format.h>

namespace {
	const int SWITCH_STATE = 0x0D00, BRING_KIND = 0x0D02, BEGIN_STATE = 0x0D0D;

	bool aboutStates(int command) { return command == SWITCH_STATE || command == BEGIN_STATE; }

	// The conditions of the original triggers carry the names that the makers gave: "S05_Squad_Tracker :: Escorte est l'état courant"
	std::string nameOfMakers(KEnvironment& kenv, CKGrpSquadX2* squad, int number)
	{
		for (CKObject* object : kenv.levelObjects.getClassType<CKComparedData>().objects) {
			auto* data = object->cast<CKComparedData>();
			auto* state = std::get_if<CKComparedData::CmpDataObjectProperty>(&data->cmpdatValue);
			if (!state || data->getDataType() != 0 || state->cmpdatT0Ref.get() != squad || state->cmpdatT0Unk1 != (uint32_t)number || state->cmpdatT0Unk2 != 0 || state->cmpdatT0Unk3 != 0) continue;
			const std::string french = EditorUI::EnglishNames::withoutPath(kenv.getObjectName(data));
			for (std::string text : { EditorUI::EnglishNames::translate(kenv, kenv.getObjectName(data)), french }) {
				if (const size_t p = text.find(" :: "); p != text.npos) text.erase(0, p + 4);
				for (const char* end : { " is the current state", " est l'état courant" })
					if (const size_t p = text.find(end); p != text.npos && p > 0) return text.substr(0, p);
			}
		}
		return "";
	}

	std::string stateWords(KEnvironment& kenv, CKGrpSquadX2* squad, int number)
	{
		const bool enemies = squad->phases[number].autoRespawn != 255;
		if (const std::string name = nameOfMakers(kenv, squad, number); !name.empty()) return name + (enemies ? ", new enemies come" : ", no new enemies");
		if (arthuritis::isAdded(kenv, squad) && squad->phases.size() == 2) return enemies ? "fight, new enemies keep coming" : "rest, no new enemies";
		return enemies ? "new enemies come" : "no new enemies";
	}

	std::string kindWords(const X2FightData::PoolEntry& entry)
	{
		CKGrpPoolSquad* pool = entry.pool.get();
		if (!pool) return "?";
		auto* enemy = pool->childHook ? pool->childHook->dyncast<GameOG::CKHkArSoldier>() : nullptr;
		auto* settings = entry.componentIndex < pool->components.size() ? pool->components[entry.componentIndex]->dyncast<GameOG::CKArEnemyCpnt>() : nullptr;
		if (!enemy || !settings) return arthuritis::names().of(pool);
		std::string text = enemy->kind == 2 ? "brute" : enemy->kind == 1 ? "flying seide" : settings->settings2[59] & 0x40 ? "archer" : "small seide", life;
		for (auto& stage : settings->effects) life += (life.empty() ? "" : " + ") + std::to_string(stage.colors[0]);
		return text + (life.empty() ? "" : ", life " + life);
	}
}

std::vector<std::string> arthuritis::squadChoices(KEnvironment& kenv, CKObject* target, int command)
{
	std::vector<std::string> list;
	CKGrpSquadX2* squad = target ? target->dyncast<CKGrpSquadX2>() : nullptr;
	if (!squad) return list;
	if (aboutStates(command)) {
		// States without a name of the makers: the triggers tell best what they are for
		std::vector<std::vector<CKObject*>> users(squad->phases.size());
		if (!isAdded(kenv, squad))
			for (CKObject* object : kenv.levelObjects.getClassType<CKTrigger>().objects)
				for (auto& act : object->cast<CKTrigger>()->actions)
					if (act.event == SWITCH_STATE && act.target.bound && act.target.get() == squad)
						if (auto* number = std::get_if<uint32_t>(&act.value); number && *number < users.size() && (users[*number].empty() || users[*number].back() != object)) users[*number].push_back(object);
		for (size_t i = 0; i < squad->phases.size(); ++i) {
			std::string text = fmt::format("{}: {}", i, stateWords(kenv, squad, (int)i));
			if (!users[i].empty() && nameOfMakers(kenv, squad, (int)i).empty()) text += " - by \"" + names().of(users[i][0]) + "\"" + (users[i].size() > 1 ? fmt::format(" and {} more", users[i].size() - 1) : "");
			list.push_back(text);
		}
	}
	else if (command == BRING_KIND)
		if (auto* zone = squad->parentGroup ? squad->parentGroup->dyncast<GameX2::CKGrpFightZone>() : nullptr)
			for (auto& entry : zone->fightData.pools) list.push_back(fmt::format("{}: {}", list.size(), kindWords(entry)));
	return list;
}

std::string arthuritis::squadChoice(KEnvironment& kenv, CKObject* target, int command, int number)
{
	CKGrpSquadX2* squad = target ? target->dyncast<CKGrpSquadX2>() : nullptr;
	if (!squad || number < 0) return "";
	if (aboutStates(command)) return number < (int)squad->phases.size() ? stateWords(kenv, squad, number) : "";
	if (command != BRING_KIND) return "";
	const auto list = squadChoices(kenv, target, command);
	return number < (int)list.size() ? list[number].substr(list[number].find(": ") + 2) : "";
}

std::string arthuritis::squadHelp(int command)
{
	switch (command) {
	case SWITCH_STATE: return "What the squad does from now on: where it stands and if new enemies come.\nEnemies that are there already stay.";
	case BRING_KIND: return "Enemies of this kind that are missing in the squad come at once, without waiting.\nDoes nothing while the hero is outside of the fight.";
	case BEGIN_STATE: return "When the leading hero leaves the border of the fight, the squad goes back to this state.\nWithout this command it is state 0.";
	}
	return "";
}
