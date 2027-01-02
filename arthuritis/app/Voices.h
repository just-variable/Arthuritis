#pragma once

#include "WavDocument.h"

#include <atomic>
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <thread>
#include <vector>

struct CKSekens;
struct KEnvironment;

namespace arthuritis {
	// One character speaking without a break. See facts/voice-lines.md
	struct VoiceLine {
		int level = 0;
		std::vector<int> sectors;		// empty: the whole level
		int speaker = -1;
		std::string text;
		std::string dialogue;			// name in the game files
		int recording = 0, part = 0;	// number in the speech file. part: 1, 2... if several characters speak in it, else 0
		float start = 0.0f, end = 0.0f;	// seconds in the recording. end 0: until its end
		float length = 0.0f;
		std::filesystem::path file;		// the speech file
	};

	// All voice lines of the game. Reads the levels one by one, so that a window can show how far it is
	struct Voices {
		struct Language { int number; const char* name; };
		static const std::vector<Language>& languages();	// the ones with voices of their own
		static std::string speakerName(int speaker, bool french);

		Voices();
		~Voices();
		void start(const KEnvironment& open);
		bool step(KEnvironment& open);		// reads the next level. False: all are read
		int levelsRead() const { return m_next; }
		int levelCount() const { return (int)m_levels.size(); }
		int nextLevel() const { return m_next < (int)m_levels.size() ? m_levels[m_next].number : -1; }
		void setLanguage(KEnvironment& open, int language);
		int language() const { return m_language; }

		std::vector<VoiceLine> lines;
	private:
		struct Dialogue {
			std::string name;
			std::vector<int> sectors;
			struct Text { int text; float pause; };
			std::vector<Text> texts;
		};
		struct Level {
			int number;
			std::filesystem::path folder;	// with the language and speech files
			std::vector<Dialogue> dialogues;
		};
		std::vector<Level> m_levels;
		std::unique_ptr<KEnvironment> m_reader;
		int m_next = 0, m_language = 1;
		std::vector<std::string> m_texts;

		void readTexts(KEnvironment& open);
		void addLines(KEnvironment& open, const Level& level);
	};

	// What is said in the dialogues of the open level, line by line, with the time in the recording
	struct SpokenLine {
		std::string text;
		int speaker = -1;
		float start = 0.0f, length = 0.0f;
		int version = 0;				// some dialogues have several versions, and the game chooses one
	};
	struct Speech {
		std::vector<SpokenLine> lines;
		std::vector<VoiceLine> recordings;	// one for each version, from start to end
	};
	std::map<const CKSekens*, Speech> readSpeech(KEnvironment& open, int level, int language);

	bool readVoice(const VoiceLine& line, WavDocument& sound);	// the sound of this character only
	bool saveSound(const WavDocument& sound, const std::filesystem::path& path, bool mp3);
	bool saveVoiceText(const std::string& text, const std::filesystem::path& sound);	// its words, next to the sound: "0015 Hurry up.reference.txt"
	std::filesystem::path voiceFileName(const VoiceLine& line, bool mp3);	// "Level 03/Arthur/0015 Hurry up.mp3"

	// Saves many voice lines while the editor can still be used
	struct VoiceExport {
		~VoiceExport() { stop(); }
		void start(std::vector<VoiceLine> lines, const std::filesystem::path& folder, bool mp3, bool together = false);	// together: all in one file
		void stop();
		bool running() const { return m_running; }
		int count = 0;
		std::atomic<int> done = 0, failed = 0;
		const std::filesystem::path& file() const { return m_file; }	// when it has ended: the file with all of them, or empty
		static constexpr float PAUSE = 0.3f, LONGEST = 1800.0f;	// seconds between two lines in one file, and of the whole file
	private:
		bool saveTogether(const std::vector<VoiceLine>& lines, const std::filesystem::path& folder, bool mp3);
		std::filesystem::path m_file;
		std::thread m_thread;
		std::atomic<bool> m_running = false, m_cancel = false;
	};
}
