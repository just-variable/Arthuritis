#include "Character.h"

#include "KEnvironment.h"
#include "GameClasses/CKGameX2.h"

#include <imgui/imgui.h>

#include <algorithm>
#include <cmath>

using GameX2::CKHkMovableCharacter;

static const int HIDDEN_AT_START = 0x800;

// Characters of type 0 walk and those of type 1 fly around inside a box
static bool movesAround(CKHkMovableCharacter* character) { return character->ogUnk1 == 0 || character->ogUnk1 == 1; }

static float reach(CKHkMovableCharacter* character)
{
	return std::max(character->ogVec2.x - character->ogVec1.x, character->ogVec2.z - character->ogVec1.z) * 0.5f;
}

static void setReach(CKHkMovableCharacter* character, float metres)
{
	const float x = character->ckhmcUnk3[0], z = character->ckhmcUnk3[2];
	character->ogVec1.x = x - metres;
	character->ogVec1.z = z - metres;
	character->ogVec2.x = x + metres;
	character->ogVec2.z = z + metres;
}

void arthuritis::newCharacter(CKHkMovableCharacter* character)
{
	character->ckhmcUnk0 &= ~HIDDEN_AT_START;
	if (!movesAround(character)) return;
	setReach(character, std::clamp(reach(character), 2.0f, character->ogUnk1 == 1 ? 15.0f : 5.0f));
	const float y = character->ckhmcUnk3[1], height = character->ogUnk1 == 1 ? 4.0f : 2.0f;
	character->ogVec1.y = std::max(character->ogVec1.y, y - height);
	character->ogVec2.y = std::min(character->ogVec2.y, y + height);
}

void arthuritis::characterWindow(CKHkMovableCharacter* character)
{
	ImGui::SeparatorText("Character");
	bool visible = !(character->ckhmcUnk0 & HIDDEN_AT_START);
	if (ImGui::Checkbox("Visible at the start", &visible)) character->ckhmcUnk0 = visible ? character->ckhmcUnk0 & ~HIDDEN_AT_START : character->ckhmcUnk0 | HIDDEN_AT_START;
	ImGui::SetItemTooltip("A trigger can show or hide it later.");
	if (!movesAround(character)) return;
	float metres = std::round(reach(character) * 100.0f) / 100.0f;
	ImGui::SetNextItemWidth(90.0f);
	if (ImGui::InputFloat(character->ogUnk1 == 1 ? "metres it may fly away" : "metres it may walk away", &metres, 0.0f, 0.0f, "%g") && std::isfinite(metres))
		setReach(character, std::clamp(metres, 0.5f, 200.0f));
	ImGui::SetItemTooltip("It goes around this place, to all sides.");
}
