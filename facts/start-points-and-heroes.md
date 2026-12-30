# Which hero you start with

**Confirmed in the files, 2026-12-29** (188 start points (12,35) in 12 levels). The part that a level stores for a start point ends with three times seven bytes:
- The first byte is the same in all three: the leader. 0 Arthur, 1 Selenia, 2 Betameche.
- 129 of 188 are all zero. That is the usual start: all three heroes, Arthur leads.
- The third byte is 1 in some starts of level 3 where heroes are missing. Which hero it belongs to is not clear.
- Three markers before it are the places of the heroes. **Inference:** in the order Arthur, Selenia, Betameche.

**Test level (level 11), changed 2026-12-29:** its start came from level 3, "Betameche alone". It now uses the usual pattern, with two new markers 1.8 m left and right of the old one. Only `LVL11.KWN` changed, `GAME.KWN` did not.

**Tried in the game by the user, 2026-12-30:**
- Arthur leads. Switching to another hero does not work. The reason is not known, the user wants to look at it later. Until then the user switches with three flagstones, one for each hero. That works.
- Selenia and Betameche appear, but run around, jump back and do not follow. Fixed the same day with a [walking map](walking-maps.md): they follow now.
- After Arthur dies all three come back, and crumbled ledges are back too.

**Another way:** a rule can send "Make this hero the leader" (0C45) to a hero. The game does that in levels 2, 3, 5 and 6. In level 3 the other heroes wait far away in the village, so there it was better to change the start.

**Dying:** Arthur loses life points when he punches brambles (told by the user).
