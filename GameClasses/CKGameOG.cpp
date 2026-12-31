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

void GameOG::CKHkArEnemy::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	CKHook::reflectMembers2(r, kenv);
	r.reflectSize<uint8_t>(looks, "looks_size");
	r.reflect(looks, "looks");
}

void GameOG::CKHkArEnemy::onLevelLoaded(KEnvironment* kenv)
{
	CKHook::onLevelLoaded(kenv);
	for (size_t i = 0; i < looks.size(); ++i) {
		CKEnemySectorCpnt* look = looks[i].get();
		if (!look) continue;
		const int sector = (int)i - 1;
		for (auto& ref : look->ckescSceneNodes) ref.bind(kenv, sector);
		for (auto& ref : look->ckescAnimDicts) ref.bind(kenv, sector);
		for (auto& ref : look->ckescBlenderControllers) ref.bind(kenv, sector);
		for (auto& ref : look->ckescUnk5) ref.bind(kenv, sector);
		for (auto& ref : look->ckescUnk13) {	// named places, such as the head
			ref.bind(kenv, sector);
			if (ref.get()) ref->csghsUnk0.bind(kenv, sector);
		}
		for (auto& ref : look->ckescUnused2) ref.bind(kenv, sector);
		look->ckescSoundDict.bind(kenv, sector);
	}
}

void GameOG::CKHkArSoldier::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	CKHkArEnemy::reflectMembers2(r, kenv);
	r.reflectSize<uint8_t>(setA, "setA_size");
	r.reflect(setA, "setA");
	r.reflectSize<uint8_t>(setB, "setB_size");
	r.reflect(setB, "setB");
	r.reflect(setBEnd, "setBEnd");
	r.reflectSize<uint8_t>(shapes, "shapes_size");
	r.reflect(shapes, "shapes");
	r.reflect(codes, "codes");
	// Pairs of 4 and a value, one for each shape
	tagValues.resize(shapes.size());
	for (uint8_t& value : tagValues) {
		uint8_t four = 4;
		r.reflect(four, "tag");
		r.reflect(value, "tagValue");
	}
	r.reflect(tagEnd, "tagEnd");
	r.reflectSize<uint8_t>(effects, "effects_size");
	r.reflect(effects, "effects");
	r.reflect(someBytes, "someBytes");
	moreBytes.resize(setB.size() == 2 ? 2 : setB.size() == 1 ? 12 : 0);
	r.reflect(moreBytes, "moreBytes");
	r.reflect(unkC, "unkC");
	r.reflect(trail, "trail");
	r.reflect(unkD, "unkD");
	r.reflect(kind, "kind");
	r.reflect(unkE, "unkE");
	r.reflect(unkF, "unkF");
	r.reflect(position, "position");
	r.reflect(unkG, "unkG");
	r.reflect(unkH, "unkH");
	r.reflect(unkI, "unkI");
	r.reflect(unkJ, "unkJ");
	r.reflect(unkK, "unkK");
	r.reflect(unkL, "unkL");
	r.reflect(unkM, "unkM");
	r.reflect(homePosition, "homePosition");
	r.reflect(homeDirection, "homeDirection");
	r.reflect(unkN, "unkN");
	r.reflect(unkO, "unkO");
	r.reflect(shadow, "shadow");
	r.reflectSize<uint8_t>(offsets, "offsets_size");
	r.reflect(offsets, "offsets");
	r.reflect(gauge, "gauge");
	r.reflect(unkEnd, "unkEnd");
}

void GameOG::CKArEnemyCpnt::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	r.reflect(settings1, "settings1");
	r.reflect(text1, "text1");
	r.reflect(text2, "text2");
	r.reflect(settings2, "settings2");
	r.reflect(link1, "link1");
	r.reflectSize<uint32_t>(effects, "effects_size");
	r.foreachElement(effects, "effects", [&](Effect& e) {
		r.reflectSize<uint32_t>(e.steps, "steps_size");
		r.foreachElement(e.steps, "steps", [&](Effect::Step& s) {
			r.reflect(s.id, "id");
			r.reflect(s.a, "a");
			r.reflect(s.b, "b");
			});
		r.reflect(e.colors, "colors");
		r.reflect(e.numbers, "numbers");
		r.reflect(e.end, "end");
		});
	r.reflect(settings3, "settings3");
	r.reflect(sets, "sets");
	r.reflect(link2, "link2");
	r.reflect(settings4, "settings4");
	r.reflect(links3, "links3");
	r.reflect(link4, "link4");
	r.reflect(link5, "link5");
	r.reflect(shakes, "shakes");
	r.reflect(links6, "links6");
	r.reflect(settings5, "settings5");
}

void GameOG::CKGrpArEnemy::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	IKGrpEnemy::reflectMembers2(r, kenv);
	r.reflectSize<uint32_t>(fights, "fights_size");
	r.foreachElement(fights, "fights", [&](Fight& f) {
		r.reflect(f.zone, "zone");
		r.reflect(f.links, "links");
		r.reflect(f.times, "times");
		r.reflect(f.flag1, "flag1");
		r.reflect(f.flag2, "flag2");
		r.reflect(f.moreLinks, "moreLinks");
		});
	r.reflect(numbers, "numbers");
	r.reflect(codes, "codes");
	r.foreachElement(events, "events", [&](EventNode& event) { r.reflect(event, "event", this); });
	r.reflect(camera, "camera");
	r.reflect(endValue, "endValue");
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

void GameOG::CKArQuake::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	r.reflect(quake, "quake");
}

void GameOG::CKHkArCameraBeacon::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	CKHook::reflectMembers2(r, kenv);
	r.reflect(beaconUnk1, "beaconUnk1");
	r.reflect(beaconArea, "beaconArea");
	r.reflect(beaconPlace, "beaconPlace");
	r.reflect(beaconAngle, "beaconAngle");
	r.reflect(beaconUnk2, "beaconUnk2");
	r.reflect(beaconUnk3, "beaconUnk3");
	for (size_t i = 0; i < beaconEvents.size(); ++i) r.reflect(beaconEvents[i], ("beaconEvent" + std::to_string(i + 1)).c_str(), this);
}

void GameOG::CKArFightDoorCpnt::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	r.reflect(gateEffects, "gateEffects");
	r.reflect(gateShake, "gateShake");
}

CKSceneNode* GameOG::CKHkArFightDoor::key() const
{
	if (gateNodes.size() <= gatePadlocks) return nullptr;
	auto& ref = gateNodes[gatePadlocks];
	return ref.bound ? ref.get() : nullptr;
}

void GameOG::CKHkArFightDoor::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	CKHook::reflectMembers2(r, kenv);
	r.reflectSize<uint8_t>(gateWings, "gateWings_size");
	r.reflect(gatePadlocks, "gatePadlocks");
	r.reflectSize<uint8_t>(gateHeroAnims, "gateHeroAnims_size");
	r.reflect(gateStart1, "gateStart1");
	r.reflect(gateStart2, "gateStart2");
	r.reflect(gateUnk1, "gateUnk1");
	r.reflect(gateNumbers, "gateNumbers");
	r.reflectSize<uint32_t>(gateCurve, "gateCurve_size");
	for (auto& point : gateCurve) r.reflect(point, "gateCurve");
	r.reflect(gateNumbers2, "gateNumbers2");
	const size_t wings = gateWings.size();
	if (gateWalls.size() != wings) gateWalls.resize(wings);
	if (gateNodes.size() != (size_t)gatePadlocks + 2) gateNodes.resize((size_t)gatePadlocks + 2);
	if (gateSounds.size() != wings + 1) gateSounds.resize(wings + 1);
	if (gateWays.size() != wings * 2) gateWays.resize(wings * 2);
	for (auto& ref : gateWings) r.reflect(ref, "gateWings");
	for (auto& ref : gateWalls) r.reflect(ref, "gateWalls");
	for (auto& ref : gateNodes) r.reflect(ref, "gateNodes");
	for (auto& ref : gateHeroAnims) r.reflect(ref, "gateHeroAnims");
	for (auto& ref : gateSounds) r.reflect(ref, "gateSounds");
	r.reflect(gateSpots, "gateSpots");
	for (auto& ref : gateWays) r.reflect(ref, "gateWays");
	for (size_t i = 0; i < gateEvents.size(); ++i) r.reflect(gateEvents[i], ("gateEvent" + std::to_string(i + 1)).c_str(), this);
	r.reflect(gateCpnt, "gateCpnt");
	r.reflect(gateRumble, "gateRumble");
	r.reflect(gateUnk2, "gateUnk2");
	r.reflect(gateTalk, "gateTalk");
	for (auto& look : gateLooks) {
		r.reflect(look.camera, "gateCamera");
		r.reflect(look.numbers, "gateLook");
	}
}

std::vector<CKSceneNode*> GameOG::CKHkArHeroCage::looseNodes() const
{
	std::vector<CKSceneNode*> list;
	auto add = [&](auto& ref) {
		if (!ref.bound || !ref.get()) return;
		for (CKSceneNode* part = ref.get(); part; part = part->parent.get())	// a part of the cage, or of another one
			if (part == node.get() || std::find(list.begin(), list.end(), part) != list.end()) return;
		list.push_back(ref.get());
	};
	for (auto& ref : cageNodes) add(ref);
	for (auto& ref : cageParticles) add(ref);
	return list;
}

void GameOG::CKHkArHeroCage::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	CKHook::reflectMembers2(r, kenv);
	for (size_t i = 0; i < cageEvents.size(); ++i) r.reflect(cageEvents[i], ("cageEvent" + std::to_string(i + 1)).c_str(), this);
	r.reflectSize<uint8_t>(cageHeroAnims, "cageHeroAnims_size");
	for (auto& ref : cageHeroAnims) r.reflect(ref, "cageHeroAnims");
	for (auto& ref : cageAnims) r.reflect(ref, "cageAnims");
	r.reflect(cageSounds, "cageSounds");
	r.reflect(cagePilotAnims, "cagePilotAnims");
	for (auto& ref : cageGrounds) r.reflect(ref, "cageGrounds");
	for (auto& ref : cageNodes) r.reflect(ref, "cageNodes");
	r.reflect(cageSpots, "cageSpots");
	for (auto& ref : cageParticles) r.reflect(ref, "cageParticles");
	r.reflect(cageShadows, "cageShadows");
	r.reflect(cageShake, "cageShake");
	r.reflect(cageTalk, "cageTalk");
	r.reflect(cageUnk1, "cageUnk1");
	r.reflect(cageNumbers, "cageNumbers");
	r.reflect(cageFlags, "cageFlags");
	r.reflect(cageUnk2, "cageUnk2");
	r.reflect(cageBall, "cageBall");
	r.reflect(cageUnk3, "cageUnk3");
	r.reflect(cageCurves, "cageCurves");
	r.reflect(cageCamera, "cageCamera");
	r.reflect(cageUnk4, "cageUnk4");
	r.reflect(cageLooks1, "cageLooks1");
	r.reflect(cageLookNumbers1, "cageLookNumbers1");
	r.reflect(cageLooks2, "cageLooks2");
	r.reflect(cageLookNumbers2, "cageLookNumbers2");
	r.reflect(cageScreen, "cageScreen");
}

void GameOG::CKHkArSequenceMgr::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	CKHook::reflectMembers2(r, kenv);
	auto anim = [&](Anim& a) {
		r.reflect(a.list, "anim");
		r.reflect(a.a, "animUnk1");
		r.reflect(a.b, "animUnk2");
		r.reflect(a.c, "animUnk3");
		r.reflect(a.d, "animUnk4");
	};
	r.reflectSize<uint32_t>(sequences, "sequences_size");
	for (auto& s : sequences) {
		r.reflect(s.start, "start");
		for (auto& a : s.anims) anim(a);
		r.reflectSize<uint32_t>(s.moreAnims, "moreAnims_size");
		for (auto& a : s.moreAnims) anim(a);
		r.reflectSize<uint32_t>(s.sounds, "sounds_size");
		for (auto& a : s.sounds) {
			r.reflect(a.list, "sound");
			r.reflect(a.a, "soundUnk1");
			r.reflect(a.b, "soundUnk2");
			r.reflect(a.c, "soundUnk3");
			r.reflect(a.d, "soundUnk4");
		}
		r.reflect(s.unk1, "unk1");
		r.reflect(s.unk2, "unk2");
		r.reflect(s.unk3, "unk3");
		r.reflect(s.unk4, "unk4");
		r.reflect(s.unk5, "unk5");
		r.reflect(s.unk6, "unk6");
		r.reflect(s.unk7, "unk7");
		r.reflect(s.unk8, "unk8");
	}
	r.reflectSize<uint32_t>(phases, "phases_size");
	for (auto& p : phases) {
		r.reflect(p.a, "phaseUnk1");
		r.reflect(p.node, "phaseNode");
		r.reflect(p.b, "phaseUnk2");
	}
	r.reflect(camera, "camera");
	r.reflect(cameraSpots, "cameraSpots");
	for (size_t i = 0; i < sequenceEvents.size(); ++i) r.reflect(sequenceEvents[i], ("sequenceEvent" + std::to_string(i + 1)).c_str(), this);
	r.reflect(icon, "icon");
	r.reflect(particles, "particles");
	r.reflect(sizes, "sizes");
	r.reflect(unkEnd, "unkEnd");
	r.reflect(sounds, "sounds");
}

std::vector<CAnimationDictionary*> GameOG::CKHkArSequenceMgr::animLists() const
{
	std::vector<CAnimationDictionary*> list;
	auto add = [&](const Anim& a) {
		CAnimationDictionary* one = a.list.bound ? a.list.get() : nullptr;
		if (one && std::find(list.begin(), list.end(), one) == list.end()) list.push_back(one);
	};
	for (auto& s : sequences) {
		for (auto& a : s.anims) add(a);
		for (auto& a : s.moreAnims) add(a);
	}
	return list;
}

std::vector<CKSoundDictionaryID*> GameOG::CKHkArSequenceMgr::soundLists() const
{
	std::vector<CKSoundDictionaryID*> list;
	auto add = [&](const KPostponedRef<CKSoundDictionaryID>& ref) {
		CKSoundDictionaryID* one = ref.bound ? ref.get() : nullptr;
		if (one && std::find(list.begin(), list.end(), one) == list.end()) list.push_back(one);
	};
	for (auto& s : sequences)
		for (auto& a : s.sounds) add(a.list);
	add(sounds);
	return list;
}

void GameOG::CKArLightCpnt::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	r.reflect(lightFogs, "lightFogs");
	r.reflect(lightGlow, "lightGlow");
	r.reflect(lightUnk1, "lightUnk1");
	r.reflect(lightUnk2, "lightUnk2");
}

void GameOG::CKArLight::reflectLight(MemberListener& r, CKObject* user)
{
	r.reflect(lightFlags, "lightFlags");
	r.reflect(lightWidth, "lightWidth");
	r.reflect(lightRadius, "lightRadius");
	r.reflect(lightRange, "lightRange");
	r.reflect(lightDelay, "lightDelay");
	r.reflect(lightCpnt, "lightCpnt");
	r.reflect(lightTarget, "lightTarget");
	r.reflect(lightExit, "lightExit");
	r.reflect(lightOwner, "lightOwner");
	for (size_t i = 0; i < lightEvents.size(); ++i) r.reflect(lightEvents[i], ("lightEvent" + std::to_string(i + 1)).c_str(), user);
}

void GameOG::CKHkArLightRay::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	CKHook::reflectMembers2(r, kenv);
	reflectLight(r, this);
	r.reflect(rayAnims, "rayAnims");
	r.reflect(raySecond, "raySecond");
	r.reflect(rayStart, "rayStart");
	r.reflect(rayOpacity, "rayOpacity");
}

std::vector<CKSceneNode*> GameOG::CKHkArLightRay::looseNodes() const
{
	CKSceneNode* second = raySecond.bound ? raySecond.get() : nullptr;
	if (second && second->parent && second->parent->isSubclassOf<CSGSectorRoot>()) return { second };
	return {};
}

void GameOG::CKHkArReceptacle::Ring::reflectMembers(MemberListener& r)
{
	r.reflect(node, "ringNode");
	r.reflect(value, "ringValue");
}

void GameOG::CKHkArReceptacle::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	CKHook::reflectMembers2(r, kenv);
	reflectLight(r, this);
	r.reflect(receptacleEffect, "receptacleEffect");
	r.reflectSize<uint8_t>(receptacleRings, "receptacleRings_size");
	r.reflect(receptacleRings, "receptacleRings");
	r.reflect(receptacleUnk1, "receptacleUnk1");
	r.reflect(receptacleUnk2, "receptacleUnk2");
	r.reflect(receptacleSphere, "receptacleSphere");
	r.reflect(receptacleStart, "receptacleStart");
	r.reflect(receptacleSounds, "receptacleSounds");
}

void GameOG::CKHkArFixedMirror::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	CKHook::reflectMembers2(r, kenv);
	reflectLight(r, this);
	r.reflect(mirrorRays, "mirrorRays");
	r.reflect(mirrorAngle, "mirrorAngle");
	r.reflect(mirrorSphere, "mirrorSphere");
	r.reflect(mirrorNodes, "mirrorNodes");
	r.reflect(mirrorAim, "mirrorAim");
	r.reflectSize<uint32_t>(mirrorCurve, "mirrorCurve_size");
	r.reflect(mirrorCurve, "mirrorCurve");
	r.reflect(mirrorUnk, "mirrorUnk");
	r.reflect(mirrorSounds, "mirrorSounds");
}

void GameOG::CKHkArTurningMirror::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	CKHook::reflectMembers2(r, kenv);
	reflectLight(r, this);
	r.reflect(turnRay, "turnRay");
	r.reflect(turnNodes, "turnNodes");
	r.reflect(turnSpots, "turnSpots");
	r.reflect(turnSphere, "turnSphere");
	r.reflect(turnUnk1, "turnUnk1");
	r.reflect(turnSpeed, "turnSpeed");
	r.reflect(turnUpDown, "turnUpDown");
	r.reflect(turnSides, "turnSides");
	r.reflect(turnCamera, "turnCamera");
	r.reflect(turnUnk2, "turnUnk2");
	r.reflect(turnSounds, "turnSounds");
	for (size_t i = 0; i < turnEvents.size(); ++i) r.reflect(turnEvents[i], ("turnEvent" + std::to_string(i + 1)).c_str(), this);
	r.reflectSize<uint8_t>(turnHeroAnims, "turnHeroAnims_size");
	r.reflect(turnHeroAnims, "turnHeroAnims");
	r.reflect(turnNumbers1, "turnNumbers1");
	r.reflect(turnUnk3, "turnUnk3");
	r.reflect(turnNumbers2, "turnNumbers2");
	r.reflect(turnEffects, "turnEffects");
	r.reflect(turnGlow, "turnGlow");
	r.reflect(turnUnk4, "turnUnk4");
	r.reflectSize<uint32_t>(turnCurve, "turnCurve_size");
	r.reflect(turnCurve, "turnCurve");
	r.reflect(turnUnk5, "turnUnk5");
	r.reflect(turnNumbers3, "turnNumbers3");
}

void GameOG::CKGrpArMeca::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	CKGroup::reflectMembers2(r, kenv);
	r.reflectSize<uint16_t>(mecaCpnts, "mecaCpnts_size");
	r.reflect(mecaCpnts, "mecaCpnts");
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

void GameOG::CKArProjectile::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	CKProjectileTypeBase::reflectMembers2(r, kenv);
	r.reflect(numbers, "numbers");
	r.reflect(flags1, "flags1");
	r.reflect(hitEffect, "hitEffect");
	r.reflect(trailEffect, "trailEffect");
	r.reflect(trail, "trail");
	r.reflect(explosions, "explosions");
	r.reflect(flags2, "flags2");
	nodes.resize(ckptbpfxUnk0);	// the first byte says how many
	for (auto& node : nodes) r.reflect(node, "node");
	r.reflect(soundId, "soundId");
	r.reflect(sounds, "sounds");
	r.reflect(lastNumber, "lastNumber");
	r.reflect(lastFlag, "lastFlag");
}

void GameOG::CKArProjectileLink::reflectMembers2(MemberListener& r, KEnvironment* kenv)
{
	r.reflect(projectile, "projectile");
}
