#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")

#include "Together.h"
#include "MapWindow.h"
#include "Names.h"

#include "CoreClasses/CKHook.h"
#include "CoreClasses/CKLogic.h"
#include "CoreClasses/CKNode.h"
#include "CoreClasses/CKDictionary.h"
#include "EditorInterface.h"
#include "KEnvironment.h"
#include "window.h"

#include <fmt/format.h>
#include <imgui/imgui.h>
#include <SDL2/SDL.h>

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <random>

using namespace arthuritis;
using EditorUI::EditorInterface;

namespace {
	const uint32_t MAGIC = 0x54524157, PROTOCOL = 3, NOTHING = 0xFFFFFFFF;
	const size_t MAX_MESSAGE = 512u << 20, MAX_HELLO = 256;
	enum Message : uint8_t { HELLO = 1, NO, LEVEL, PLAYERS, POSE, SELECT, DENIED, COMMIT, CHANGE, ACCEPTED, REFUSED };

	struct Out {
		LevelSync::Bytes bytes;
		Out& raw(const void* data, size_t length) { bytes.insert(bytes.end(), (const uint8_t*)data, (const uint8_t*)data + length); return *this; }
		template <class T> Out& put(const T& value) { return raw(&value, sizeof(T)); }
		Out& text(const std::string& value) { put((uint32_t)value.size()); return raw(value.data(), value.size()); }
		Out& block(const LevelSync::Bytes& value) { put((uint32_t)value.size()); return raw(value.data(), value.size()); }
	};
	struct In {
		const LevelSync::Bytes& bytes;
		size_t place = 0;
		bool bad = false;
		bool has(size_t length) { if (length > bytes.size() - place) bad = true; return !bad; }
		template <class T> T get() { T value{}; if (has(sizeof(T))) { memcpy(&value, bytes.data() + place, sizeof(T)); place += sizeof(T); } return value; }
		std::string text(size_t most) { const uint32_t n = get<uint32_t>(); if (n > most) bad = true; if (!has(n)) return ""; std::string s((const char*)bytes.data() + place, n); place += n; return s; }
		LevelSync::Bytes block() { const uint32_t n = get<uint32_t>(); if (!has(n)) return {}; LevelSync::Bytes b(bytes.begin() + place, bytes.begin() + place + n); place += n; return b; }
	};

	std::string cleanText(std::string name)
	{
		std::erase_if(name, [](char c) { return (unsigned char)c < 32; });
		return name.empty() ? "Player" : name.substr(0, 31);
	}

	// Files come from another computer: only plain names, never a way into another folder
	bool goodFileName(const std::string& name)
	{
		return !name.empty() && name.size() < 40 && name[0] != '.'
			&& std::all_of(name.begin(), name.end(), [](unsigned char c) { return c < 128 && (isalnum(c) || c == '_' || c == '.'); });
	}

	bool readFile(const std::filesystem::path& path, LevelSync::Bytes& bytes)
	{
		std::ifstream file(path, std::ios::binary | std::ios::ate);
		if (!file) return false;
		bytes.resize((size_t)file.tellg());
		file.seekg(0);
		return bytes.empty() || (bool)file.read((char*)bytes.data(), bytes.size());
	}

	// A folder of our own for the copies that are sent and received
	std::filesystem::path ourFolder(const char* what)
	{
		return std::filesystem::temp_directory_path() / fmt::format("arthuritis-together-{}-{}", what, GetCurrentProcessId());
	}

	// Of editors that crashed
	void removeOldFolders()
	{
		std::error_code error;
		for (auto& entry : std::filesystem::directory_iterator(std::filesystem::temp_directory_path(error), error)) {
			const std::string name = entry.path().filename().string();
			if (!name.starts_with("arthuritis-together-") || !entry.is_directory(error)) continue;
			const DWORD id = (DWORD)strtoul(name.c_str() + name.rfind('-') + 1, nullptr, 10);
			HANDLE process = id ? OpenProcess(SYNCHRONIZE, FALSE, id) : nullptr;
			const bool runs = process && WaitForSingleObject(process, 0) == WAIT_TIMEOUT;
			if (process) CloseHandle(process);
			if (id && !runs) std::filesystem::remove_all(entry.path(), error);
		}
	}

	// The objects that belong to the whole game: both need the same ones
	const char* const OTHER_GAME = "The two games are not the same (GAME.KWN).";

	uint64_t gameSum(const KEnvironment& kenv)
	{
		uint64_t sum = 14695981039346656037ull;
		for (auto& [uuid, object] : kenv.globalUuidMap) {
			for (uint8_t b : uuid) sum = (sum ^ b) * 1099511628211ull;
			sum = (sum ^ (uint64_t)object->getClassFullID()) * 1099511628211ull;
		}
		return sum;
	}

	// Then the own changes must be collected first: a new object can get the address of one that was just deleted here
	bool newOrGone(const LevelSync::Commit& commit)
	{
		return std::any_of(commit.changes.begin(), commit.changes.end(), [](auto& change) { return change.kind != LevelSync::Change::CHANGED; });
	}

	uint32_t colorOf(uint8_t number)
	{
		static const uint32_t colors[] = { 0xFF40C0FF, 0xFFFF9030, 0xFF60FF60, 0xFFFF60FF };	// blue, orange, green, pink for the 3D view
		return colors[number % 4];
	}

	bool startNetwork()
	{
		static const bool works = [] { WSADATA data; return WSAStartup(MAKEWORD(2, 2), &data) == 0; }();
		return works;
	}
}

struct Together::Link {
	SOCKET socket;
	Bytes in, out;
	size_t read = 0, sent = 0, limit = MAX_HELLO;
	bool open = true, connecting = false;

	Link(SOCKET socket) : socket(socket)
	{
		u_long yes = 1;
		ioctlsocket(socket, FIONBIO, &yes);
		BOOL now = TRUE;
		setsockopt(socket, IPPROTO_TCP, TCP_NODELAY, (const char*)&now, sizeof(now));
		BOOL alive = TRUE;
		setsockopt(socket, SOL_SOCKET, SO_KEEPALIVE, (const char*)&alive, sizeof(alive));
	}
	~Link() { closesocket(socket); }
	Link(const Link&) = delete;

	void send(uint8_t type, const Bytes& bytes)
	{
		const uint32_t length = (uint32_t)bytes.size() + 1;
		out.insert(out.end(), (const uint8_t*)&length, (const uint8_t*)&length + 4);
		out.push_back(type);
		out.insert(out.end(), bytes.begin(), bytes.end());
	}

	void pump()
	{
		if (!open) return;
		if (connecting) {
			fd_set can, failed;
			FD_ZERO(&can); FD_ZERO(&failed);
			FD_SET(socket, &can); FD_SET(socket, &failed);
			timeval none = { 0, 0 };
			select(0, nullptr, &can, &failed, &none);
			if (FD_ISSET(socket, &failed)) open = false;
			if (!FD_ISSET(socket, &can)) return;
			connecting = false;
		}
		// A few megabytes per frame, so that the window stays alive while a level is sent
		for (size_t most = 8u << 20; sent < out.size() && most;) {
			const int n = ::send(socket, (const char*)out.data() + sent, (int)std::min<size_t>({ out.size() - sent, most, 1u << 18 }), 0);
			if (n <= 0) {
				if (WSAGetLastError() != WSAEWOULDBLOCK) open = false;
				break;
			}
			sent += n;
			most -= n;
		}
		if (sent == out.size()) { out.clear(); sent = 0; }
		if (read) { in.erase(in.begin(), in.begin() + read); read = 0; }
		static thread_local char part[1 << 18];
		for (size_t most = 8u << 20; most;) {
			const int n = recv(socket, part, (int)std::min(most, sizeof(part)), 0);
			if (n <= 0) {
				if (n == 0 || WSAGetLastError() != WSAEWOULDBLOCK) open = false;
				break;
			}
			in.insert(in.end(), part, part + n);
			most -= n;
			if (in.size() > limit + (16u << 20)) break;
		}
	}

	bool next(uint8_t& type, Bytes& bytes)
	{
		if (in.size() - read < 5) return false;
		uint32_t length;
		memcpy(&length, in.data() + read, 4);
		if (length == 0 || length > limit) {
			open = false;
			in.clear();
			read = 0;
			return false;
		}
		if (in.size() - read - 4 < length) return false;
		type = in[read + 4];
		bytes.assign(in.begin() + read + 5, in.begin() + read + 4 + length);
		read += 4 + length;
		return true;
	}
	float progress() const	// of a big message
	{
		uint32_t length = 0;
		if (in.size() < 5) return 0.0f;
		memcpy(&length, in.data(), 4);
		return length ? std::min(1.0f, (float)in.size() / (float)length) : 0.0f;
	}
};

Together::Together() : m_listen((uintptr_t)INVALID_SOCKET) {}

Together::~Together()
{
	if (m_listen != (uintptr_t)INVALID_SOCKET) closesocket((SOCKET)m_listen);
	std::error_code error;
	if (m_state == JOINED) std::filesystem::remove_all(ourFolder("guest"), error);
}

void Together::say(const std::string& text)
{
	m_message = text;
	m_messageTime = SDL_GetTicks();
}

bool Together::host(EditorInterface& ui, bool onlyThisComputer)
{
	if (active() || !ui.kenv.levelLoaded || ui.kenv.version != KEnvironment::KVERSION_ARTHUR) return false;
	const SOCKET listening = startNetwork() ? socket(AF_INET, SOCK_STREAM, IPPROTO_TCP) : INVALID_SOCKET;
	sockaddr_in here = {};
	here.sin_family = AF_INET;
	here.sin_port = htons(port);
	here.sin_addr.s_addr = htonl(onlyThisComputer ? INADDR_LOOPBACK : INADDR_ANY);
	BOOL alone = TRUE;
	if (listening != INVALID_SOCKET) setsockopt(listening, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, (const char*)&alone, sizeof(alone));
	if (listening == INVALID_SOCKET || bind(listening, (sockaddr*)&here, sizeof(here)) || listen(listening, 4)) {
		if (listening != INVALID_SOCKET) closesocket(listening);
		say("Hosting did not work. Maybe another program already hosts on this PC.");
		return false;
	}
	u_long yes = 1;
	ioctlsocket(listening, FIONBIO, &yes);
	m_listen = (uintptr_t)listening;

	m_code = fmt::format("{:06}", std::uniform_int_distribution<int>(0, 999999)(*std::make_unique<std::random_device>()));
	m_addresses.clear();
	char name[256];
	addrinfo hints = {}, *list = nullptr;
	hints.ai_family = AF_INET;
	if (!onlyThisComputer && !gethostname(name, sizeof(name)) && !getaddrinfo(name, nullptr, &hints, &list)) {
		for (addrinfo* a = list; a; a = a->ai_next)
			if (inet_ntop(AF_INET, &((sockaddr_in*)a->ai_addr)->sin_addr, name, sizeof(name))) m_addresses.push_back(name);
		freeaddrinfo(list);
	}
	removeOldFolders();
	m_sync.begin(ui.kenv, 0);
	m_state = HOSTING;
	m_levelLoads = ui.levelLoads;
	m_number = 0;
	m_nextNumber = 1;
	m_version = 0;
	m_wrongCodes = 0;
	m_selected = NOTHING;
	m_touched.clear();
	m_players.clear();
	m_message.clear();
	return true;
}

bool Together::join(EditorInterface& ui, const std::string& address, const std::string& code)
{
	if (active() || ui.kenv.version != KEnvironment::KVERSION_ARTHUR || !startNetwork()) return false;
	addrinfo hints = {}, *found = nullptr;
	hints.ai_family = AF_INET;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_flags = AI_NUMERICHOST;	// only numbers, so nothing is asked on the internet
	if (getaddrinfo(address.c_str(), std::to_string(port).c_str(), &hints, &found)) {
		say("This is not an address. It looks like 192.168.1.20");
		return false;
	}
	m_host = std::make_shared<Link>(socket(AF_INET, SOCK_STREAM, IPPROTO_TCP));
	m_host->limit = MAX_MESSAGE;
	m_host->connecting = true;
	connect(m_host->socket, found->ai_addr, (int)found->ai_addrlen);
	freeaddrinfo(found);
	m_host->send(HELLO, Out().put(MAGIC).put(PROTOCOL).text(code).text(cleanText(m_name)).put(gameSum(ui.kenv)).bytes);
	m_state = JOINING;
	m_lastPose = SDL_GetTicks();
	m_message.clear();
	return true;
}

void Together::leave(EditorInterface& ui, const std::string& why)
{
	if (m_state == JOINED) {
		// The level stays open, but it is not the one of the own folder: saving would write over that
		ui.noSaving.clear();
		ui.kenv.outGamePath = m_oldFolder;
		ui.kenv.levelPath = m_oldFolder;
		std::error_code error;
		std::filesystem::remove_all(ourFolder("guest"), error);
	}
	if (m_listen != (uintptr_t)INVALID_SOCKET) closesocket((SOCKET)m_listen);
	m_listen = (uintptr_t)INVALID_SOCKET;
	m_state = ALONE;
	m_host.reset();
	m_players.clear();
	m_pending.clear();
	m_sync.end();
	if (!why.empty()) {
		say(why);
		show = true;
	}
}

void Together::sendAll(uint8_t type, const Bytes& bytes, const Player* except)
{
	if (m_state == JOINED) m_host->send(type, bytes);
	else
		for (auto& player : m_players)
			if (&player != except && player.known) player.link->send(type, bytes);
}

void Together::sharePlayers()
{
	for (auto& to : m_players) {
		if (!to.known) continue;
		Out out;
		uint32_t count = 1;
		for (auto& other : m_players) count += &other != &to && other.known;
		out.put(count).put(m_number).text(cleanText(m_name)).put(m_selected);
		for (auto& other : m_players)
			if (&other != &to && other.known) out.put(other.number).text(other.name).put(other.selected);
		to.link->send(PLAYERS, out.bytes);
	}
}

std::string Together::lockedBy(CKObject* object) const
{
	const uint32_t uid = object && active() ? m_sync.uidOf(object) : NOTHING;
	if (uid != NOTHING)
		for (auto& player : m_players)
			if (player.selected == uid) return player.name;
	return "";
}

bool Together::touchesLocked(const LevelSync::Commit& commit, uint8_t except) const
{
	auto touches = [&](uint32_t selected) {
		if (selected == NOTHING) return false;
		uint32_t node = NOTHING;
		if (CKObject* object = m_sync.object(selected))
			if (CKHook* hook = object->dyncast<CKHook>(); hook && hook->node.bound && hook->node.get()) node = m_sync.uidOf(hook->node.get());
		return std::any_of(commit.changes.begin(), commit.changes.end(), [&](auto& change) { return change.uid == selected || change.uid == node && node != NOTHING; });
	};
	if (m_number != except && touches(m_selected)) return true;
	return std::any_of(m_players.begin(), m_players.end(), [&](const Player& player) { return player.number != except && touches(player.selected); });
}

void Together::deselect(EditorInterface& ui, MapWindow& map)
{
	ui.carry.active = false;
	ui.rayHits.clear();
	ui.nearestRayHit = nullptr;
	ui.picked = nullptr;
	ui.selNode = nullptr;
	ui.selectedHook = nullptr;
	map.deselect();
}

// Changes the level, and the windows and the 3D view follow
bool Together::apply(EditorInterface& ui, MapWindow& map, const LevelSync::Commit& commit)
{
	if (commit.empty()) return true;
	bool gone = false, models = false, grounds = false;
	std::vector<int> textures;
	for (auto& change : commit.changes) {
		gone |= change.kind == LevelSync::Change::GONE;
		models |= (change.type & 63) == 10;
		grounds |= change.type == (uint32_t)CGround::FULL_ID || change.type == (uint32_t)CDynamicGround::FULL_ID || change.type == (uint32_t)CWall::FULL_ID;
		if (change.type == (uint32_t)CTextureDictionary::FULL_ID) textures.push_back(change.sector);
	}
	if (gone) {
		if (CKObject* object = map.selected(); object && std::any_of(commit.changes.begin(), commit.changes.end(), [&](auto& change) { return change.kind == LevelSync::Change::GONE && m_sync.object(change.uid) == object; }))
			deselect(ui, map);
		ui.rayHits.clear();
		ui.nearestRayHit = nullptr;
		ui.picked = nullptr;
		ui.carry.active = false;
		map.removing.forget();
	}
	if (!m_sync.apply(ui.kenv, commit)) return false;
	if (gone || models) ui.progeocache.clear();
	if (gone || grounds) ui.gndmdlcache.clear();
	for (int sector : textures) {
		if (sector < 0) ui.protexdict.reset(ui.kenv.levelObjects.getFirst<CTextureDictionary>());
		else if (sector < (int)ui.str_protexdicts.size()) ui.str_protexdicts[sector].reset(ui.kenv.sectorObjects[sector].getFirst<CTextureDictionary>());
	}
	if (!textures.empty()) ui.progeocache.clear();
	if (gone) map.thingsRemoved(ui);
	else map.logic.changed();
	return true;
}

bool Together::undoPending(EditorInterface& ui, MapWindow& map)
{
	for (auto it = m_pending.rbegin(); it != m_pending.rend(); ++it)
		if (!it->undone) {
			if (!apply(ui, map, it->undo)) return false;
			it->undone = true;
		}
	return true;
}

// Something that comes earlier in the order of the host than the own changes that it has not answered
bool Together::receive(EditorInterface& ui, MapWindow& map, const LevelSync::Commit& commit)
{
	const bool gone = std::any_of(commit.changes.begin(), commit.changes.end(), [](auto& change) { return change.kind == LevelSync::Change::GONE; });
	if (newOrGone(commit) || m_sync.changedHere(ui.kenv, commit)) flush(ui, map);
	if (m_state != JOINED) return true;
	bool same = gone;
	for (auto& pending : m_pending)
		for (auto& mine : pending.commit.changes)
			if (!pending.undone && !same) same = std::any_of(commit.changes.begin(), commit.changes.end(), [&](auto& change) { return change.uid == mine.uid; });
	if (same && !undoPending(ui, map)) return false;
	return apply(ui, map, commit);
}

void Together::flush(EditorInterface& ui, MapWindow& map)
{
	LevelSync::Commit undo;
	LevelSync::Commit commit = m_sync.collect(ui.kenv, &undo);
	if (commit.empty()) return;
	if (touchesLocked(commit, m_number)) {
		if (!apply(ui, map, undo)) return leave(ui, "Something went wrong with a change. Please start again.");
		return say("Somebody else is working on this. Your change was taken back.");
	}
	if (m_state == HOSTING) {
		++m_version;
		for (auto& change : commit.changes) m_touched[change.uid] = { m_version, m_number };
		sendAll(CHANGE, Out().put(m_version).put(m_sync.sum()).block(commit.write()).bytes);
	}
	else {
		m_host->send(COMMIT, Out().put(m_epoch).put(m_version).block(commit.write()).bytes);
		m_pending.push_back({ std::move(commit), std::move(undo) });
	}
}

void Together::welcome(EditorInterface& ui, Player& player)
{
	auto& kenv = ui.kenv;
	const auto folder = ourFolder("host"), level = folder / fmt::format("LVL{:03d}", kenv.openedLevel);
	std::error_code error;
	std::filesystem::remove_all(folder, error);
	std::filesystem::create_directories(level, error);
	// Texts and voices are files of their own that the editor does not write
	for (auto& entry : std::filesystem::directory_iterator(kenv.levelFile(kenv.levelPath, kenv.openedLevel).parent_path(), error))
		if (entry.is_regular_file(error) && entry.path().filename().string().find("LLOC") != std::string::npos)
			std::filesystem::copy_file(entry.path(), level / entry.path().filename(), error);
	const std::string before = kenv.outGamePath;
	kenv.outGamePath = folder.string();
	kenv.saveLevel(kenv.openedLevel);
	kenv.outGamePath = before;

	Out out;
	out.put(player.number).put((int32_t)kenv.openedLevel).put(m_version);
	const std::vector<uint32_t> uids = m_sync.uidsInOrder(kenv);
	out.put((uint32_t)uids.size()).raw(uids.data(), uids.size() * 4);
	std::vector<std::filesystem::path> files;
	for (auto& entry : std::filesystem::directory_iterator(level, error)) files.push_back(entry.path());
	out.put((uint32_t)files.size());
	Bytes bytes;
	for (auto& file : files) {
		readFile(file, bytes);
		out.text(file.filename().string()).block(bytes);
	}
	out.put(m_sync.sum()).put(kenv.rawLinkBase);
	std::filesystem::remove_all(folder, error);
	player.link->send(LEVEL, out.bytes);
}

bool Together::enter(EditorInterface& ui, const Bytes& bytes)
{
	In in{ bytes };
	m_number = in.get<uint8_t>();
	const int level = in.get<int32_t>();
	m_version = in.get<uint32_t>();
	const uint32_t count = in.get<uint32_t>();
	if (level < 0 || level > 99 || count > bytes.size() / 4) return false;
	std::vector<uint32_t> uids(count);
	for (auto& uid : uids) uid = in.get<uint32_t>();
	removeOldFolders();
	const auto folder = ourFolder("guest"), files = folder / fmt::format("LVL{:03d}", level);
	std::error_code error;
	std::filesystem::remove_all(folder, error);
	std::filesystem::create_directories(files, error);
	const uint32_t fileCount = in.get<uint32_t>();
	for (uint32_t i = 0; i < fileCount && !in.bad; ++i) {
		const std::string name = in.text(40);
		const Bytes content = in.block();
		if (in.bad || !goodFileName(name)) return false;
		std::ofstream file(files / name, std::ios::binary);
		file.write((const char*)content.data(), content.size());
		if (!file) return false;
	}
	const uint64_t sum = in.get<uint64_t>();
	const auto base = in.get<KEnvironment::RawLinkBase>();
	if (in.bad) return false;
	m_oldFolder = ui.kenv.outGamePath;
	ui.kenv.outGamePath = folder.string();
	m_state = JOINED;	// from here on, leaving puts the folder back
	if (!ui.openLevel(level)) return false;
	// Raw bytes go from one editor to the other: both need the same numbers in them
	ui.kenv.moveRawLinks(ui.kenv.rawLinkBase, base);
	ui.kenv.rawLinkBase = base;
	if (!m_sync.begin(ui.kenv, m_number, &uids)) return false;
	ui.foreignLevel = true;
	ui.noSaving = "Only the host can save while you edit together.";
	m_levelLoads = ui.levelLoads;
	m_epoch = 0;
	m_selected = NOTHING;
	m_pending.clear();
	if (m_sync.sum() != sum) {
		printf("Together: the level is not the same after joining\n");
		return false;
	}
	return true;
}

void Together::hostMessage(EditorInterface& ui, MapWindow& map, Player& from, uint8_t type, const Bytes& bytes)
{
	In in{ bytes };
	if (!from.known) {
		const bool ours = type == HELLO && in.get<uint32_t>() == MAGIC;
		const uint32_t protocol = in.get<uint32_t>();
		const std::string code = in.text(16), name = in.text(40);
		const uint64_t game = in.get<uint64_t>();
		std::string no;
		if (!ours || in.bad) no = "This is not Arthuritis.";
		else if (protocol != PROTOCOL) no = "The two editors have different versions. Use the same one on both PCs.";
		else if (m_wrongCodes >= 10) no = "Too many wrong codes. The host has to start again.";
		else if (code != m_code) { no = "The code is wrong."; ++m_wrongCodes; }
		else if (game != gameSum(ui.kenv)) no = fmt::format("{} The host has {} shared objects.", OTHER_GAME, ui.kenv.globalUuidMap.size());
		if (!no.empty()) {
			from.link->send(NO, Out().text(no).bytes);
			from.since = 1;	// closed as soon as this is sent
			return;
		}
		flush(ui, map);
		from.name = cleanText(name);
		from.number = (uint8_t)m_nextNumber++;
		from.known = true;
		from.link->limit = MAX_MESSAGE;
		welcome(ui, from);
		say(from.name + " joined.");
		return sharePlayers();
	}
	if (type == POSE) {
		from.position = in.get<Vector3>();
		from.direction = in.get<Vector3>();
		if (!in.bad) sendAll(POSE, Out().put(from.number).put(from.position).put(from.direction).bytes, &from);
	}
	else if (type == SELECT) {
		const uint32_t uid = in.get<uint32_t>();
		const bool taken = uid != NOTHING && (uid == m_selected || std::any_of(m_players.begin(), m_players.end(), [&](auto& other) { return &other != &from && other.selected == uid; }));
		from.selected = taken || in.bad ? NOTHING : uid;
		if (taken) from.link->send(DENIED, Out().put(uid).bytes);
		sharePlayers();
	}
	else if (type == COMMIT) {
		const uint32_t epoch = in.get<uint32_t>(), base = in.get<uint32_t>();
		LevelSync::Commit commit;
		if (epoch != from.epoch) return;	// it was made on top of a refused one, and is taken back there
		const bool readable = commit.read(in.block()) && !in.bad;
		if (readable && (newOrGone(commit) || m_sync.changedHere(ui.kenv, commit))) flush(ui, map);	// own changes come first, and may use what goes
		bool ok = readable && !touchesLocked(commit, from.number);
		for (auto& change : commit.changes) {
			auto it = m_touched.find(change.uid);
			if (it != m_touched.end() && it->second.version > base && it->second.player != from.number) ok = false;
			if (change.kind == LevelSync::Change::NEW && change.uid >> 24 != from.number + 1u) ok = false;
		}
		ok = ok && apply(ui, map, commit);
		if (!ok) {
			++from.epoch;
			from.link->send(REFUSED, {});
			return;
		}
		++m_version;
		for (auto& change : commit.changes) m_touched[change.uid] = { m_version, from.number };
		from.link->send(ACCEPTED, Out().put(m_version).put(m_sync.sum()).bytes);
		sendAll(CHANGE, Out().put(m_version).put(m_sync.sum()).block(commit.write()).bytes, &from);
	}
}

void Together::guestMessage(EditorInterface& ui, MapWindow& map, uint8_t type, const Bytes& bytes)
{
	In in{ bytes };
	if (type == NO) {
		std::string why = in.text(200);
		if (why.starts_with(OTHER_GAME)) why += fmt::format("\n\nThis PC has {}, from this file:\n{}\n\nPut the GAME.KWN of the host into this folder, then start Arthuritis again:\n{}", ui.kenv.globalUuidMap.size(), ui.kenv.gameFile, ui.kenv.outGamePath);
		return leave(ui, why);
	}
	if (m_state == JOINING) {
		if (type == LEVEL && !enter(ui, bytes)) leave(ui, "Joining did not work: the level is not the same on both PCs.");
		return;
	}
	auto check = [&](uint64_t sum) {
		if (m_state == JOINED && m_pending.empty() && sum != m_sync.sum()) leave(ui, "The two levels are not the same any more. Please join again.");
	};
	if (type == PLAYERS) {
		std::vector<Player> now;
		const uint32_t count = in.get<uint32_t>();
		for (uint32_t i = 0; i < count && !in.bad; ++i) {
			Player player;
			player.number = in.get<uint8_t>();
			for (auto& old : m_players)
				if (old.number == player.number) player = old;
			player.name = cleanText(in.text(40));
			player.selected = in.get<uint32_t>();
			player.known = true;
			now.push_back(player);
		}
		if (!in.bad) m_players = std::move(now);
	}
	else if (type == POSE) {
		const uint8_t number = in.get<uint8_t>();
		for (auto& player : m_players)
			if (player.number == number) {
				player.position = in.get<Vector3>();
				player.direction = in.get<Vector3>();
			}
	}
	else if (type == DENIED) {
		if (in.get<uint32_t>() == m_selected) {
			m_selected = NOTHING;
			deselect(ui, map);
			say("Somebody else is working on this.");
		}
	}
	else if (type == CHANGE) {
		const uint32_t version = in.get<uint32_t>();
		const uint64_t sum = in.get<uint64_t>();
		LevelSync::Commit commit;
		if (!commit.read(in.block()) || !receive(ui, map, commit)) return leave(ui, "A change did not fit. Please join again.");
		m_version = version;
		check(sum);
	}
	else if (type == ACCEPTED && !m_pending.empty()) {
		const uint32_t version = in.get<uint32_t>();
		const uint64_t sum = in.get<uint64_t>();
		Pending first = std::move(m_pending.front());
		m_pending.erase(m_pending.begin());
		if (first.undone && !receive(ui, map, first.commit)) return leave(ui, "A change did not fit. Please join again.");
		m_version = version;
		check(sum);
	}
	else if (type == REFUSED) {
		if (!m_pending.empty()) flush(ui, map);	// built on the refused one, so it goes too
		if (m_state != JOINED) return;
		if (!undoPending(ui, map)) return leave(ui, "A change did not fit. Please join again.");
		m_pending.clear();
		++m_epoch;
		say("Somebody else changed this at the same moment. Your last change was taken back.");
	}
}

void Together::update(EditorInterface& ui, MapWindow& map)
{
	if (m_state == ALONE) return;
	const uint32_t now = SDL_GetTicks();
	if (m_state != JOINING && m_levelLoads != ui.levelLoads) return leave(ui, "Another level was opened, so editing together has ended.");
	uint8_t type;
	Bytes bytes;

	if (m_state == HOSTING) {
		const SOCKET caller = accept((SOCKET)m_listen, nullptr, nullptr);
		if (caller != INVALID_SOCKET) {
			if (m_players.size() >= 4 || m_nextNumber > 200) closesocket(caller);
			else {
				Player player;
				player.link = std::make_shared<Link>(caller);
				player.since = now + 2;
				m_players.push_back(std::move(player));
			}
		}
		for (size_t i = 0; i < m_players.size(); ++i) {
			auto link = m_players[i].link;
			link->pump();
			while (link->next(type, bytes)) hostMessage(ui, map, m_players[i], type, bytes);
			if (m_state != HOSTING) return;
			const bool silent = !m_players[i].known && (m_players[i].since == 1 ? link->out.empty() : now + 2 - m_players[i].since > 10000 && now + 2 > m_players[i].since);
			if (!link->open || silent) {
				const Player left = m_players[i];
				m_players.erase(m_players.begin() + i--);
				if (left.known) {
					say(left.name + " left.");
					sharePlayers();
				}
			}
		}
	}
	else {
		auto link = m_host;
		link->pump();
		while (m_state != ALONE && link->next(type, bytes)) guestMessage(ui, map, type, bytes);
		if (m_state == ALONE) return;
		if (!link->open) return leave(ui, m_state == JOINING ? "Nobody hosts at this address, or the host's firewall blocks it." : "The host has stopped, or the connection is gone.");
		if (m_state == JOINING) {
			if (link->in.empty() && now - m_lastPose > 15000) leave(ui, "No answer from this address.");
			return;
		}
	}

	// The own selection locks the thing for the others
	CKObject* object = map.selected();
	if (const std::string who = lockedBy(object); !who.empty()) {
		say(names().of(object) + " is locked: " + who + " is working on it.");
		deselect(ui, map);
		object = nullptr;
	}
	const uint32_t selected = object ? m_sync.uidOf(object) : NOTHING;
	if (selected != m_selected) {
		m_selected = selected;
		if (m_state == HOSTING) sharePlayers();
		else m_host->send(SELECT, Out().put(selected).bytes);
	}

	if (now - m_lastPose > 50) {
		m_lastPose = now;
		Out out;
		if (m_state == HOSTING) out.put(m_number);
		sendAll(POSE, out.put(ui.camera.position).put(ui.camera.direction).bytes);
	}

	// Not while something is dragged or typed: it would be sent again and again
	if (!ui.carry.active && !ImGui::IsAnyMouseDown() && !ImGui::IsAnyItemActive() && m_sync.glance(ui.kenv, 1500)) flush(ui, map);
}

void Together::draw3D(EditorInterface& ui)
{
	if (m_state != HOSTING && m_state != JOINED) return;
	for (auto& player : m_players) {
		if (!player.known) continue;
		const uint32_t color = colorOf(player.number);
		auto line = [&](const Vector3& a, const Vector3& b) {
			for (const Vector3& side : { Vector3(0.0f, 0.0f, 0.0f), Vector3(0.0f, 0.02f, 0.0f), Vector3(0.02f, 0.0f, 0.0f) }) ui.gfx->drawLine3D(a + side, b + side, color);
		};
		// A head that looks where the player looks, as in Minecraft
		Vector3 ahead = player.direction.len3() > 0.01f ? player.direction.normal() : Vector3(0.0f, 0.0f, 1.0f);
		Vector3 right = Vector3(0.0f, 1.0f, 0.0f).cross(ahead);
		right = right.len3() > 0.01f ? right.normal() : Vector3(1.0f, 0.0f, 0.0f);
		const Vector3 up = ahead.cross(right), middle = player.position;
		const float size = 0.4f;
		Vector3 corner[8];
		for (int i = 0; i < 8; ++i) corner[i] = middle + right * (i & 1 ? size : -size) + up * (i & 2 ? size : -size) + ahead * (i & 4 ? size : -size);
		for (int i = 0; i < 8; ++i)
			for (int bit : { 1, 2, 4 })
				if (!(i & bit)) line(corner[i], corner[i | bit]);
		for (float x : { -0.16f, 0.16f }) {	// eyes
			const Vector3 eye = middle + ahead * size + right * x + up * 0.1f;
			line(eye - up * 0.07f, eye + up * 0.07f);
		}
		line(middle + ahead * size, middle + ahead * 1.5f);
		// The thing it works on
		CKObject* object = m_sync.object(player.selected);
		CKHook* hook = object ? object->dyncast<CKHook>() : nullptr;
		if (hook && hook->node.bound && hook->node.get() && ui.isSectorShown(ui.sectorOfNode(hook->node.get()))) {
			const Vector3 at = hook->node->getGlobalMatrix().getTranslationVector();
			for (float y : { 0.05f, 1.0f, 2.0f })
				for (int i = 0; i < 16; ++i) {
					const float a = i * 0.3927f, b = a + 0.3927f;
					line(at + Vector3(cosf(a), y, sinf(a)), at + Vector3(cosf(b), y, sinf(b)));
				}
		}
	}
}

void Together::drawNames(EditorInterface& ui)
{
	const float width = (float)ui.g_window->getWidth(), height = (float)ui.g_window->getHeight();
	ImDrawList* draw = ImGui::GetBackgroundDrawList(ImGui::GetMainViewport());
	const ImVec2 origin = ImGui::GetMainViewport()->Pos;
	auto label = [&](const ImVec2& at, const std::string& text, uint32_t color) {
		const ImVec2 size = ImGui::CalcTextSize(text.c_str());
		const ImVec2 pos(at.x - size.x * 0.5f, at.y - size.y);
		draw->AddRectFilled(ImVec2(pos.x - 4.0f, pos.y - 2.0f), ImVec2(pos.x + size.x + 4.0f, pos.y + size.y + 2.0f), IM_COL32(0, 0, 0, 150), 3.0f);
		draw->AddText(pos, color, text.c_str());
	};
	if (m_state == HOSTING || m_state == JOINED)
		for (auto& player : m_players) {
			if (!player.known) continue;
			const Vector3 p = player.position + Vector3(0.0f, 0.8f, 0.0f);
			const auto& m = ui.camera.sceneMatrix.m;
			const float x = p.x * m[0][0] + p.y * m[1][0] + p.z * m[2][0] + m[3][0], y = p.x * m[0][1] + p.y * m[1][1] + p.z * m[2][1] + m[3][1], w = p.x * m[0][3] + p.y * m[1][3] + p.z * m[2][3] + m[3][3];
			if (w < 0.1f) continue;
			const uint32_t c = colorOf(player.number);
			label(ImVec2(origin.x + (x / w + 1.0f) * 0.5f * width, origin.y + (1.0f - y / w) * 0.5f * height), fmt::format("{} ({:.0f} m)", player.name, (player.position - ui.camera.position).len3()), IM_COL32(c >> 16 & 255, c >> 8 & 255, c & 255, 255));
		}
	if (!m_message.empty() && !show && SDL_GetTicks() - m_messageTime < 5000) label(ImVec2(origin.x + width * 0.5f, origin.y + height - 40.0f), m_message, IM_COL32(255, 220, 120, 255));
}

void Together::window(EditorInterface& ui, MapWindow& map)
{
	drawNames(ui);
	if (!show) return;
	ImGui::SetNextWindowSize(ImVec2(360.0f, 0.0f), ImGuiCond_FirstUseEver);
	if (ImGui::Begin("Together", &show)) {
		ImGui::PushTextWrapPos(0.0f);
		if (m_state == ALONE) {
			ImGui::TextUnformatted("Edit a level with somebody on another PC. Both need Arthuritis and the game.");
			ImGui::InputText("Your name", m_name, sizeof(m_name));
			ImGui::TextDisabled("Game file: %s", ui.kenv.gameFile.c_str());
			ImGui::SeparatorText("You have the level");
			ImGui::BeginDisabled(!ui.kenv.levelLoaded || ui.kenv.version != KEnvironment::KVERSION_ARTHUR);
			if (ImGui::Button("Host")) host(ui);
			ImGui::EndDisabled();
			ImGui::SetItemTooltip("The others in your home network can then join with a code.\nWindows may ask if you allow it.");
			ImGui::SeparatorText("The other one has the level");
			ImGui::InputTextWithHint("Address", "192.168.1.20", m_address, sizeof(m_address));
			ImGui::InputText("Code", m_codeTyped, sizeof(m_codeTyped), ImGuiInputTextFlags_CharsDecimal);
			ImGui::BeginDisabled(!m_address[0] || !m_codeTyped[0]);
			if (ImGui::Button("Join")) join(ui, m_address, m_codeTyped);
			ImGui::EndDisabled();
			ImGui::TextDisabled("Save your own level first: joining opens the level of the host.");
		}
		else if (m_state == JOINING) {
			ImGui::TextUnformatted(m_host->in.empty() ? "Waiting for the host..." : "Getting the level...");
			ImGui::ProgressBar(m_host->progress());
			if (ImGui::Button("Stop")) leave(ui);
		}
		else {
			if (m_state == HOSTING) {
				ImGui::Text("Code: %s", m_code.c_str());
				if (!m_addresses.empty()) ImGui::TextUnformatted(m_addresses.size() == 1 ? "Address:" : "Address, try the first one first:");
				for (auto& address : m_addresses) ImGui::BulletText("%s", address.c_str());
			}
			else ImGui::TextUnformatted("You are in the level of the host. Only the host can save it.");
			ImGui::SeparatorText("Who is here");
			bool nobody = true;
			for (auto& player : m_players) {
				if (!player.known) continue;
				nobody = false;
				ImGui::PushID(player.number);
				CKObject* object = m_sync.object(player.selected);
				const uint32_t c = colorOf(player.number);
				ImGui::TextColored(ImVec4((c >> 16 & 255) / 255.0f, (c >> 8 & 255) / 255.0f, (c & 255) / 255.0f, 1.0f), "%s", player.name.c_str());
				if (object) {
					ImGui::SameLine();
					ImGui::Text("works on %s", names().of(object).c_str());
				}
				if (ImGui::Button("Go there")) {
					const Vector3 away = player.direction.len3() > 0.01f ? player.direction.normal() : Vector3(0.0f, 0.0f, 1.0f);
					ui.camera.position = player.position - away * 5.0f + Vector3(0.0f, 1.0f, 0.0f);
				}
				ImGui::PopID();
			}
			if (nobody) ImGui::TextDisabled("Nobody yet.");
			ImGui::Separator();
			if (ImGui::Button(m_state == HOSTING ? "Stop hosting" : "Leave")) leave(ui);
		}
		if (!m_message.empty()) ImGui::TextColored(ImVec4(1.0f, 0.86f, 0.47f, 1.0f), "%s", m_message.c_str());
		ImGui::PopTextWrapPos();
	}
	ImGui::End();
}
