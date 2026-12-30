# How to find what a command does in the game code

Found 2026-12-29 by reading `GameModule.elb` of the disc version (a normal 32-bit program, image base 0x400000). Read only, nothing was run or changed.

**Confirmed**
- Every type of object is registered with one call to **0x4B7FD0**. Just before it, the code pushes the class name, helper functions, the create function, a number, the id and the category. For the door: 0x54DDD0 pushes "CKHkDoor", id 0x65 (101), category 2.
- There are 432 such calls, so all types can be linked to their code. No type of the unknown list is missing.
- The create function leads to the constructor, which writes the address of the function table into the object.
- **The command handler is entry 6 of that table (offset 0x18)**, for every type.
- It is called with the command number and a pointer to the value.

**Steps for any type**
1. Make a text of the code: `dumpbin /disasm:nobytes` on a copy of the file.
2. Search the calls to 0x4B7FD0 and take the one with the category and id of the type.
3. Follow the create function (pushed just before the number, the id and the category) to the constructor. The last table address written to the start of the object is the right one. Earlier ones belong to parent types.
4. Read the address at table + 0x18.
5. Follow the code for the one command. Compares are often written as a subtraction and a jump table, so follow the number step by step.
6. If the handler calls another handler first, the command may be handled there. The hero (2,10) passes its commands to 0x4E9AE0, the group of heroes (4,5) to 0x4E8890 and then 0x4E88E0. Cutscene steps (8,x) share 0x497550 and 0x497740.

**The link was tested with known commands**
- Door (2,101): 0996 sets a switch to 1 and 0997 to 0. Open and close are confirmed in the game.
- Trigger group (12,163): 2200 sets the "active" switch, 2201 clears it.
- Squad (4,24): 0D00 calls the change of state with the number from the value.
- Platform (2,233): both commands were found at once, but they mean "to the end" and "back to the start", see [arthur-trigger-actions.md](arthur-trigger-actions.md).

**Often seen**
- 0x42DF50 sets one switch of an object to on or off.
- 0x4B36F0 fires an event of the object, so rules can react to it. **Inference** from how it is used.
- 0x48EB80 is the empty handler of the base type.
- The number of a text in the game (12,22 command 2690) is the position in the list of standard texts of the language file, counted from 0.

## Handlers

Types that are the target of commands that were unknown, and the types used for the test.

| Type | Name in the game | Table | Handler |
|---|---|---|---|
| 2,101 | CKHkDoor | 0x6DD850 | 0x54EEC0 |
| 2,233 | CKHkPlatform | 0x6DF4F8 | 0x5A31C0 |
| 12,163 | CKTriggerDomain | 0x6D7E98 | 0x4B39B0 |
| 12,160 | CKDetectorEvent | 0x6D7A88 | 0x4B1230 |
| 4,24 | CKGrpSquad | 0x6D8708 | 0x4BEA10 |
| 1,3 | CKSrvCamera | 0x6D53C0 | 0x480FE0 |
| 1,10 | CKSrvSekensor | 0x6D6620 | 0x49BA70 |
| 1,20 | CKSrvMusic | 0x6D8078 | 0x4B6370 |
| 2,3 | CKHkLightRay | 0x6DEC80 | 0x5929E0 |
| 2,4 | CKHkLightReceptacle | 0x6DED50 | 0x5939F0 |
| 2,8 | CKHkOrientableMirror | 0x6DEE20 | 0x595130 |
| 2,10 | CKHkArHero | 0x6D9B28 | 0x4FDF90 |
| 2,11 | CKHkFightFlyingVehicle | 0x6E0710 | 0x5D9B60 |
| 2,13 | CKHkPressionStoneGroup | 0x6DD9E0 | 0x5515E0 |
| 2,16 | CKHkVertPassBloc | 0x6DE058 | 0x5661D0 |
| 2,17 | CKHkTotemStone | 0x6DE138 | 0x567720 |
| 2,21 | CKHkPressionStone | 0x6DD918 | 0x5502C0 |
| 2,22 | CKCameraBeacon | 0x6D5268 | 0x476DF0 |
| 2,26 | CKHkSentry | 0x6DE218 | 0x56AA70 |
| 2,28 | CKHkFlyingHeroCage | 0x6DE7A0 | 0x5810C0 |
| 2,29 | CKHkBar | 0x6DE418 | 0x571370 |
| 2,30 | CKHkTransportObject | 0x6DE5F0 | 0x57EB90 |
| 2,33 | CKHkPushObstacle | 0x6DE8C0 | 0x586B90 |
| 2,34 | CKHkGroundVehicle | 0x6DE508 | 0x5765E0 |
| 2,37 | CKHkMulMulInformer | 0x6DE9A0 | 0x58E3E0 |
| 2,38 | CKHkNinjaRope | 0x6DEF00 | 0x59AE10 |
| 2,40 | CKHkHerosBalance | 0x6DF890 | 0x5AD8B0 |
| 2,42 | CKHkHerosRocker | 0x6DF998 | 0x5B5680 |
| 2,45 | CKHkButterflyBridge | 0x6DFC20 | 0x5BD5C0 |
| 2,48 | CKDropZone | 0x6DC380 | 0x534030 |
| 2,55 | CKHkArLetter | 0x6DF5C8 | 0x5A5D40 |
| 2,56 | CKHkArFightDoor | 0x6DF6F0 | 0x5A8220 |
| 2,58 | CKHkArBetamecheActivator | 0x6DFA68 | 0x5B80F0 |
| 2,61 | CKHkTrackerManager | 0x6E00A0 | 0x5C5640 |
| 2,63 | CKHkFlyingHeroesTransportPlatform | 0x6E0288 | 0x5C9250 |
| 2,64 | CKHkLinkedBeacon | 0x6E0168 | 0x5C8260 |
| 2,65 | CKHkProjectileCatapult | 0x6E0AC8 | 0x5EA9D0 |
| 2,66 | CKHkWalkingHeroesTransportPlatform | 0x6E03A0 | 0x5CD210 |
| 2,68 | CKHkArStepPlatformAirlock | 0x6E08C8 | 0x5E6B00 |
| 2,73 | CKHkScrapShower | 0x6E0998 | 0x5E9950 |
| 2,74 | CKHkAnimKillObject | 0x6E0F78 | 0x5F0540 |
| 2,79 | CKHkArObstacleScrap | 0x6E12A0 | 0x5F36A0 |
| 2,83 | CKHkSceneObject | 0x6E1368 | 0x5F4F30 |
| 2,86 | CKHkLedge | 0x6E15F8 | 0x5F80E0 |
| 2,91 | CKHkHeroBallSpawner | 0x6E17F0 | 0x5FECC0 |
| 2,92 | CKHkArScolopendre | 0x6E1C48 | 0x6021A0 |
| 2,100 | CKHkInfoArrow | 0x6E1D88 | 0x604B60 |
| 2,102 | CKHkCrumblyZone | 0x6DFE40 | 0x5BF0C0 |
| 2,104 | CKHkHeroActivator | 0x6E1F28 | 0x608920 |
| 2,208 | CKHkMovableCharacter | 0x6DC970 | 0x544320 |
| 2,251 | CKHkParticlesSequencer | 0x6DD160 | 0x54AF10 |
| 2,256 | CKHkRollingBarrel | 0x6DFF18 | 0x5C2E40 |
| 4,5 | CKGrpArHero | 0x6D9998 | 0x4E90B0 |
| 4,15 | CKGrpArBonusPool | 0x6DCA18 | 0x5473A0 |
| 4,20 | CKGrpArSpCrumblyZone | 0x6E1430 | 0x600CA0 |
| 4,95 | CKGrpFightZone | 0x6D8E00 | 0x4C5010 |
| 7,10 | CKCameraPassivePathTrack | 0x6D4E88 | 0x46DEF0 |
| 8,1 | CKLogicalAnd | 0x6D58F0 | 0x497740 |
| 8,3 | CKPlayAnimCinematicBloc | 0x6D6108 | 0x497550 |
| 8,5 | CKFlaggedPathCinematicBloc | 0x6D5B40 | 0x491390 |
| 8,7 | CKGroupBlocCinematicBloc | 0x6D5C40 | 0x497550 |
| 8,20 | CKSekensorCinematicBloc | 0x6D6288 | 0x497550 |
| 8,23 | CKManageCameraCinematicBloc | 0x6D5E98 | 0x497550 |
| 8,25 | CKStartEventCinematicBloc | 0x6D6308 | 0x497550 |
| 8,28 | CKPlaySoundCinematicBloc | 0x6D6188 | 0x497550 |
| 8,29 | CKPauseCinematicBloc | 0x6D6088 | 0x497550 |
| 8,30 | CKTeleportCinematicBloc | 0x6D6388 | 0x497550 |
| 8,31 | CKEndDoor | 0x6D5880 | 0x497740 |
| 8,36 | CKLockUnlockCinematicBloc | 0x6D5E18 | 0x497550 |
| 12,10 | CKBlurFxData | 0x6DC328 | 0x5303E0 |
| 12,18 | CGround | 0x6D4930 | 0x462AC0 |
| 12,22 | CKArGameManager | 0x6D9DD0 | 0x50E200 |
| 12,35 | CKArGameSpawnPoint | 0x6DA5F8 | 0x514090 |
| 12,37 | CKCinematicScene | 0x6D57E0 | 0x48CD10 |
| 12,60 | CKHDRFxData | 0x6D6C28 | 0x4A4D20 |
| 12,61 | CKSekens | 0x6D6580 | 0x49AAE0 |
| 12,92 | CKFlashFxData | 0x6D76C0 | 0x4A42A0 |
| 12,104 | CKFilterFxData | 0x6D77C8 | 0x4A2DB0 |
| 12,106 | CKExplosionFxData | 0x6D7820 | 0x4A1970 |
| 12,131 | CKParticlesEffectFxData | 0x6D6FA8 | 0x4A8C20 |
| 12,153 | CKTimeScalingFxData | 0x6D73D0 | 0x4ADC00 |
| 12,156 | CKDetectorBase | 0x6D7A28 | 0x4B0350 |
| 12,171 | CKSound | 0x6D4358 | 0x456200 |
| 12,189 | CKDetectorMusic | 0x6D7AE8 | 0x4B1230 |
