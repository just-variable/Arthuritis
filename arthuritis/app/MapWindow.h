#pragma once

#include "AddWindow.h"
#include "LevelLines.h"
#include "Logic.h"
#include "TriggerWindow.h"
#include "WhatIf.h"
#include "../contracts/history.h"

#include <algorithm>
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
		bool logicNeeded = false;	// by another window, although both are closed

		void windows(EditorUI::EditorInterface& ui);
		void changeRule(EditorUI::EditorInterface& ui, CKTrigger* rule);	// shows a new trigger in the Triggers window
		// Builds the list of things again if needed, and tells everything that keeps their numbers
		void updateLogic(EditorUI::EditorInterface& ui, bool periodic = true);
		void thingsRemoved(EditorUI::EditorInterface& ui);	// forgets everything that is gone
		void deselect() { m_nothing = true; clickedLine = -1; }	// the way back stays
		void toggleLarge() { m_large = !m_large; m_changeSize = true; }
		void windowsReset() { m_large = false; m_changeSize = false; }
		void select(CKObject* object);		// shows it: in the map as it is, next to the selected thing, or in a new map
		void startMap(CKObject* object);	// new map
		void selectAny(EditorUI::EditorInterface& ui, CKObject* object);	// also things without logic
		void flyTo(EditorUI::EditorInterface& ui, CKObject* object);		// does nothing if it has no place in the 3D view
		CKObject* selected() const;
		// Pinned things stay in every new map, with the chain that connects them to it
		bool isPinned(const CKObject* object) const { return std::find(m_pinned.begin(), m_pinned.end(), object) != m_pinned.end(); }
		void setPinned(CKObject* object, bool pinned);
		void goBack();
		void goForward();
		bool canGoBack() const { return m_history.canGoBack() || m_nothing && m_history.current(); }
		bool canGoForward() const { return m_history.canGoForward(); }
		std::vector<CKObject*> recent(int count) const;	// newest first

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
		LevelLines levelLines;
		WhatIf whatIf;
		RemoveQuestion removing;
		TriggerWindow triggers;
		std::vector<CKObject*> pointed;		// things of the box below the mouse, they light up in the level

		int boxOf(const CKObject* object) const;
		void toggle(int box, Side side);
	private:
		// One click on a +. The map is built by repeating all of them, so it always looks the same
		struct Step { const CKObject* object; Side side; const CKObject* only; };

		CKObject* m_root = nullptr;
		std::vector<Step> m_steps;
		std::set<const CKObject*> m_opened;		// piles with these objects are shown one by one
		std::vector<CKObject*> m_pinned;
		std::vector<CKObject*> m_trail;			// the way of the user, oldest first
		History m_history;
		std::string m_search;
		CKObject* m_renaming = nullptr;	// Details shows a field for its own name
		bool m_startRenaming = false;
		bool m_nothing = false;			// the user clicked somewhere else, nothing is selected
		std::set<std::string> m_unfolded;	// long lists in Details that are shown completely
		char m_newName[128] = "";
		bool m_large = false, m_changeSize = false;
		float m_screen[4] = {};	// place and size of the screen, when the map is outside of the main window
		float m_normal[4] = { 352.0f, 105.0f, 560.0f, 500.0f };	// place and size before "Large"
		int m_restingBox = -1; float m_resting = 0.0f;	// how long the mouse is on a box

		bool m_dirty = true, m_chooseSteps = false;
		bool m_showAll = false;					// the user wants the whole map, also if the texts get small
		bool m_center = true;					// move the view to the whole map
		bool m_reveal = false;					// move the view only as far as needed to see the new boxes
		const CKObject* m_anchor = nullptr;		// this box stays where it is on the screen when the map changes
		bool m_glide = false;
		float m_offsetX = 0, m_offsetY = 0, m_targetX = 0, m_targetY = 0, m_targetZoom = 1.0f;
		std::vector<Box> m_leaving;				// boxes that are fading out
		std::unordered_map<const CKObject*, int> m_shown;	// object -> its box
		CKObject* m_everywhere = nullptr;	// what is selected in the other windows and the 3D view
		int m_levelLoads = -1;

		void visit(CKObject* object);
		void show(CKObject* object);
		void followOtherWindows(EditorUI::EditorInterface& ui);
		void keys(EditorUI::EditorInterface& ui);
		void selectionBar();		// back, forward, favourite, recent
		CKObject* selectionLists();	// favourites and recent things. Returns the clicked one
		void build();
		void layout();
		void continueFrom(std::vector<Box>&& oldBoxes);
		void controls(EditorUI::EditorInterface& ui);
		void canvas(EditorUI::EditorInterface& ui);
		void details(EditorUI::EditorInterface& ui);
		bool link(int thing, bool withType = false);	// clickable name of a thing
		bool linkAny(EditorUI::EditorInterface& ui, CKObject* object);	// also things without logic
		std::string shortName(int thing, int maxChars = 30) const;
	};
}
