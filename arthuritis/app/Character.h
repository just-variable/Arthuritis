#pragma once

namespace GameX2 { struct CKHkMovableCharacter; }

namespace arthuritis {
	// Settings of villagers, guards and insects: see facts/characters.md
	void newCharacter(GameX2::CKHkMovableCharacter* character);
	void characterWindow(GameX2::CKHkMovableCharacter* character);
}
