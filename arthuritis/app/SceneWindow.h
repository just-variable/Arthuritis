#pragma once

#include "Scenes.h"

#include <chrono>
#include <map>
#include <string>
#include <vector>

struct CKCinematicScene;
namespace EditorUI { struct EditorInterface; }

namespace arthuritis {
	struct MapWindow;

	// The cutscenes, dialogues and cameras of the level. A cutscene is a list of steps in the order in which they happen.
	// The view only moves when the user asks for it with "Look" or "Play", and "Back to my view" undoes that
	struct SceneWindow {
		bool show = false;

		void window(EditorUI::EditorInterface& ui, MapWindow& map);
		void open(CKObject* object);	// a cutscene, a dialogue or a camera
		void lookThrough(EditorUI::EditorInterface& ui, CKCameraBase* camera, float progress = 0.0f);
		void playScene(EditorUI::EditorInterface& ui);
		void stop(EditorUI::EditorInterface& ui);	// also goes back to the view of the user
		bool isPlaying() const { return m_playing; }
		const SceneScript& script() const { return m_script; }
		CKCinematicScene* scene() const { return m_scene; }
		void readLevel(EditorUI::EditorInterface& ui, MapWindow& map);	// makes the lists again
		void choose(EditorUI::EditorInterface& ui, MapWindow& map, CKObject* object);	// of one of the lists
		float speed = 1.0f;				// for tests

	private:
		enum Tab { SCENES, DIALOGUES, CAMERAS };
		struct Row { CKObject* object; int sector; std::string name, text, search; };

		Tab m_tab = SCENES;
		bool m_changeTab = false, m_scroll = false;
		std::vector<Row> m_rows[3];
		std::vector<int> m_found[3];
		char m_search[96] = "";
		int m_version = -1, m_levelLoads = -1, m_language = 1;
		bool m_french = false;
		CKObject* m_followed = nullptr;		// what was selected in the other windows

		CKCinematicScene* m_scene = nullptr;
		const CKSekens* m_dialogue = nullptr;
		CKCameraBase* m_camera = nullptr;
		SceneScript m_script;
		std::vector<std::string> m_texts;	// one for each step
		std::map<const CKSekens*, Speech> m_speech;
		struct Use { CKObject* object; std::string text; };
		std::map<const CKObject*, std::vector<Use>> m_uses;	// of dialogues and cameras
		bool m_onlyMain = false, m_marks = true;
		int m_pointed = -1;					// step below the mouse
		std::string m_message;

		// The view of the user, while another one is shown
		bool m_away = false;
		Vector3 m_position, m_orientation;
		std::vector<bool> m_sectors;
		CKCameraBase* m_shown = nullptr;

		bool m_playing = false;
		float m_time = 0.0f;
		std::chrono::steady_clock::time_point m_last;
		int m_shot = -1;
		size_t m_talk = 0;
		View m_before;						// at the start of the shot, to glide from there

		void filter();
		void makeScript(EditorUI::EditorInterface& ui, MapWindow& map);
		std::string textOf(EditorUI::EditorInterface& ui, MapWindow& map, const SceneStep& step);
		void leave(EditorUI::EditorInterface& ui, CKObject* towards);	// remembers the view of the user
		void playStep(EditorUI::EditorInterface& ui);
		void playVoice(VoiceLine line);
		void drawList(EditorUI::EditorInterface& ui, MapWindow& map);
		void drawScene(EditorUI::EditorInterface& ui, MapWindow& map);
		void drawDialogue(EditorUI::EditorInterface& ui, MapWindow& map);
		void drawCamera(EditorUI::EditorInterface& ui, MapWindow& map);
		void drawUses(EditorUI::EditorInterface& ui, MapWindow& map, const CKObject* object, const char* title);
		void drawPlayer(EditorUI::EditorInterface& ui);	// instead of the window, so that the scene can be seen
		void drawMarks(EditorUI::EditorInterface& ui);
	};
}
