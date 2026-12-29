#pragma once

#include "Logic.h"
#include "../contracts/history.h"

#include <set>

namespace arthuritis {
	// The logic map and the details of the selected thing.
	//
	// The map starts with one thing and its close surroundings, and then only changes where the user asks for it:
	//   click: select, the map stays as it is
	//   + and -: show or hide the causes (left) or effects (right) of a box
	//   double-click: a new map that starts with this thing
	struct MapWindow {
		bool showMap = true, showDetails = true;
		bool useFrench = false;

		void windows(EditorUI::EditorInterface& ui);
		void toggleLarge() { m_large = !m_large; m_changeSize = true; }
		void windowsReset() { m_large = false; m_changeSize = false; }
		void select(CKObject* object);		// shows it: in the map as it is, next to the selected thing, or in a new map
		void startMap(CKObject* object);	// new map
		CKObject* selected() const;

		enum Side { CAUSES = 0, EFFECTS = 1 };
		struct Box {
			std::vector<int> things;		// more than one: a pile of things, a click opens it
			int column = 0, parent = -1;	// parent: the box whose + showed it
			float x = 0, y = 0, width = 0, height = 0;
			std::string title, subtitle;
			uint32_t color = 0;
			int hidden[2] = { 0, 0 };		// how many causes and effects are not in the map
			bool open[2] = { false, false };	// its causes or effects were added to the map, they can be hidden again
			float shownX = 0, shownY = 0, alpha = 0;	// where it is drawn now, on its way to x and y
		};
		struct Line { int from, to; std::string text; };
		std::vector<Box> boxes;
		std::vector<Line> lines;
		float originX = 0, originY = 0, zoom = 1.0f;	// position of the map on the screen
		int clickedLine = -1;
		Logic logic;

		int boxOf(const CKObject* object) const;
		void toggle(int box, Side side);
	private:
		// One click on a +. The map is built by repeating all of them, so it always looks the same
		struct Step { const CKObject* object; Side side; const CKObject* only; };

		CKObject* m_root = nullptr;
		std::vector<Step> m_steps;
		std::set<const CKObject*> m_opened;		// piles with these objects are shown one by one
		std::vector<CKObject*> m_trail;			// the way of the user, oldest first
		History m_history;
		std::string m_search;
		bool m_large = false, m_changeSize = false;
		float m_screen[4] = {};	// place and size of the screen, when the map is outside of the main window
		float m_normal[4] = { 352.0f, 105.0f, 560.0f, 500.0f };	// place and size before "Large"
		int m_restingBox = -1; float m_resting = 0.0f;	// how long the mouse is on a box

		bool m_dirty = true, m_chooseSteps = false;
		bool m_center = true;					// move the view to the whole map
		bool m_reveal = false;					// move the view only as far as needed to see the new boxes
		const CKObject* m_anchor = nullptr;		// this box stays where it is on the screen when the map changes
		bool m_glide = false;
		float m_offsetX = 0, m_offsetY = 0, m_targetX = 0, m_targetY = 0, m_targetZoom = 1.0f;
		std::vector<Box> m_leaving;				// boxes that are fading out
		std::unordered_map<const CKObject*, int> m_shown;	// object -> its box
		CKObject *m_lastHook = nullptr, *m_lastGroup = nullptr, *m_lastTrigger = nullptr;

		void visit(CKObject* object);
		void show(CKObject* object);
		void followOldWindows(EditorUI::EditorInterface& ui);
		void build();
		void layout();
		void continueFrom(std::vector<Box>&& oldBoxes);
		void controls(EditorUI::EditorInterface& ui);
		void canvas(EditorUI::EditorInterface& ui);
		void details(EditorUI::EditorInterface& ui);
		bool link(int thing, bool withType = false);	// clickable name of a thing
		std::string shortName(int thing, int maxChars = 30) const;
	};
}
