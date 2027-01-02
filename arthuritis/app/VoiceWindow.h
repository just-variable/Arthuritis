#pragma once

#include "VoiceGroups.h"
#include "Voices.h"

namespace EditorUI { struct EditorInterface; }

namespace arthuritis {
	// All voice lines of the game: listen to them, and save them as MP3 or WAV files
	struct VoiceWindow {
		bool show = false;

		void window(EditorUI::EditorInterface& ui);
		void filter();
		void play(int number);
	private:
		enum { ALL = -1000 };

		Voices m_voices;
		VoiceExport m_export;
		VoiceGroups m_groups;
		std::string m_newGroup;
		bool m_naming = false;				// the dropdown asks for the name of a new group
		bool m_started = false, m_read = false;
		std::string m_game;					// the game folder they were read from
		int m_level = ALL, m_sector = ALL, m_speaker = ALL, m_group = ALL;	// sector 0: lines of the whole level
		std::string m_search;
		bool m_once = false;				// hides lines that were already in the list
		std::vector<int> m_shown;			// numbers in m_voices.lines
		std::vector<char> m_selected;		// one for each line
		int m_playing = -1, m_lastClicked = -1;
		bool m_mp3 = true, m_exported = false;
		bool m_together = false;			// all exported lines in one file
		std::string m_folder, m_message;

		void filters(EditorUI::EditorInterface& ui);
		void table();
		bool groupButton(const VoiceLine& line);	// true: it is in another group now
		void exportButtons(EditorUI::EditorInterface& ui);
		void exportLines(EditorUI::EditorInterface& ui, std::vector<VoiceLine> lines);
	};
}
