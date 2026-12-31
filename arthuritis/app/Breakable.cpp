#include "Breakable.h"

#include "KEnvironment.h"
#include "GameClasses/CKGameX2.h"

#include <imgui/imgui.h>

#include <algorithm>

using GameX2::CKHkCrumblyZone;

static const int ALL_HEROES = 7;
static const int CAN_BE_ATTACKED = 0x1800;	// at the start, and now

static void heroesCanHit(CKHkCrumblyZone* breakable, bool yes)
{
	breakable->ckhczUnk18 = breakable->ckhczUnk19 = yes ? ALL_HEROES : 0;
	if (yes) breakable->ogMidUnk1 |= CAN_BE_ATTACKED;
	else breakable->ogMidUnk1 &= ~CAN_BE_ATTACKED;
}

void arthuritis::newBreakable(CKHkCrumblyZone* breakable)
{
	heroesCanHit(breakable, true);
	breakable->ogUnk01 = breakable->ogUnk03 = 3;
	breakable->ogUnk02 = 1;
}

void arthuritis::breakableWindow(CKHkCrumblyZone* breakable)
{
	ImGui::SeparatorText("Breaking");
	bool byHeroes = breakable->ckhczUnk18 || breakable->ckhczUnk19;
	if (ImGui::Checkbox("Heroes can break it", &byHeroes)) heroesCanHit(breakable, byHeroes);
	ImGui::SetItemTooltip("Without this, only a trigger can break it.");
	if (byHeroes) {
		int hits = breakable->ogUnk01;
		ImGui::SetNextItemWidth(90.0f);
		if (ImGui::InputInt("hits until it breaks", &hits)) {
			breakable->ogUnk01 = (uint16_t)std::clamp(hits, 1, 1000);
			breakable->ogUnk02 = 1;
			breakable->ogUnk03 = breakable->ogUnk01;	// a strong hit breaks it at once, as most of the game
		}
		ImGui::SetItemTooltip("A strong hit breaks it at once.");
	}
}
