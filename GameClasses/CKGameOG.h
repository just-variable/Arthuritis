#pragma once

#include "CoreClasses/CKHook.h"
#include "CoreClasses/CKGroup.h"
#include "CoreClasses/CKComponent.h"
#include "CKUtils.h"
#include "GameClasses/CKGameX2.h"

struct CAnimationDictionary;
struct CNode;
struct CSGHotSpot;
struct CKSoundDictionaryID;
struct CParticlesNodeFx;
struct CTrailNodeFx;

using CKQuakeCpnt = CKObject;
using CKQuakeCpntUpdater = CKObject;
using CKProjectileAccessor = CKObject;

namespace GameOG {
	struct CKHkLightRay : CKPartlyUnknown<CKHook, 3> {};
	struct CKHkLightReceptacle : CKPartlyUnknown<CKHook, 4> {};
	struct CKHkFixedMirror : CKPartlyUnknown<CKHook, 5> {};
	struct CKHkOrientableMirror : CKPartlyUnknown<CKHook, 8> {};
	struct CKHkPushStack : CKPartlyUnknown<CKHook, 12> {};
	struct CKHkPressionStoneGroup : CKPartlyUnknown<CKHook, 13> {};
	//struct CKHkPressionStone : CKPartlyUnknown<CKHook, 21> {};
	struct CKCameraBeacon : CKPartlyUnknown<CKHook, 22> {};
	struct CKHkSavePoint : CKPartlyUnknown<CKHook, 24> {};
	//struct CKHkA3Enemy : CKPartlyUnknown<CKHook, 25> {};
	struct CKHkBar : CKPartlyUnknown<CKHook, 29> {};
	struct CKHkPushObstacle : CKPartlyUnknown<CKHook, 33> {};
	struct CKHkPushStackType1 : CKPartlyUnknown<CKHook, 35> {};
	struct CKHkPushStackType2 : CKPartlyUnknown<CKHook, 36> {};
	struct CKHkButterflyBridge : CKPartlyUnknown<CKHook, 45> {};
	struct CKHkPushKillObject : CKPartlyUnknown<CKHook, 53> {};
	struct CKHkTrackerManager : CKPartlyUnknown<CKHook, 61> {};
	struct CKHkLinkedBeacon : CKPartlyUnknown<CKHook, 64> {};
	struct CKHkA3BurriedBonus : CKPartlyUnknown<CKHook, 67> {};
	struct CKHkScrapShower : CKPartlyUnknown<CKHook, 73> {};
	struct CKHkA3Compass : CKPartlyUnknown<CKHook, 77> {};
	struct CKHkLedge : CKPartlyUnknown<CKHook, 86> {};
	// The same in Arthur, where all of it is known. See facts/class-2-86.md
	struct CKHkArLedge : CKHookSubclass<CKHkArLedge, CKHook, 86> {
		std::array<float, 8> ledgeNumbers = {};
		KPostponedRef<CKSceneNode> ledgeModel;
		KPostponedRef<CDynamicGround> ledgeGround;
		KPostponedRef<CKSoundDictionaryID> ledgeSounds;
		std::array<kobjref<CKObject>, 6> ledgeEffects;
		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
	};
	struct CKGrpArPushStack;
	// Block to push and stack in Arthur. See facts/class-2-12.md
	struct CKHkArPushStack : CKHookSubclass<CKHkArPushStack, CKHook, 12> {
		uint8_t blockUnk0 = 0;
		std::array<uint32_t, 3> blockUnk1 = {};
		std::array<float, 12> blockNumbers = {};
		uint8_t blockUnk2 = 0;
		std::array<float, 4> blockNumbers2 = {};
		kobjref<CKGrpArPushStack> blockGroup;
		KPostponedRef<CKSoundDictionaryID> blockSounds;
		kobjref<CKObject> blockUnk3;
		KPostponedRef<CDynamicGround> blockGround;
		std::array<KPostponedRef<CKSceneNode>, 3> blockEffects;	// moving, hitting, coming back
		kobjref<CKHook> blockOther;
		KPostponedRef<CKSceneNode> blockPart;
		kobjref<CKObject> blockSpot;
		std::array<kobjref<CKObject>, 2> blockUnk4;
		std::array<EventNode, 9> blockEvents;
		Vector3 blockStart, blockEnd, blockDirection;
		kobjref<CKObject> blockShadow, blockTalk;
		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
	};
	// Bar to swing on in Arthur. See facts/class-2-29.md
	struct CKHkArBar : CKHookSubclass<CKHkArBar, CKHook, 29> {
		std::vector<KPostponedRef<CKObject>> barHeroAnims;
		KPostponedRef<CKObject> barAnims;
		KPostponedRef<CKSoundDictionaryID> barSounds;
		std::array<KPostponedRef<CGround>, 3> barGrounds;
		std::array<KPostponedRef<CKSceneNode>, 3> barNodes;	// base, rope and bar. Rope and bar are not parts of the base
		KPostponedRef<CKSceneNode> barWeight;
		float barUnk1 = 0.0f;
		kobjref<CKObject> barSphere;
		std::array<kobjref<CKObject>, 4> barSpots;
		kobjref<CKObject> barCamera;
		float barUnk2 = 0.0f; uint32_t barUnk3 = 0; float barUnk4 = 0.0f; uint8_t barUnk5 = 0;
		std::array<float, 11> barNumbers = {};
		uint8_t barUnk6 = 0;
		std::array<float, 4> barNumbers2 = {};
		std::vector<std::array<float, 2>> barCurve;
		std::array<float, 3> barNumbers3 = {};
		std::array<EventNode, 5> barEvents;
		std::array<float, 2> barNumbers4 = {};
		uint8_t barUnk7 = 0;
		std::array<float, 5> barNumbers5 = {};
		std::array<uint8_t, 3> barUnk8 = {};
		float barUnk9 = 0.0f; uint32_t barUnk10 = 0;
		KPostponedRef<CKSceneNode> barExtra1, barExtra2;
		uint32_t barUnk11 = 0;
		KPostponedRef<CKSceneNode> barExtra3;
		std::array<std::string, 2> barTexts;
		std::array<uint8_t, 4> barUnk12 = {};
		std::array<float, 7> barNumbers6 = {};
		uint32_t barUnk13 = 0; uint8_t barUnk14 = 0;
		std::array<kobjref<CKObject>, 3> barTalk;
		std::vector<CKSceneNode*> looseNodes() const;	// rope and bar
		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
	};
	// Drawer bridge in Arthur. See facts/class-2-45.md
	struct CKHkArBridge : CKHookSubclass<CKHkArBridge, CKHook, 45> {
		struct Drawer { KPostponedRef<CGround> groundA; KPostponedRef<CKSceneNode> model; KPostponedRef<CGround> groundB; };
		struct Part { KPostponedRef<CGround> ground; KPostponedRef<CKSceneNode> model; };
		std::vector<Drawer> bridgeDrawers;
		std::array<float, 5> bridgeNumbers = {};
		std::vector<Part> bridgeParts;
		KPostponedRef<CKSoundDictionaryID> bridgeSounds;
		std::array<EventNode, 3> bridgeEvents;
		std::array<uint8_t, 2> bridgeUnk1 = {};
		float bridgeUnk2 = 0.0f;
		std::array<kobjref<CKPFGraphTransition>, 4> bridgeWays;	// ways on the walking maps, only while it is open
		uint8_t bridgeUnk3 = 0;
		KPostponedRef<CGround> bridgeWall;	// only while it is closed
		float bridgeUnk4 = 0.0f;
		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
	};
	// Shakes the camera
	struct CKArQuake : CKMRSubclass<CKArQuake, CKComponent, 42> {
		kobjref<CKObject> quake;
		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
	};
	// The camera looks at a place while a hero is close to it
	struct CKHkArCameraBeacon : CKHookSubclass<CKHkArCameraBeacon, CKHook, 22> {
		std::array<uint8_t, 2> beaconUnk1 = {};
		kobjref<CKObject> beaconArea;
		Vector3 beaconPlace;
		float beaconAngle = 0.0f; uint8_t beaconUnk2 = 0; float beaconUnk3 = 0.0f;
		std::array<EventNode, 2> beaconEvents;
		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
	};
	// The buttons to press in the right moment, to beat a brute or a flying enemy: steps, camera, icon and sounds. See facts/button-sequences.md
	struct CKHkArSequenceMgr : CKHookSubclass<CKHkArSequenceMgr, CKHook, 99> {
		struct Anim { KPostponedRef<CAnimationDictionary> list; float a = 0.0f; uint8_t b = 0; uint32_t c = 0; int32_t d = 0; };
		struct Sound { KPostponedRef<CKSoundDictionaryID> list; uint8_t a = 0; float b = 0.0f, c = 0.0f; uint32_t d = 0; };
		struct Sequence {
			std::array<float, 2> start;
			std::array<Anim, 4> anims;
			std::vector<Anim> moreAnims;
			std::vector<Sound> sounds;
			std::array<uint32_t, 2> unk1;
			std::array<uint8_t, 5> unk2;
			std::array<uint32_t, 4> unk3;
			std::array<uint8_t, 2> unk4;
			std::array<float, 2> unk5;
			uint8_t unk6 = 0;
			std::array<float, 2> unk7;
			uint32_t unk8 = 0;
		};
		struct Phase { uint8_t a = 0; KPostponedRef<CKSceneNode> node; uint32_t b = 0; };
		std::vector<Sequence> sequences;
		std::vector<Phase> phases;
		kobjref<CKObject> camera;
		std::array<kobjref<CSGHotSpot>, 5> cameraSpots;
		std::array<EventNode, 5> sequenceEvents;
		kobjref<CKObject> icon;
		std::array<kobjref<CKObject>, 3> particles;
		std::array<float, 6> sizes;
		uint32_t unkEnd = 0;
		KPostponedRef<CKSoundDictionaryID> sounds;
		std::vector<CAnimationDictionary*> animLists() const;	// each one once
		std::vector<CKSoundDictionaryID*> soundLists() const;
		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
	};
	// What a level has once for all its locked gates: dust and a shake
	struct CKArFightDoorCpnt : CKMRSubclass<CKArFightDoorCpnt, CKComponent, 20> {
		std::array<kobjref<CKSceneNode>, 4> gateEffects;
		kobjref<CKObject> gateShake;
		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
	};
	// Gate with padlocks, which belongs to a fight. See facts/how-to-add-a-locked-gate.md
	struct CKHkArFightDoor : CKHookSubclass<CKHkArFightDoor, CKHook, 56> {
		uint8_t gatePadlocks = 0, gateStart1 = 0, gateStart2 = 0;
		uint32_t gateUnk1 = 0;
		std::array<float, 16> gateNumbers = {};
		std::vector<std::array<float, 2>> gateCurve;
		std::array<float, 6> gateNumbers2 = {};
		std::vector<KPostponedRef<CKSceneNode>> gateWings;
		std::vector<KPostponedRef<CGround>> gateWalls;
		std::vector<KPostponedRef<CKSceneNode>> gateNodes;	// the padlocks, the key and the bar
		std::vector<KPostponedRef<CAnimationDictionary>> gateHeroAnims;
		std::vector<KPostponedRef<CKSoundDictionaryID>> gateSounds;	// one for each wing, and one more
		std::array<kobjref<CSGHotSpot>, 2> gateSpots;
		std::vector<kobjref<CKPFGraphTransition>> gateWays;	// two for each wing
		std::array<EventNode, 9> gateEvents;
		kobjref<CKArFightDoorCpnt> gateCpnt;
		kobjref<CKObject> gateRumble, gateUnk2, gateTalk;
		struct Look { kobjref<CKHkArCameraBeacon> camera; std::array<float, 2> numbers = {}; };
		std::array<Look, 2> gateLooks;	// at the gate and at the key
		CKSceneNode* key() const;	// not a part of the gate, only the sector is above it
		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
	};
	// The cage that enemies carry caught heroes to, with the mosquito that holds it on a rope. See facts/hero-cage.md
	struct CKHkArHeroCage : CKHookSubclass<CKHkArHeroCage, CKHook, 28> {
		enum { START_UP = 1, AGAIN_UP = 2, START_VISIBLE = 4, AGAIN_VISIBLE = 8 };	// at the start of the level, and when the player starts again
		enum { TIME = 4, LOW = 7, HIGH = 8, WAITING = 11, GONE = 21 };	// places in cageNumbers: seconds, and metres above its place
		std::array<EventNode, 9> cageEvents;	// 7: game over, 8: the leader took it down, 9: a hero is thrown in
		std::vector<KPostponedRef<CAnimationDictionary>> cageHeroAnims;
		std::array<KPostponedRef<CAnimationDictionary>, 4> cageAnims;	// cage, mosquito, propeller, rope
		KPostponedRef<CKSoundDictionaryID> cageSounds;
		KPostponedRef<CAnimationDictionary> cagePilotAnims;	// in the level file in the game
		std::array<KPostponedRef<CGround>, 3> cageGrounds;	// above, below, to climb
		std::array<KPostponedRef<CKSceneNode>, 7> cageNodes;	// mosquito, propeller, its effect, rope, branch, dust, pilot
		std::array<kobjref<CSGHotSpot>, 5> cageSpots;
		std::array<KPostponedRef<CKSceneNode>, 2> cageParticles;
		std::array<kobjref<CKObject>, 2> cageShadows;
		kobjref<CKObject> cageShake, cageTalk, cageUnk1;
		std::array<float, 31> cageNumbers = {};
		uint8_t cageFlags = 0;
		uint32_t cageUnk2 = 0;
		kobjref<CKSceneNode> cageBall;
		std::array<uint8_t, 9> cageUnk3 = {};
		std::array<uint32_t, 92> cageCurves = {};
		kobjref<CKHkArCameraBeacon> cageCamera;
		std::array<float, 2> cageUnk4 = {};
		std::array<kobjref<CKObject>, 2> cageLooks1;
		std::array<uint32_t, 2> cageLookNumbers1 = {};
		std::array<kobjref<CKObject>, 2> cageLooks2;
		std::array<float, 4> cageLookNumbers2 = {};
		std::array<kobjref<CKObject>, 5> cageScreen;	// light and colours of the screen, and the shaking of the controller
		std::vector<CKSceneNode*> looseNodes() const;	// all its models except the cage itself
		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
	};
	// ---- Light puzzles in Arthur. See facts/light-puzzles-how.md ----

	// What a level has once for all its light things: it draws the rays and finds what they hit
	struct CKArLightCpnt : CKMRSubclass<CKArLightCpnt, CKComponent, 7> {
		std::array<kobjref<CKSceneNode>, 10> lightFogs;	// at most ten rays are drawn
		kobjref<CKSceneNode> lightGlow;
		float lightUnk1 = 0.0f; std::array<uint8_t, 2> lightUnk2 = {};
		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
	};
	// All light things begin with this
	struct CKArLight {
		enum { LISTED = 2, IS_ON = 8 };
		uint8_t lightFlags = 0;
		float lightWidth = 1.0f, lightRadius = 2.0f;	// a ray that passes closer than the radius hits it
		float lightRange = 150.0f, lightDelay = 0.0f;	// metres, seconds
		kobjref<CKArLightCpnt> lightCpnt;
		kobjref<CSGHotSpot> lightTarget, lightExit;	// where rays hit, and where they leave
		kobjref<CKHook> lightOwner;	// the mirror a ray belongs to
		std::array<EventNode, 2> lightEvents;	// on, off
		void reflectLight(MemberListener& r, CKObject* user);
	};
	struct CKHkArLightRay : CKHookSubclass<CKHkArLightRay, CKHook, 3>, CKArLight {
		std::array<KPostponedRef<CKObject>, 2> rayAnims;
		KPostponedRef<CKSceneNode> raySecond;
		uint8_t rayStart = 3, rayOpacity = 254;	// start: bits 0 and 1, on at the beginning
		std::vector<CKSceneNode*> looseNodes() const;	// the second model is not a part of the first
		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
	};
	struct CKHkArReceptacle : CKHookSubclass<CKHkArReceptacle, CKHook, 4>, CKArLight {
		struct Ring { KPostponedRef<CKSceneNode> node; float value = 0.0f; void reflectMembers(MemberListener& r); };
		KPostponedRef<CKSceneNode> receptacleEffect;
		std::vector<Ring> receptacleRings;
		uint8_t receptacleUnk1 = 0; float receptacleUnk2 = 0.0f;
		kobjref<CKObject> receptacleSphere;
		uint8_t receptacleStart = 0;	// bits 0 and 1, gets light at the beginning
		KPostponedRef<CKSoundDictionaryID> receptacleSounds;
		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
	};
	struct CKHkArFixedMirror : CKHookSubclass<CKHkArFixedMirror, CKHook, 5>, CKArLight {
		std::array<kobjref<CKHkArLightRay>, 2> mirrorRays;	// for two rays that come in
		float mirrorAngle = 90.0f;	// a ray from further aside is not reflected
		kobjref<CKObject> mirrorSphere;
		std::array<KPostponedRef<CKSceneNode>, 2> mirrorNodes;	// the base, and the effect
		kobjref<CKHook> mirrorAim;	// it sends the light there. Empty: like a real mirror
		std::vector<std::array<float, 2>> mirrorCurve;
		float mirrorUnk = 0.0f;
		KPostponedRef<CKSoundDictionaryID> mirrorSounds;
		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
	};
	// Mirror that heroes can turn
	struct CKHkArTurningMirror : CKHookSubclass<CKHkArTurningMirror, CKHook, 8>, CKArLight {
		kobjref<CKHkArLightRay> turnRay;
		std::array<KPostponedRef<CKSceneNode>, 6> turnNodes;
		std::array<kobjref<CSGHotSpot>, 4> turnSpots;	// where the hero gets on, stands and holds the cranks
		kobjref<CKObject> turnSphere;
		float turnUnk1 = 3.0f, turnSpeed = 80.0f;	// degrees in a second
		float turnUpDown = 80.0f, turnSides = 140.0f;	// degrees from one end to the other
		kobjref<CKObject> turnCamera;	// camera sector (12,8), can be empty
		float turnUnk2 = 10.0f;
		KPostponedRef<CKSoundDictionaryID> turnSounds;
		std::array<EventNode, 4> turnEvents;	// two that no level uses, hero gets on, hero gets off
		std::vector<KPostponedRef<CKObject>> turnHeroAnims;
		std::array<float, 6> turnNumbers1 = {};
		uint8_t turnUnk3 = 200;
		std::array<float, 3> turnNumbers2 = {};
		std::array<kobjref<CKObject>, 2> turnEffects;	// particles
		KPostponedRef<CKSceneNode> turnGlow;
		float turnUnk4 = 0.0f;
		std::vector<std::array<float, 2>> turnCurve;	// how the glow flickers
		uint32_t turnUnk5 = 0;
		std::array<float, 2> turnNumbers3 = {};
		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
	};
	struct CKHkHeroBall : CKPartlyUnknown<CKHook, 88> {};
	struct CKHkHeroBallSpawner : CKPartlyUnknown<CKHook, 91> {};
	//struct CKHkDoor : CKPartlyUnknown<CKHook, 101> {};
	//struct CKHkCrumblyZone : CKPartlyUnknown<CKHook, 102> {};
	struct CKHkHeroActivator : CKPartlyUnknown<CKHook, 104> {};
	struct CKHkPxObject : CKPartlyUnknown<CKHook, 107> {};
	//struct CKHkBasicBonus : CKPartlyUnknown<CKHook, 114> {};
	struct CKHkA3Hero : CKPartlyUnknown<CKHook, 117> {};
	struct CKHkA3StepPlatformAirlock : CKPartlyUnknown<CKHook, 118> {};
	struct CKHkA3BirdZone : CKPartlyUnknown<CKHook, 119> {};
	struct CKHkA3Bird : CKPartlyUnknown<CKHook, 120> {};
	struct CKHkA3BirdCage : CKPartlyUnknown<CKHook, 121> {};
	struct CKHkEnemyTarget : CKPartlyUnknown<CKHook, 122> {};
	struct CKHkA3SoundActivator : CKPartlyUnknown<CKHook, 124> {};
	struct CKHkCounterWithDisplay : CKPartlyUnknown<CKHook, 126> {};
	struct CKHkA3PotionSpawner : CKPartlyUnknown<CKHook, 127> {};
	struct CKHkOlympicGameFrog : CKPartlyUnknown<CKHook, 128> {};
	struct CKHkFrogBall : CKPartlyUnknown<CKHook, 129> {};
	struct CKHkCrapombeBall : CKPartlyUnknown<CKHook, 130> {};
	struct CKHkBonusDistributor : CKPartlyUnknown<CKHook, 131> {};
	struct CKHkOlympicGameChar : CKPartlyUnknown<CKHook, 133> {};
	struct CKHkChar : CKPartlyUnknown<CKHook, 134> {};
	struct CKHkOlympicGameArena : CKPartlyUnknown<CKHook, 135> {};
	struct CKHkLaunchQuakeCamera : CKPartlyUnknown<CKHook, 136> {};
	struct CKHkOlympicGameJump : CKPartlyUnknown<CKHook, 137> {};
	struct CKHkMoss : CKPartlyUnknown<CKHook, 138> {};
	struct CKHkA3Moss : CKPartlyUnknown<CKHook, 139> {};
	struct CKHkOlympicGameJavelin : CKPartlyUnknown<CKHook, 140> {};
	struct CKHkOlympicGameRope : CKPartlyUnknown<CKHook, 141> {};
	struct CKHkOlympicGameHammer : CKPartlyUnknown<CKHook, 142> {};
	struct CKHkOlympicGameRace : CKPartlyUnknown<CKHook, 143> {};
	struct CKHkOlympicGameMusicalFight : CKPartlyUnknown<CKHook, 144> {};
	struct CKHkA3SeparationManager : CKPartlyUnknown<CKHook, 145> {};
	struct CKHkA3DDR : CKPartlyUnknown<CKHook, 146> {};
	struct CKHkA3PassManager : CKPartlyUnknown<CKHook, 149> {};
	//struct CKHkTelepher : CKPartlyUnknown<CKHook, 158> {};
	//struct CKHkTelepherTowed : CKPartlyUnknown<CKHook, 159> {};
	//struct CKHkMovableCharacter : CKPartlyUnknown<CKHook, 208> {};
	//struct CKHkCrumblyZoneAnimated : CKPartlyUnknown<CKHook, 230> {};
	//struct CKHkDynamicObject : CKPartlyUnknown<CKHook, 231> {};
	//struct CKHkPlatform : CKPartlyUnknown<CKHook, 233> {};
	//struct CKHkWeatherCenter : CKPartlyUnknown<CKHook, 234> {};
	//struct CKHkParticlesSequencer : CKPartlyUnknown<CKHook, 251> {};
	//struct CKHkRollingBarrel : CKPartlyUnknown<CKHook, 256> {};
	//struct CKHkFoldawayBridge : CKPartlyUnknown<CKHook, 257> {};

	//struct CKGroupRoot : CKPartlyUnknown<CKGroup, 1> {};
	struct CKGrpStorage : CKPartlyUnknown<CKGroup, 8> {};
	struct CKGrpPushStack : CKPartlyUnknown<CKGroup, 9> {};
	// The same in Arthur: one for every sector with push blocks, unk2 is the number of the sector. See facts/class-4-9.md
	struct CKGrpArPushStack : CKReflectableGroupSubclass<CKGrpArPushStack, CKGroup, 9> {
		uint32_t stackUnk1 = 0;
		KPostponedRef<CKObject> stackAnims;
		std::array<kobjref<CKSceneNode>, 3> stackClones;
		std::array<KPostponedRef<CKObject>, 3> stackHeroAnims;
		KPostponedRef<CKSoundDictionaryID> stackSounds;
		std::array<kobjref<CKObject>, 15> stackSpots;
		std::array<KPostponedRef<CKSceneNode>, 3> stackEffects;	// stacked, blocked, arrow
		std::array<uint32_t, 3> stackUnk2 = {};
		uint8_t stackUnk3 = 0;
		float stackUnk4 = 0.0f; uint32_t stackUnk5 = 0; float stackUnk6 = 0.0f; uint32_t stackUnk7 = 0;
		std::array<float, 2> stackUnk8 = {};
		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
		void onLevelLoaded(KEnvironment* kenv) override;
	};
	// All mechanisms of a level, and what they share
	struct CKGrpArMeca : CKReflectableGroupSubclass<CKGrpArMeca, CKGroup, 6> {
		std::vector<kobjref<CKObject>> mecaCpnts;
		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
	};
	struct CKGrpA3BurriedBonus : CKPartlyUnknown<CKGroup, 16> {};
	//struct CKGrpSquad : CKPartlyUnknown<CKGroup, 24> {};
	//struct CKGrpA3BonusPool : CKPartlyUnknown<CKGroup, 31> {};
	struct CKGrpA3Hero : CKPartlyUnknown<CKGroup, 32> {};
	struct CKGrpA3Meca : CKPartlyUnknown<CKGroup, 33> {};
	struct CKGrpA3BirdCage : CKPartlyUnknown<CKGroup, 34> {};
	struct CKGrpA3LevelPotion : CKPartlyUnknown<CKGroup, 35> {};
	//struct CKGrpPoolSquad : CKPartlyUnknown<CKGroup, 44> {};
	//struct CKGrpBonusPool : CKPartlyUnknown<CKGroup, 61> {};
	//struct CKGrpLevelManager : CKPartlyUnknown<CKGroup, 89> {};
	//struct CKGrpBonus : CKPartlyUnknown<CKGroup, 92> {};
	//struct CKGrpA3Enemy : CKPartlyUnknown<CKGroup, 94> {};
	//struct CKGrpFightZone : CKPartlyUnknown<CKGroup, 95> {};
	//struct CKGrpMecaLast : CKPartlyUnknown<CKGroup, 98> {};
	//struct CKCommonBaseGroup : CKPartlyUnknown<CKGroup, 99> {};
	//struct CKFightZoneSectorGrpRoot : CKPartlyUnknown<CKGroup, 100> {};

	struct CKEnemySectorCpnt;

	struct CKHkA3Enemy : CKMRSubclass<CKHkA3Enemy, CKHook, 25> {
		//uint8_t ckhaeUnk0;
		std::vector<kobjref<CKEnemySectorCpnt>> ckhaeEnemySectorCpnts;
		//uint8_t ckhaeUnk3 = 1;
		std::vector<uint16_t> ckhaeShortsList;
		//uint8_t ckhaeUnk5;
		std::vector<uint16_t> ckhaeUnk6;
		//uint8_t ckhaeUnk7 = 0;
		std::vector<uint16_t> ckhaeUnk7; // unused?
		//uint8_t ckhaeUnk8;
		std::vector<kobjref<CKSceneNode>> ckhaeBoundingShapes;
		uint8_t ckhaeUnk19 = 0; // usually 4
		std::vector<uint8_t> ckhaeUnk20; // count ckhaeUnk19
		std::vector<uint8_t> ckhaeUnk21; // count ckhaeUnk19
		std::vector<uint16_t> ckhaeUnk22; // same count as bounding shapes
		//uint8_t ckhaeUnk23;
		struct Thing1 {
			// divided in 3 segments, each stored in its own vector in the game
			uint16_t ckhaeUnk24;
			uint8_t ckhaeUnk25;
			uint8_t ckhaeUnk26;
			uint8_t ckhaeUnk27;
			//
			float ckhaeUnk32 = 1.0f;
			//
			Vector3 ckhaeUnk33;
		};
		std::vector<Thing1> ckhaeThings1;
		//uint8_t ckhaeUnk34;
		std::vector<kobjref<CParticlesNodeFx>> ckhaeParticleNodes;
		std::vector<uint16_t> ckhaeUnk41; // same count as particle nodes
		//uint8_t ckhaeUnk42;
		std::vector<kobjref<CTrailNodeFx>> ckhaeTrailNodes;
		uint8_t ckhaeUnk46 = 0; // TODO similar to particle nodes, list of objrefs then list of shorts
		uint8_t ckhaeUnk47;
		kobjref<CKObject> ckhaeUnk48;
		kobjref<CKObject> ckhaeUnk49;
		Vector3 ckhaeUnk50;
		// [ composed class (TODO which one?)
		float ckhaeUnk51;
		int32_t ckhaeUnk52;
		float ckhaeUnk53;
		float ckhaeUnk54;
		float ckhaeUnk55;
		float ckhaeUnk56;
		// ]
		float ckhaeUnk57;
		float ckhaeUnk58;
		kobjref<CKObject> ckhaeUnk59;
		kobjref<CKShadowCpnt> ckhaeUnk60;
		//uint8_t ckhaeUnk61;
		std::vector<Vector3> ckhaeUnk62;
		// ^ base, v subclass
		kobjref<CKQuakeCpntUpdater> ckhaeUnk63;
		kobjref<CKCameraBeacon> ckhaeUnk64;
		std::array<float, 9> ckhaeUnk65;
		int32_t ckhaeUnk66;
		std::string ckhaeUnkString;
		kobjref<CKProjectileAccessor> ckhaeUnk69;
		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
	};

	struct CKGrpA3Enemy : CKReflectableGroupSubclass<CKGrpA3Enemy, GameX2::IKGrpEnemy, 94> {
		kobjref<CKQuakeCpnt> quakeCpnt;
		EventNode evt1, evt2, evt3, evt4, evt5, evt6, evt7, evt8;

		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
	};

	struct CKEnemySectorCpnt : CKMRSubclass<CKEnemySectorCpnt, CKComponent, 14> {
		uint8_t numModels = 0;
		std::vector<KPostponedRef<CKSceneNode>> ckescSceneNodes;	// in the file of its sector, like the controllers
		std::vector<KPostponedRef<CAnimationDictionary>> ckescAnimDicts;
		std::vector<KPostponedRef<CKObject>> ckescBlenderControllers;
		//uint8_t ckescUnk4;
		std::vector<KPostponedRef<CNode>> ckescUnk5;
		//uint8_t ckescUnk12;
		std::vector<KPostponedRef<CSGHotSpot>> ckescUnk13;
		//uint8_t ckescUnk32 = 0;
		std::vector<kobjref<CKObject>> ckescUnused1;
		KPostponedRef<CKSoundDictionaryID> ckescSoundDict;
		uint8_t ckescNumDunno = 0;
		std::vector<KPostponedRef<CKObject>> ckescUnused2;	// used in Arthur: animation lists of the three heroes when it grabs them
		std::vector<kobjref<CKObject>> ckescUnused3;
		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
	};

	// Arthur: what an enemy (2,25) and a rider (2,32) start with: one look for the common part and for each sector, or none
	struct CKHkArEnemy : CKMRSubclass<CKHkArEnemy, CKHook, 32> {
		std::vector<kobjref<CKEnemySectorCpnt>> looks;
		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
		void onLevelLoaded(KEnvironment* kenv) override;
	};

	// Arthur: a soldier. The levels have a few of them, fight zones use them again and again. See arthur-research/layouts/2_25.txt
	struct CKHkArSoldier : CKMRSubclass<CKHkArSoldier, CKHkArEnemy, 25> {
		std::vector<std::pair<uint8_t, uint8_t>> setA, setB;
		uint8_t setBEnd = 0;
		std::vector<kobjref<CKObject>> shapes;			// for hits
		std::array<uint8_t, 9> codes;
		std::vector<uint8_t> tagValues;
		uint8_t tagEnd = 0;
		std::vector<kobjref<CKObject>> effects;
		std::array<uint8_t, 28> someBytes;
		std::vector<uint8_t> moreBytes;
		uint8_t unkC = 0;
		kobjref<CKObject> trail;
		uint8_t unkD = 0, kind = 0;						// 0 = small, 1 = flying, 2 = brute
		kobjref<CKObject> unkE, unkF;
		Vector3 position;
		float unkG; uint32_t unkH; float unkI;
		std::array<uint8_t, 4> unkJ;
		float unkK, unkL;
		kobjref<CKObject> unkM;
		Vector3 homePosition, homeDirection, unkN;
		uint32_t unkO;
		kobjref<CKObject> shadow;
		std::vector<Vector3> offsets;
		kobjref<CKObject> gauge;
		uint8_t unkEnd = 0;
		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
	};

	// Arthur: settings of an enemy kind, used by the pools. The numbers have no names yet, see arthur-research/layouts/6_36.txt
	struct CKArEnemyCpnt : CKMRSubclass<CKArEnemyCpnt, CKComponent, 36> {
		struct Effect {
			struct Step { uint32_t id; float a, b; };
			std::vector<Step> steps;
			std::array<uint8_t, 9> colors;
			std::array<float, 3> numbers;
			uint8_t end;
		};
		std::array<uint8_t, 116> settings1;
		std::string text1, text2;
		std::array<uint8_t, 206> settings2;
		kobjref<CKObject> link1;						// (12,123)
		std::vector<Effect> effects;
		std::array<uint8_t, 152> settings3;
		std::array<kobjref<CKObject>, 5> sets;			// (6,26)
		kobjref<CKObject> link2;						// (12,120)
		std::array<float, 3> settings4;
		std::array<kobjref<CKObject>, 4> links3;		// (12,106)
		kobjref<CKObject> link4, link5;					// (12,274), (12,281)
		std::array<kobjref<CKObject>, 3> shakes;		// (6,42)
		std::array<kobjref<CKObject>, 3> links6;		// (12,51)
		std::array<uint8_t, 53> settings5;
		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
	};

	// Arthur: something that flies, like the arrow of an archer. There is one node for each that can be in the air at the same time
	struct CKArProjectile : CKMRSubclass<CKArProjectile, CKProjectileTypeBase, 80> {
		std::array<float, 9> numbers;
		std::array<uint8_t, 2> flags1;
		kobjref<CKObject> hitEffect, trailEffect, trail;
		std::array<kobjref<CKObject>, 3> explosions;
		std::array<uint8_t, 3> flags2;
		std::vector<kobjref<CNode>> nodes;
		int32_t soundId = -1;
		kobjref<CKSoundDictionaryID> sounds;
		float lastNumber = 0.0f;
		uint8_t lastFlag = 0;
		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
	};

	// Arthur: which of them a thing uses
	struct CKArProjectileLink : CKMRSubclass<CKArProjectileLink, CKReflectableLogic, 120> {
		kobjref<CKObject> projectile;
		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
	};

	// Arthur: the enemy group, one per level
	struct CKGrpArEnemy : CKReflectableGroupSubclass<CKGrpArEnemy, GameX2::IKGrpEnemy, 94> {
		struct Fight {
			kobjref<GameX2::CKGrpFightZone> zone;
			std::array<kobjref<CKObject>, 9> links;		// cage, locked gate, squad?, two cameras, ?, three camera shakes
			std::array<float, 8> times;
			uint8_t flag1 = 0, flag2 = 0;
			std::array<kobjref<CKObject>, 4> moreLinks;	// two sequence managers, two speed curves
		};
		std::vector<Fight> fights;
		std::array<uint32_t, 5> numbers;
		std::array<uint8_t, 23> codes;
		std::array<EventNode, 33> events;
		kobjref<CKObject> camera;
		float endValue = 0.0f;
		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
	};

	struct CKA3EnemyCpnt : CKMRSubclass<CKA3EnemyCpnt, GameX2::CKEnemyCpnt, 36> {
		int32_t ckaecUnk0;
		int32_t ckaecUnk1;
		float ckaecUnk2;
		float ckaecUnk3;
		float ckaecUnk4;
		float ckaecUnk5;
		float ckaecUnk6;
		int32_t ckaecUnk7;
		float ckaecUnk8;
		float ckaecUnk9;
		float ckaecUnk10;
		int32_t ckaecUnk11;
		std::array<float, 3> ckaecUnk12;
		std::array<float, 3> ckaecUnk13;
		float ckaecUnk14;
		//int32_t ckaecUnk15;
		struct SES {
			uint8_t ckaecUnk28;
			float ckaecUnk29;
			float ckaecUnk30;
			int32_t ckaecUnk31;
			float ckaecUnk32;
			float ckaecUnk33;
			float ckaecUnk34;
			float ckaecUnk35;
			float ckaecUnk36;
			int32_t ckaecUnk37;
			kobjref<CKProjectileAccessor> ckaecUnk38;
			float ckaecUnk39;
		};
		std::vector<SES> seses;
		kobjref<CKExplosionFxData> ckaecUnk40;
		kobjref<CKExplosionFxData> ckaecUnk41;
		kobjref<CKExplosionFxData> ckaecUnk42;
		kobjref<CKExplosionFxData> ckaecUnk43;
		kobjref<CKExplosionFxData> ckaecUnk44;
		float ckaecUnk45;
		float ckaecUnk46;
		float ckaecUnk47;
		float ckaecUnk48;
		float ckaecUnk49;
		float ckaecUnk50;
		float ckaecUnk51;
		float ckaecUnk52;
		float ckaecUnk53;
		float ckaecUnk54;
		float ckaecUnk55;
		float ckaecUnk56;
		float ckaecUnk57;
		float ckaecUnk58;
		float ckaecUnk59;
		float ckaecUnk60;
		float ckaecUnk61;
		float ckaecUnk62;
		float ckaecUnk63;
		float ckaecUnk64;
		float ckaecUnk65;
		float ckaecUnk66;
		float ckaecUnk67;
		float ckaecUnk68;
		float ckaecUnk69;
		float ckaecUnk70;
		float ckaecUnk71;
		float ckaecUnk72;
		float ckaecUnk73;
		kobjref<CKObject> ckaecUnk74;
		kobjref<CKObject> ckaecUnk75;

		void reflectMembers2(MemberListener& r, KEnvironment* kenv);
	};
}