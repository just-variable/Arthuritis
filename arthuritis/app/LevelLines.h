#pragma once

#include "Logic.h"

#include <string>
#include <vector>

namespace arthuritis {
	// Shows in the 3D view what the selected thing is connected to.
	// Rules, cutscenes and timers have no place in the level, so a line skips them: it goes from the plate to the door
	struct LevelLines {
		bool show = true;

		// Something with a place at the other end of a chain
		struct End {
			int thing;
			int steps;				// links in the chain
			bool cause = false, effect = false;
			std::vector<std::string> texts;	// "open door", "released"
		};
		std::vector<End> findEnds(const Logic& logic, int thing);

		void logicChanged() { m_ready = false; }
		void draw(EditorUI::EditorInterface& ui, const Logic& logic, CKObject* selected, const std::vector<CKObject*>& pointed);

		// What the last picture showed, for tests
		int drawnLines = 0, drawnMarks = 0, hiddenEnds = 0;
		std::vector<int> drawnThings;
	private:
		bool m_ready = false;
		std::vector<std::vector<int>> m_links[2];	// thing -> its links: 0 causes, 1 effects
		void prepare(const Logic& logic);
	};
}
