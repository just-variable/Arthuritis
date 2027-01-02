#include "Names.h"

#include "EditorInterface.h"
#include "EditorUI/EnglishNames.h"
#include "File.h"
#include "KEnvironment.h"
#include "CoreClasses/CKCinematicNode.h"
#include "CoreClasses/CKLogic.h"
#include "../contracts/text_cut.h"

#include <fmt/format.h>

#include <algorithm>
#include <cctype>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <regex>
#include <set>
#include <tuple>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <ShlObj.h>

using namespace arthuritis;
using EditorUI::EditorInterface;
namespace EnglishNames = EditorUI::EnglishNames;

namespace {
	bool isDigit(char c) { return c >= '0' && c <= '9'; }

	size_t length(const std::string& s) { return std::count_if(s.begin(), s.end(), [](char c) { return (c & 0xC0) != 0x80; }); }

	std::string tidy(const std::string& s)
	{
		std::string r;
		for (char c : s)
			if (c != ' ' || (!r.empty() && r.back() != ' '))
				r += c;
		while (!r.empty() && strchr(" ,-:;", r.back()))
			r.pop_back();
		size_t start = r.find_first_not_of(" ,-:;");
		r.erase(0, start == r.npos ? r.size() : start);
		if (!r.empty())
			r[0] = (char)std::toupper((unsigned char)r[0]);
		return r;
	}

	// Short names written by Qwen: long English name -> short one
	const std::unordered_map<std::string, std::string>& writtenNames()
	{
		static const auto map = [] {
			std::unordered_map<std::string, std::string> m;
			auto [ptr, size] = GetResourceContent("Short_Arthur.tsv");
			const char* p = (const char*)ptr, *end = p + (ptr ? size : 0);
			while (p < end) {
				const char* lineEnd = std::find(p, end, '\n');
				const char* tab = std::find(p, lineEnd, '\t');
				if (tab != lineEnd) {
					std::string text(tab + 1, lineEnd);
					if (!text.empty() && text.back() == '\r') text.pop_back();
					m.emplace(std::string(p, tab), std::move(text));
				}
				p = lineEnd + 1;
			}
			return m;
			}();
		return map;
	}

	// "Name_012" -> "Name" and "_012"
	std::pair<std::string, std::string> splitCounter(const std::string& s)
	{
		size_t end = s.size();
		while (true) {
			size_t p = end;
			while (p > 0 && isDigit(s[p - 1])) --p;
			if (p == end || p == 0 || s[p - 1] != '_') break;
			end = p - 1;
		}
		return { s.substr(0, end), s.substr(end) };
	}

	std::string shortEnglish(const std::string& full, size_t maxChars)
	{
		std::string clean = cleanName(full);
		if (length(clean) <= maxChars)
			return clean;
		auto it = writtenNames().find(full);
		std::string counter;
		if (it == writtenNames().end()) {
			auto [base, number] = splitCounter(full);
			it = writtenNames().find(base);
			counter = number;
			std::replace(counter.begin(), counter.end(), '_', ' ');
		}
		return shortenName(it != writtenNames().end() ? it->second + counter : clean, maxChars);
	}

	std::string documentsFile()
	{
		PWSTR folder = nullptr;
		std::string result;
		if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &folder)))
			result = (std::filesystem::path(folder) / "Arthuritis" / "own-names.tsv").u8string();
		CoTaskMemFree(folder);
		return result;
	}

	std::filesystem::path favouritesFile(const std::string& namesFile)
	{
		return std::filesystem::u8path(namesFile).parent_path() / "favourites.tsv";
	}

	std::string withoutTabs(std::string s)
	{
		for (char& c : s)
			if (c == '\t' || c == '\n' || c == '\r') c = ' ';
		return s;
	}
}

bool arthuritis::writeUserFile(const std::filesystem::path& path, const std::string& text)
{
	std::error_code error;
	std::filesystem::create_directories(path.parent_path(), error);
	// First complete in a second file, so that nothing is lost if something goes wrong
	auto temporary = path;
	temporary += ".new";
	{
		std::ofstream out(temporary, std::ios::binary);
		out << text;
		out.flush();
		if (!out)
			return false;
	}
	std::filesystem::rename(temporary, path, error);
	return !error;
}

std::filesystem::path Names::folder()
{
	if (m_path.empty())
		m_path = documentsFile();
	return std::filesystem::u8path(m_path).parent_path();
}

int arthuritis::sectorOfName(const std::string& name)
{
	if (name.size() > 3 && (name[0] == 's' || name[0] == 'S') && isDigit(name[1]) && isDigit(name[2]) && !isDigit(name[3]))
		return (name[1] - '0') * 10 + (name[2] - '0');
	return 0;
}

std::string arthuritis::cleanName(std::string s)
{
	if (s.size() > 3 && (s[0] == 's' || s[0] == 'S') && isDigit(s[1]) && isDigit(s[2]) && !isDigit(s[3]))
		s.erase(0, 3);
	while (!s.empty() && (s[0] == '_' || s[0] == ' ' || s[0] == '-'))
		s.erase(0, 1);
	for (const char* prefix : { "mec_", "vie_", "her_", "MEC_", "VIE_", "Dct_", "Dom_" })
		if (s.starts_with(prefix))
			s.erase(0, strlen(prefix));
	// Missions: "N03_M12_Mod_S06_Arthur..." -> "Arthur..."
	auto code = [&](size_t at, char letter) { return at + 3 < s.size() && s[at] == letter && isDigit(s[at + 1]) && isDigit(s[at + 2]) && s[at + 3] == '_'; };
	if (code(0, 'N') && code(4, 'M') && s.compare(8, 4, "Mod_") == 0 && s.size() > 12)
		s.erase(0, code(12, 'S') ? 16 : 12);
	// Names from the code: "CKHkArSpawnableObstacle" -> "Spawnable obstacle"
	for (const char* prefix : { "CKHkAr", "CKHk", "CKGrpAr", "CKGrp" })
		if (s.starts_with(prefix) && s.size() > strlen(prefix) + 3) {
			std::string words;
			const std::string rest = s.substr(strlen(prefix));
			for (size_t i = 0; i < rest.size(); ++i) {
				const bool newWord = i > 0 && std::isupper((unsigned char)rest[i]) && std::islower((unsigned char)rest[i - 1]);
				if (newWord) words += ' ';
				words += newWord ? (char)std::tolower((unsigned char)rest[i]) : rest[i];
			}
			s = words;
			break;
		}
	for (size_t at; (at = s.find(" :: ")) != s.npos;)
		s.replace(at, 4, ", ");
	std::replace(s.begin(), s.end(), '_', ' ');
	std::string r;
	for (char c : s)
		if (c != ' ' || (!r.empty() && r.back() != ' '))
			r += c;
	while (!r.empty() && r.back() == ' ')
		r.pop_back();
	if (!r.empty())
		r[0] = (char)std::toupper((unsigned char)r[0]);
	return r;
}

std::string arthuritis::shortenName(const std::string& name, size_t maxChars)
{
	std::string s = name;
	if (length(s) <= maxChars)
		return s;
	static std::unordered_map<std::string, std::string> cache;	// the patterns are slow
	std::string& result = cache[std::to_string(maxChars) + name];
	if (!result.empty())
		return result;
	// From harmless to less harmless. Stops as soon as it fits
	static const std::vector<std::vector<std::pair<std::regex, const char*>>> steps = [] {
		auto re = [](const char* t) { return std::regex(t, std::regex::icase | std::regex::optimize); };
		return std::vector<std::vector<std::pair<std::regex, const char*>>>{
			{ { re("^(sector|secteur) ?\\d+ *- *"), "" }, { re("^\\(step ?\\w+\\) *"), "" }, { re(" +:"), ":" }, { re(" +is the current state"), " active" }, { re("\\bcinemati(c|que)\\b"), "scene" }, { re("\\bcine\\b"), "scene" } },
			{ { re("\\b(the|a|an|le|la|les|un|une|des|du|de) +"), "" }, { re("\\b[ld]'"), "" } },
			{ { re("\\bin front of\\b"), "before" }, { re("\\bis (activated|deactivated)"), "$1" }, { re("\\b(of|that|which|is|are) +"), "" }, { re(" +- +"), ", " } },
			{ { re("\\([^()]*\\)"), "" } },
		};
		}();
	for (auto& step : steps) {
		for (auto& [pattern, text] : step)
			s = std::regex_replace(s, pattern, text);
		s = tidy(s);
		if (length(s) <= maxChars && !s.empty())
			return result = s;
	}
	if (s.empty())
		s = name;
	// The end often tells similar names apart: "Fake shots during window A", "Plate 02"
	const size_t space = s.rfind(' ');
	if (space != s.npos && s.size() - space - 1 <= 4 && maxChars > 14) {
		const std::string last = s.substr(space);
		return result = cutText(s.substr(0, space), (int)(maxChars - length(last))) + last;
	}
	return result = cutText(s, (int)maxChars);
}

Names& arthuritis::names()
{
	static Names all;
	return all;
}

const std::string& Names::get(const CKObject* object, bool french) const
{
	static const std::string none;
	auto it = m_entries.find(object);
	return it == m_entries.end() ? none : french ? it->second.french : it->second.english;
}

const std::string& Names::original(const CKObject* object) const
{
	static const std::string none;
	auto it = m_entries.find(object);
	return it == m_entries.end() ? none : it->second.original;
}

const std::string& Names::full(const CKObject* object) const
{
	static const std::string none;
	auto it = m_entries.find(object);
	return it == m_entries.end() ? none : it->second.full;
}

bool Names::isOwn(const CKObject* object) const
{
	auto it = m_entries.find(object);
	return it != m_entries.end() && it->second.own;
}

void Names::setFile(const std::string& path)
{
	m_path = path;
	m_own.clear();
	m_favouriteKeys.clear();
	m_loaded = false;
	m_dirty = true;
}

void Names::load()
{
	if (m_loaded)
		return;
	m_loaded = true;
	if (m_path.empty())
		m_path = documentsFile();
	std::ifstream in(std::filesystem::u8path(m_path), std::ios::binary);
	for (std::string line; std::getline(in, line);) {
		if (!line.empty() && line.back() == '\r') line.pop_back();
		// The own name is behind the last tab
		if (size_t tab = line.rfind('\t'); tab != line.npos && tab + 1 < line.size() && line[0] != '#')
			m_own[line.substr(0, tab)] = line.substr(tab + 1);
	}
	std::ifstream favourites(favouritesFile(m_path), std::ios::binary);
	for (std::string line; std::getline(favourites, line);) {
		if (!line.empty() && line.back() == '\r') line.pop_back();
		if (!line.empty() && line[0] != '#')
			m_favouriteKeys.insert(line);
	}
}

void Names::save()
{
	std::string text = "# Own names from Arthuritis: level, type, original name, number among equals, own name\n";
	for (auto& [key, name] : std::map<std::string, std::string>(m_own.begin(), m_own.end()))
		text += key + '\t' + name + '\n';
	writeUserFile(std::filesystem::u8path(m_path), text);
}

void Names::saveFavourites()
{
	std::string text = "# Favourites from Arthuritis: level, type, original name, number among equals\n";
	for (auto& key : m_favouriteKeys)
		text += key + '\n';
	writeUserFile(favouritesFile(m_path), text);
}

bool Names::isFavourite(const CKObject* object) const
{
	return std::find(m_favourites.begin(), m_favourites.end(), object) != m_favourites.end();
}

void Names::setFavourite(CKObject* object, bool on)
{
	auto it = m_entries.find(object);
	if (it == m_entries.end() || on == isFavourite(object))
		return;
	load();
	if (on) {
		m_favouriteKeys.insert(it->second.key);
		m_favourites.push_back(object);
		sortFavourites();
	}
	else {
		m_favouriteKeys.erase(it->second.key);
		std::erase(m_favourites, object);
	}
	saveFavourites();
}

void Names::sortFavourites()
{
	std::sort(m_favourites.begin(), m_favourites.end(), [&](CKObject* a, CKObject* b) { return get(a, false) < get(b, false); });
}

void Names::setOwn(CKObject* object, const std::string& name)
{
	auto it = m_entries.find(object);
	if (it == m_entries.end())
		return;
	load();
	std::string text = withoutTabs(name);
	text.erase(0, std::min(text.find_first_not_of(' '), text.size()));
	while (!text.empty() && text.back() == ' ') text.pop_back();
	if (text.empty())
		m_own.erase(it->second.key);
	else
		m_own[it->second.key] = length(text) > MAX_CHARS ? cutText(text, MAX_CHARS) : text;
	save();
	m_dirty = true;
}

void Names::update(EditorInterface& ui)
{
	size_t signature = ui.levelNum;
	for (auto& category : ui.kenv.levelObjects.categories)
		for (auto& type : category.type)
			signature = signature * 31 + (size_t)type.objects.data() + type.objects.size() + (type.objects.empty() ? 0 : (size_t)type.objects.front() ^ (size_t)type.objects.back());
	if (signature == m_signature && !m_dirty)
		return;
	m_signature = signature;
	m_dirty = false;
	build(ui);
	++m_version;
}

static void simpleNames(const KEnvironment& kenv, CKObject* object, const std::string& original, const std::string& full, std::string& french, std::string& english)
{
	french = shortenName(cleanName(original), Names::MAX_CHARS);
	english = full.empty() ? french : shortEnglish(full, Names::MAX_CHARS);
	// "Grille" was translated with "grate", but most of them are gates. Only the ones for climbing are grids
	if (english.find("limb") == std::string::npos)
		for (auto [word, better] : { std::pair("Grate", "Gate"), std::pair("grate", "gate") })
			for (size_t p = 0; (p = english.find(word, p)) != std::string::npos; ++p)
				if ((p == 0 || !std::isalpha((unsigned char)english[p - 1])) && (p + 5 == english.size() || !std::isalpha((unsigned char)english[p + 5]) || english[p + 5] == 's'))
					english.replace(p, 5, better);
	if (french.empty() || english.empty()) {
		const char* typeName = EnglishNames::typeName(kenv, object);
		const std::string text = shortenName(object->isSubclassOf<CKTrigger>() ? "Trigger without name" : typeName ? typeName : object->getClassName(), Names::MAX_CHARS);
		if (french.empty()) french = text;
		if (english.empty()) english = text;
	}
}

std::string arthuritis::simpleName(const KEnvironment& kenv, CKObject* object, bool useFrench)
{
	const char* name = kenv.getObjectName(object);
	std::string french, english;
	simpleNames(kenv, object, strcmp(name, "?") ? EnglishNames::withoutPath(name) : "", EnglishNames::translate(kenv, name), french, english);
	return useFrench ? french : english;
}

void Names::build(EditorInterface& ui)
{
	auto& kenv = ui.kenv;
	load();
	m_entries.clear();
	m_favourites.clear();
	m_level = ui.levelNum;

	std::vector<std::pair<CKObject*, Entry*>> list;
	std::unordered_map<std::string, int> equalKeys;
	std::vector<CKObject*> all = kenv.globalObjects;	// missions and more
	for (int category : { 1, 2, 4, 7, 8, 9, 12, 13 })
		for (auto& type : kenv.levelObjects.categories[category].type)
			all.insert(all.end(), type.objects.begin(), type.objects.end());
	for (auto& sector : kenv.sectorObjects)	// grounds that rules switch on and off
		for (auto& type : sector.categories[12].type)
			all.insert(all.end(), type.objects.begin(), type.objects.end());
	for (CKObject* object : all) {
		// Parts of rules and scenes have no names of their own in the editor
		if (!object || object->isSubclassOf<CKComparedData>() || object->isSubclassOf<CKConditionNode>() || object->isSubclassOf<CKCinematicNode>())
			continue;
		Entry e;
		const char* name = kenv.getObjectName(object);
		e.original = strcmp(name, "?") ? EnglishNames::withoutPath(name) : "";
		e.full = EnglishNames::translate(kenv, name);
		e.key = fmt::format("{}\t{},{}\t{}", m_level, object->getClassCategory(), object->getClassID(), withoutTabs(name));
		e.key += "\t" + std::to_string(++equalKeys[e.key]);
		simpleNames(kenv, object, e.original, e.full, e.french, e.english);
		if (auto own = m_own.find(e.key); own != m_own.end()) {
			e.own = true;
			e.english = e.french = own->second;
		}
		if (m_favouriteKeys.contains(e.key))
			m_favourites.push_back(object);
		list.push_back({ object, &m_entries.emplace(object, std::move(e)).first->second });
	}

	// Tell equal names of one type apart: by the sector, or else by a number
	for (std::string Entry::* text : { &Entry::english, &Entry::french }) {
		using Key = std::tuple<int, std::string>;
		auto keyOf = [](CKObject* object, const std::string& name) {
			std::string lower = name;
			for (char& c : lower) c = (char)std::tolower((unsigned char)c);
			return Key(object->getClassFullID(), lower);
			};
		std::map<Key, std::map<int, int>> counts;	// name -> sector -> how many
		std::set<Key> used;
		for (auto& [object, e] : list) {
			++counts[keyOf(object, e->*text)][sectorOfName(e->original)];
			used.insert(keyOf(object, e->*text));
		}
		std::map<std::pair<Key, int>, int> next;
		for (auto& [object, e] : list) {
			const std::string name = e->*text;
			const Key key = keyOf(object, name);
			const auto& sectors = counts[key];
			const int sector = sectorOfName(e->original);
			const int here = sectors.at(sector);
			if (e->own || (sectors.size() == 1 && here == 1))
				continue;
			const std::string tag = sectors.size() == 1 ? "" : sector ? fmt::format(" (S{})", sector) : " (all)";
			int& number = next.try_emplace({ key, sector }, here == 1 ? 0 : 1).first->second;
			while (true) {
				const std::string suffix = (number ? " " + std::to_string(number) : "") + tag;
				number = std::max(number + 1, 2);
				const std::string tried = shortenName(name, MAX_CHARS - suffix.size()) + suffix;
				if (used.insert(keyOf(object, tried)).second) {
					e->*text = tried;
					break;
				}
			}
		}
	}
	sortFavourites();
}
