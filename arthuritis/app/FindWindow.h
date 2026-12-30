#pragma once

#include "ThingList.h"

namespace arthuritis {
	struct MapWindow;

	// One list to find everything in the level. A click selects the thing in all windows, a double-click also flies there
	struct FindWindow {
		bool show = false;

		void window(EditorUI::EditorInterface& ui, MapWindow& map);	// also opens with Ctrl + F
	private:
		enum { ALL_SECTORS = -1, SHOWN_SECTORS = -2, WHOLE_LEVEL = 0 };	// or the number of a sector
		ThingList m_list;
		int m_sector = ALL_SECTORS;
		bool m_near = false, m_withLogic = false, m_everything = false;
		int m_version = -1;							// of the logic, when the list was made
		std::vector<bool> m_shownSectors;
		float m_camera[3] = {};						// where it was when the distances were measured
		double m_lastMeasure = 0.0;

		void collect(EditorUI::EditorInterface& ui);
		void filter(EditorUI::EditorInterface& ui, MapWindow& map);
	};
}
