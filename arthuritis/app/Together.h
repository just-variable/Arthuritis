#pragma once

#include "LevelSync.h"
#include "vecmat.h"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

struct CKObject;
namespace EditorUI { struct EditorInterface; }

namespace arthuritis {
	struct MapWindow;

	// Two or more people edit the same level: one hosts, the others join. See facts/idea-multiplayer-editing.md
	// The host decides the order of all changes. A thing that somebody has selected is locked for the others.
	struct Together {
		static constexpr uint16_t PORT = 27960;
		using Bytes = LevelSync::Bytes;

		bool show = false;

		Together();
		~Together();
		void window(EditorUI::EditorInterface& ui, MapWindow& map);
		void update(EditorUI::EditorInterface& ui, MapWindow& map);	// every frame, before the windows
		void draw3D(EditorUI::EditorInterface& ui);
		void drawNames(EditorUI::EditorInterface& ui);

		bool host(EditorUI::EditorInterface& ui, bool onlyThisComputer = false);
		bool join(EditorUI::EditorInterface& ui, const std::string& address, const std::string& code);
		void leave(EditorUI::EditorInterface& ui, const std::string& why = "");
		bool hosting() const { return m_state == HOSTING; }
		bool joined() const { return m_state == JOINED; }
		bool active() const { return m_state != ALONE; }
		const std::string& code() const { return m_code; }
		const std::string& message() const { return m_message; }
		std::string lockedBy(CKObject* object) const;	// name of the other one, or empty
		uint64_t levelSum() const { return m_sync.sum(); }
		int playerCount() const { return (int)m_players.size(); }	// the others
		int pendingCount() const { return (int)m_pending.size(); }
		uint16_t port = PORT;

	private:
		enum State { ALONE, HOSTING, JOINING, JOINED };
		struct Link;		// a connection
		struct Player {
			uint8_t number = 0;
			std::string name;
			Vector3 position, direction;
			uint32_t selected = 0xFFFFFFFF;
			std::shared_ptr<Link> link;		// only the host has them
			uint32_t epoch = 0;				// changes from before the last refusal do not count any more
			bool known = false;				// gave the right code
			uint32_t since = 0;
		};
		struct Pending { LevelSync::Commit commit, undo; bool undone = false; };

		State m_state = ALONE;
		LevelSync m_sync;
		std::vector<Player> m_players;
		std::vector<Pending> m_pending;	// own changes that the host has not answered yet
		uintptr_t m_listen;
		std::shared_ptr<Link> m_host;
		std::string m_code, m_message, m_oldFolder;
		std::vector<std::string> m_addresses;
		int m_levelLoads = -1, m_wrongCodes = 0;
		uint8_t m_number = 0;
		uint32_t m_nextNumber = 1, m_version = 0, m_epoch = 0, m_lastPose = 0, m_messageTime = 0, m_selected = 0xFFFFFFFF;
		struct Touched { uint32_t version; uint8_t player; };
		std::unordered_map<uint32_t, Touched> m_touched;
		char m_name[32] = "Player", m_address[64] = "", m_codeTyped[16] = "";

		void say(const std::string& text);
		void flush(EditorUI::EditorInterface& ui, MapWindow& map);	// sends what was changed here
		bool receive(EditorUI::EditorInterface& ui, MapWindow& map, const LevelSync::Commit& commit);
		bool apply(EditorUI::EditorInterface& ui, MapWindow& map, const LevelSync::Commit& commit);
		bool undoPending(EditorUI::EditorInterface& ui, MapWindow& map);
		void hostMessage(EditorUI::EditorInterface& ui, MapWindow& map, Player& from, uint8_t type, const Bytes& bytes);
		void guestMessage(EditorUI::EditorInterface& ui, MapWindow& map, uint8_t type, const Bytes& bytes);
		void welcome(EditorUI::EditorInterface& ui, Player& player);
		bool enter(EditorUI::EditorInterface& ui, const Bytes& bytes);
		void sendAll(uint8_t type, const Bytes& bytes, const Player* except = nullptr);
		void sharePlayers();
		bool touchesLocked(const LevelSync::Commit& commit, uint8_t except) const;
		void deselect(EditorUI::EditorInterface& ui, MapWindow& map);
	};
}
