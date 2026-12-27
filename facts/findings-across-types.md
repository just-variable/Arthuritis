# Findings across several object types

Collected 2026-12-27 from the hand-over notes of the Claude conversations that decoded batches 1 to 5. Unless marked otherwise these are their results. All layouts were retested afterwards, but not every number below was checked a second time.

## Small types (batches 1 and 2)

- (12,35) start points store 4 beacon addresses as numbers: u16 sector, kluster, handler, index. 46 of 46 used ones match a real beacon in (12,73). Not object ids, so an id-remap will miss them. Other raw classes may do the same. layout.py cannot flag it; suggestion: a `beacon` type that is checked against (12,73).
- (12,73) for Arthur: 24 header bytes, then u16 bing count, u16 used count, bings as in CKBeaconKluster.
- (1,7) is the bonus service, by its own name. (12,180) and (12,190) are therefore bonus settings.
- The FX constant 65 ca a4 02 + u8 also starts (12,10) (12,60) (12,92) (12,104) (12,147) (12,153) (12,229) (12,238) (12,240) (12,274) (12,279).
- Menu classes (12,39) (12,137) (12,266) (12,267) (12,268) (12,302) (12,320) share a start: ref (12,22), ref (13,27), u32 count, count x (4-byte name code, ref). Same name = same code in all 39 names. Videos: u32 count, count x (ref (13,33), ref (13,54), u32 frame). Other menu classes of batches 4/5 probably start the same.
- Projectile classes (12,80) (12,117) (12,164) share one start block.
- (9,1) = animation dictionary, (9,4) = sound dictionary, not beacons.
- Wrong editor suggestions: (1,7) CKSrvDetector, (12,39) CKA2FlashInGameBoss, (13,21) CMessageBox2d (the other suggestion, CHDRData, fits).

## Small gameplay objects (batch 3)

- (2,51) Mul-Mul zones hold a raw 16-byte UUID of a (12,115) object in GAME.KWN, WITHOUT the `fd ff ff ff` marker. layout.py cannot flag this (type `uuid` is just bytes). Suggestion: a `uuidref` type that must resolve in L.by_uuid or be reported.
- Small ids (component index 0, e.g. `c6 01 00 00`) look like small numbers. SUSPECT ignores values <= 255, so (6,3)#0 = 198 or (2,3)#0 = 194 would not be flagged.
- (4,6) = CKGrpMeca: u16 count + components, no hookClasses list as in XXL2.
- (2,3) (2,4) (2,5) share a 53-byte-plus-events light block after the hook base. (2,8) probably starts the same.
- (2,10) = the three heroes. (2,11) = Moustik. (2,34) = land vehicle of level 14. (6,54) = "Composant des objets rebondissant". (12,115) = saved Mul-Mul zone.
- Wrong editor suggestions: (2,30) Idefix, (2,34) Drawbridge, (2,75) JumpingRoman, (2,76) WaterJet, (2,100) SlideDoor.

## Large gameplay objects (batch 4)

- **Sector rule for looks:** (6,14) refs to (11,21) must be bound in sector slot-1, slot = position in the enemy's look list ((2,25), (2,32)). 561 of 561. (4,9) refs (11,19)/(11,3): sector = number in its name - 1, 19 of 19. The layout language cannot express either, so layout.py prints NOTE there. (4,94) branches follow the same slot-1 rule in the editor source.
- Pool groups (4,10) (4,16) (4,17) (4,18) (4,20): u32 count, first item again, then the list.
- Curves are common: u32 count + (x,y) pairs.
- No unmarked UUIDs in batch 4. Marked UUID refs to GAME.KWN: (2,24) -> (12,35) one each, (2,37) -> (12,114).
- (2,64): the block with (12,296) depends on bit 0x10 of x2UnkA.
- (6,50) "colorPerhaps" is a float (0 or -0.0).
- Weak borders between plain numbers: single objects (2,34) (2,66) (2,92) (4,18), and (2,11) with two.

Tool wishes
- layout.py `if` cannot test a ref for null.
- layout.py cannot say "look up refs in sector N" from another object.
- SUSPECT is a false alarm for (2,69) 1293; stored as two u16.

`arthur-research/tools/auto_layout.py` guesses fields of a whole class and prints layout lines. Run from the repo root:
  python auto_layout.py "2 64"            (needs a copy of layouts/base next to it)
  python auto_layout.py path/to/CAT_CLS.txt   continues after a partial layout
Its result needs a look at runs of u8 and at refs with small ids.

## Large single objects (batch 5)

- **(13,27): the last 4 bytes are a ref to the sector (12,4)**, 199 of 199, and the sector matches the menu name prefix (S00 = Secteur Commun = index 0). layout.py cannot express it: `rest` swallows everything. Tool wish: `rest name -4` (all but the last N bytes), then `ref sector 12 4`.
- The drawing data in between starts with RenderWare chunk 0x1b1. No marked UUIDs. Same menu in different levels: the differences looked at are leftover memory (de c0 ad de, old pointers).
- Every menu class: ref (12,22), ref (13,27), hash list. The 4-byte code is one per part name (393 of 393 checked).
- (12,22) game manager: event, 28 menu refs, 14 events. Empty refs (null in all levels) are named emptyMenuN / unk.
- UUID refs to GAME.KWN: (12,25) -> (12,32) and (12,114); (12,79) -> 13x (12,114); (12,303) -> 10x (12,26); (12,122) -> 35x (12,111) + (12,61); (12,72) and (12,75) -> (13,41), (12,61).
- Borders between plain numbers are weak in (12,110), (12,90), (12,70).
- Wrong editor suggestion: (12,79) CKProjectileTypeAsterixBomb is the Mul-Mul menu.

