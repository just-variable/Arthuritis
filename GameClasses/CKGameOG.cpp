#include "CKGameOG.h"

#include "CoreClasses/CKNode.h"
#include "CoreClasses/CKDictionary.h"
#include "CoreClasses/CKLogic.h"

void GameOG::CKEnemySectorCpnt::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	r.reflect(numModels, "numModels");
	ckescSceneNodes.resize(numModels);
	ckescAnimDicts.resize(numModels);
	ckescBlenderControllers.resize(numModels);
	r.reflect(ckescSceneNodes, "ckescSceneNodes");
	r.reflect(ckescAnimDicts, "ckescAnimDicts");
	r.reflect(ckescBlenderControllers, "ckescBlenderControllers");
	r.reflectSize<uint8_t>(ckescUnk5, "ckescUnk5_size");
	r.reflect(ckescUnk5, "ckescUnk5");
	r.reflectSize<uint8_t>(ckescUnk13, "ckescUnk13_size");
	r.reflect(ckescUnk13, "ckescUnk13");
	r.reflectSize<uint8_t>(ckescUnused1, "ckescUnused1_size");
	r.reflect(ckescUnused1, "ckescUnused1");
	r.reflect(ckescSoundDict, "ckescSoundDict");
	r.reflect(ckescNumDunno, "ckescNumDunno");
	ckescUnused2.resize(ckescNumDunno);
	ckescUnused3.resize(ckescNumDunno);
	r.reflect(ckescUnused2, "ckescUnused2");
	r.reflect(ckescUnused3, "ckescUnused3");
}

void GameOG::CKHkA3Enemy::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	CKHook::reflectMembers2(r, kenv);
	r.reflectSize<uint8_t>(ckhaeEnemySectorCpnts, "ckhaeEnemySectorCpnts_size");
	r.reflect(ckhaeEnemySectorCpnts, "ckhaeEnemySectorCpnts");
	r.reflectSize<uint8_t>(ckhaeShortsList, "ckhaeShortsList_size");
	r.reflect(ckhaeShortsList, "ckhaeShortsList");
	r.reflectSize<uint8_t>(ckhaeUnk6, "ckhaeUnk6_size");
	r.reflect(ckhaeUnk6, "ckhaeUnk6");
	r.reflectSize<uint8_t>(ckhaeUnk7, "ckhaeUnk7_size");
	r.reflect(ckhaeUnk7, "ckhaeUnk7");
	r.reflectSize<uint8_t>(ckhaeBoundingShapes, "ckhaeBoundingShapes_size");
	r.reflect(ckhaeBoundingShapes, "ckhaeBoundingShapes");
	r.reflect(ckhaeUnk19, "ckhaeUnk19");
	ckhaeUnk20.resize(ckhaeUnk19);
	ckhaeUnk21.resize(ckhaeUnk19);
	ckhaeUnk22.resize(ckhaeBoundingShapes.size());
	r.reflect(ckhaeUnk20, "ckhaeUnk20");
	r.reflect(ckhaeUnk21, "ckhaeUnk21");
	r.reflect(ckhaeUnk22, "ckhaeUnk22");
	r.reflectSize<uint8_t>(ckhaeThings1, "ckhaeThings1_size");
	r.foreachElement(ckhaeThings1, "ckhaeThings1", [&](Thing1& t) {
		r.reflect(t.ckhaeUnk24, "ckhaeUnk24");
		r.reflect(t.ckhaeUnk25, "ckhaeUnk25");
		r.reflect(t.ckhaeUnk26, "ckhaeUnk26");
		r.reflect(t.ckhaeUnk27, "ckhaeUnk27");
		});
	r.foreachElement(ckhaeThings1, "ckhaeThings1_flt", [&](Thing1& t) {
		r.reflect(t.ckhaeUnk32, "ckhaeUnk32");
		});
	r.foreachElement(ckhaeThings1, "ckhaeThings1_vec", [&](Thing1& t) {
		r.reflect(t.ckhaeUnk33, "ckhaeUnk33");
		});
	r.reflectSize<uint8_t>(ckhaeParticleNodes, "ckhaeParticleNodes_size");
	r.reflect(ckhaeParticleNodes, "ckhaeParticleNodes");
	ckhaeUnk41.resize(ckhaeParticleNodes.size());
	r.reflect(ckhaeUnk41, "ckhaeUnk41");
	r.reflectSize<uint8_t>(ckhaeTrailNodes, "ckhaeTrailNodes_size");
	r.reflect(ckhaeTrailNodes, "ckhaeTrailNodes");
	r.reflect(ckhaeUnk46, "ckhaeUnk46");
	r.reflect(ckhaeUnk47, "ckhaeUnk47");
	r.reflect(ckhaeUnk48, "ckhaeUnk48");
	r.reflect(ckhaeUnk49, "ckhaeUnk49");
	r.reflect(ckhaeUnk50, "ckhaeUnk50");
	r.reflect(ckhaeUnk51, "ckhaeUnk51");
	r.reflect(ckhaeUnk52, "ckhaeUnk52");
	r.reflect(ckhaeUnk53, "ckhaeUnk53");
	r.reflect(ckhaeUnk54, "ckhaeUnk54");
	r.reflect(ckhaeUnk55, "ckhaeUnk55");
	r.reflect(ckhaeUnk56, "ckhaeUnk56");
	r.reflect(ckhaeUnk57, "ckhaeUnk57");
	r.reflect(ckhaeUnk58, "ckhaeUnk58");
	r.reflect(ckhaeUnk59, "ckhaeUnk59");
	r.reflect(ckhaeUnk60, "ckhaeUnk60");
	r.reflectSize<uint8_t>(ckhaeUnk62, "ckhaeUnk62_size");
	r.reflect(ckhaeUnk62, "ckhaeUnk62");
	r.reflect(ckhaeUnk63, "ckhaeUnk63");
	r.reflect(ckhaeUnk64, "ckhaeUnk64");
	r.reflect(ckhaeUnk65, "ckhaeUnk65");
	r.reflect(ckhaeUnk66, "ckhaeUnk66");
	r.reflect(ckhaeUnkString, "ckhaeUnkString");
	r.reflect(ckhaeUnk69, "ckhaeUnk69");
}

void GameOG::CKGrpA3Enemy::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	GameX2::IKGrpEnemy::reflectMembers2(r, kenv);
	r.reflect(quakeCpnt, "quakeCpnt");
	r.reflect(evt1, "evt1", this);
	r.reflect(evt2, "evt2", this);
	r.reflect(evt3, "evt3", this);
	r.reflect(evt4, "evt4", this);
	r.reflect(evt5, "evt5", this);
	r.reflect(evt6, "evt6", this);
	r.reflect(evt7, "evt7", this);
	r.reflect(evt8, "evt8", this);
}

void GameOG::CKA3EnemyCpnt::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	GameX2::CKEnemyCpnt::reflectMembers2(r, kenv);
	r.reflect(ckaecUnk0, "ckaecUnk0");
	r.reflect(ckaecUnk1, "ckaecUnk1");
	r.reflect(ckaecUnk2, "ckaecUnk2");
	r.reflect(ckaecUnk3, "ckaecUnk3");
	r.reflect(ckaecUnk4, "ckaecUnk4");
	r.reflect(ckaecUnk5, "ckaecUnk5");
	r.reflect(ckaecUnk6, "ckaecUnk6");
	r.reflect(ckaecUnk7, "ckaecUnk7");
	r.reflect(ckaecUnk8, "ckaecUnk8");
	r.reflect(ckaecUnk9, "ckaecUnk9");
	r.reflect(ckaecUnk10, "ckaecUnk10");
	r.reflect(ckaecUnk11, "ckaecUnk11");
	r.reflect(ckaecUnk12, "ckaecUnk12");
	r.reflect(ckaecUnk13, "ckaecUnk13");
	r.reflect(ckaecUnk14, "ckaecUnk14");
	r.reflectSize<uint32_t>(seses, "seses_size");
	r.foreachElement(seses, "seses", [&](SES& s) {
		r.reflect(s.ckaecUnk28, "ckaecUnk28");
		r.reflect(s.ckaecUnk29, "ckaecUnk29");
		r.reflect(s.ckaecUnk30, "ckaecUnk30");
		r.reflect(s.ckaecUnk31, "ckaecUnk31");
		r.reflect(s.ckaecUnk32, "ckaecUnk32");
		r.reflect(s.ckaecUnk33, "ckaecUnk33");
		r.reflect(s.ckaecUnk34, "ckaecUnk34");
		r.reflect(s.ckaecUnk35, "ckaecUnk35");
		r.reflect(s.ckaecUnk36, "ckaecUnk36");
		r.reflect(s.ckaecUnk37, "ckaecUnk37");
		r.reflect(s.ckaecUnk38, "ckaecUnk38");
		r.reflect(s.ckaecUnk39, "ckaecUnk39");
		});
	r.reflect(ckaecUnk40, "ckaecUnk40");
	r.reflect(ckaecUnk41, "ckaecUnk41");
	r.reflect(ckaecUnk42, "ckaecUnk42");
	r.reflect(ckaecUnk43, "ckaecUnk43");
	r.reflect(ckaecUnk44, "ckaecUnk44");
	r.reflect(ckaecUnk45, "ckaecUnk45");
	r.reflect(ckaecUnk46, "ckaecUnk46");
	r.reflect(ckaecUnk47, "ckaecUnk47");
	r.reflect(ckaecUnk48, "ckaecUnk48");
	r.reflect(ckaecUnk49, "ckaecUnk49");
	r.reflect(ckaecUnk50, "ckaecUnk50");
	r.reflect(ckaecUnk51, "ckaecUnk51");
	r.reflect(ckaecUnk52, "ckaecUnk52");
	r.reflect(ckaecUnk53, "ckaecUnk53");
	r.reflect(ckaecUnk54, "ckaecUnk54");
	r.reflect(ckaecUnk55, "ckaecUnk55");
	r.reflect(ckaecUnk56, "ckaecUnk56");
	r.reflect(ckaecUnk57, "ckaecUnk57");
	r.reflect(ckaecUnk58, "ckaecUnk58");
	r.reflect(ckaecUnk59, "ckaecUnk59");
	r.reflect(ckaecUnk60, "ckaecUnk60");
	r.reflect(ckaecUnk61, "ckaecUnk61");
	r.reflect(ckaecUnk62, "ckaecUnk62");
	r.reflect(ckaecUnk63, "ckaecUnk63");
	r.reflect(ckaecUnk64, "ckaecUnk64");
	r.reflect(ckaecUnk65, "ckaecUnk65");
	r.reflect(ckaecUnk66, "ckaecUnk66");
	r.reflect(ckaecUnk67, "ckaecUnk67");
	r.reflect(ckaecUnk68, "ckaecUnk68");
	r.reflect(ckaecUnk69, "ckaecUnk69");
	r.reflect(ckaecUnk70, "ckaecUnk70");
	r.reflect(ckaecUnk71, "ckaecUnk71");
	r.reflect(ckaecUnk72, "ckaecUnk72");
	r.reflect(ckaecUnk73, "ckaecUnk73");
	r.reflect(ckaecUnk74, "ckaecUnk74");
	r.reflect(ckaecUnk75, "ckaecUnk75");
}

void GameOG::CKHkArLedge::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	CKHook::reflectMembers2(r, kenv);
	r.reflect(ledgeNumbers, "ledgeNumbers");
	r.reflect(ledgeModel, "ledgeModel");
	r.reflect(ledgeGround, "ledgeGround");
	r.reflect(ledgeSounds, "ledgeSounds");
	r.reflect(ledgeEffects, "ledgeEffects");
}

void GameOG::CKHkArPushStack::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	CKHook::reflectMembers2(r, kenv);
	r.reflect(blockUnk0, "blockUnk0");
	r.reflect(blockUnk1, "blockUnk1");
	r.reflect(blockNumbers, "blockNumbers");
	r.reflect(blockUnk2, "blockUnk2");
	r.reflect(blockNumbers2, "blockNumbers2");
	r.reflect(blockGroup, "blockGroup");
	r.reflect(blockSounds, "blockSounds");
	r.reflect(blockUnk3, "blockUnk3");
	r.reflect(blockGround, "blockGround");
	r.reflect(blockEffects, "blockEffects");
	r.reflect(blockOther, "blockOther");
	r.reflect(blockPart, "blockPart");
	r.reflect(blockSpot, "blockSpot");
	r.reflect(blockUnk4, "blockUnk4");
	for (size_t i = 0; i < blockEvents.size(); ++i) r.reflect(blockEvents[i], ("blockEvent" + std::to_string(i + 1)).c_str(), this);
	r.reflect(blockStart, "blockStart");
	r.reflect(blockEnd, "blockEnd");
	r.reflect(blockDirection, "blockDirection");
	r.reflect(blockShadow, "blockShadow");
	r.reflect(blockTalk, "blockTalk");
}

void GameOG::CKHkArBar::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	CKHook::reflectMembers2(r, kenv);
	r.reflectSize<uint8_t>(barHeroAnims, "barHeroAnims_size");
	r.reflect(barHeroAnims, "barHeroAnims");
	r.reflect(barAnims, "barAnims");
	r.reflect(barSounds, "barSounds");
	r.reflect(barGrounds, "barGrounds");
	r.reflect(barNodes, "barNodes");
	r.reflect(barWeight, "barWeight");
	r.reflect(barUnk1, "barUnk1");
	r.reflect(barSphere, "barSphere");
	r.reflect(barSpots, "barSpots");
	r.reflect(barCamera, "barCamera");
	r.reflect(barUnk2, "barUnk2");
	r.reflect(barUnk3, "barUnk3");
	r.reflect(barUnk4, "barUnk4");
	r.reflect(barUnk5, "barUnk5");
	r.reflect(barNumbers, "barNumbers");
	r.reflect(barUnk6, "barUnk6");
	r.reflect(barNumbers2, "barNumbers2");
	r.reflectSize<uint32_t>(barCurve, "barCurve_size");
	r.reflect(barCurve, "barCurve");
	r.reflect(barNumbers3, "barNumbers3");
	for (size_t i = 0; i < barEvents.size(); ++i) r.reflect(barEvents[i], ("barEvent" + std::to_string(i + 1)).c_str(), this);
	r.reflect(barNumbers4, "barNumbers4");
	r.reflect(barUnk7, "barUnk7");
	r.reflect(barNumbers5, "barNumbers5");
	r.reflect(barUnk8, "barUnk8");
	r.reflect(barUnk9, "barUnk9");
	r.reflect(barUnk10, "barUnk10");
	r.reflect(barExtra1, "barExtra1");
	r.reflect(barExtra2, "barExtra2");
	r.reflect(barUnk11, "barUnk11");
	r.reflect(barExtra3, "barExtra3");
	r.reflect(barTexts, "barTexts");
	r.reflect(barUnk12, "barUnk12");
	r.reflect(barNumbers6, "barNumbers6");
	r.reflect(barUnk13, "barUnk13");
	r.reflect(barUnk14, "barUnk14");
	r.reflect(barTalk, "barTalk");
}

void GameOG::CKHkArBridge::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	CKHook::reflectMembers2(r, kenv);
	r.reflectSize<uint8_t>(bridgeDrawers, "bridgeDrawers_size");
	r.foreachElement(bridgeDrawers, "bridgeDrawers", [&](Drawer& drawer) {
		r.reflect(drawer.groundA, "groundA");
		r.reflect(drawer.model, "model");
		r.reflect(drawer.groundB, "groundB");
	});
	r.reflect(bridgeNumbers, "bridgeNumbers");
	r.reflectSize<uint32_t>(bridgeParts, "bridgeParts_size");
	r.foreachElement(bridgeParts, "bridgeParts", [&](Part& part) {
		r.reflect(part.ground, "ground");
		r.reflect(part.model, "model");
	});
	r.reflect(bridgeSounds, "bridgeSounds");
	for (size_t i = 0; i < bridgeEvents.size(); ++i) r.reflect(bridgeEvents[i], ("bridgeEvent" + std::to_string(i + 1)).c_str(), this);
	r.reflect(bridgeUnk1, "bridgeUnk1");
	r.reflect(bridgeUnk2, "bridgeUnk2");
	r.reflect(bridgeWays, "bridgeWays");
	r.reflect(bridgeUnk3, "bridgeUnk3");
	r.reflect(bridgeWall, "bridgeWall");
	r.reflect(bridgeUnk4, "bridgeUnk4");
}

void GameOG::CKGrpArPushStack::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	CKGroup::reflectMembers2(r, kenv);
	r.reflect(stackUnk1, "stackUnk1");
	r.reflect(stackAnims, "stackAnims");
	r.reflect(stackClones, "stackClones");
	r.reflect(stackHeroAnims, "stackHeroAnims");
	r.reflect(stackSounds, "stackSounds");
	r.reflect(stackSpots, "stackSpots");
	r.reflect(stackEffects, "stackEffects");
	r.reflect(stackUnk2, "stackUnk2");
	r.reflect(stackUnk3, "stackUnk3");
	r.reflect(stackUnk4, "stackUnk4");
	r.reflect(stackUnk5, "stackUnk5");
	r.reflect(stackUnk6, "stackUnk6");
	r.reflect(stackUnk7, "stackUnk7");
	r.reflect(stackUnk8, "stackUnk8");
}

void GameOG::CKGrpArPushStack::onLevelLoaded(KEnvironment* kenv)
{
	const int sector = (int)unk2 - 1;
	stackAnims.bind(kenv, sector);
	for (auto& ref : stackHeroAnims) ref.bind(kenv, sector);
	stackSounds.bind(kenv, sector);
	for (auto& ref : stackEffects) ref.bind(kenv, sector);
}

std::vector<CKSceneNode*> GameOG::CKHkArBar::looseNodes() const
{
	std::vector<CKSceneNode*> nodes;
	for (int i = 1; i < 3; ++i)
		if (barNodes[i].bound && barNodes[i].get()) nodes.push_back(barNodes[i].get());
	return nodes;
}
