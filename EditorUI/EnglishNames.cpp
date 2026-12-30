#include "EnglishNames.h"

#include "KEnvironment.h"
#include "KObject.h"
#include "File.h"

#include <algorithm>
#include <cctype>
#include <map>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace
{
	// Splits a tab-separated resource file into rows
	std::vector<std::vector<std::string>> readTsv(const char* resName)
	{
		std::vector<std::vector<std::string>> rows;
		auto [ptr, size] = GetResourceContent(resName);
		if (!ptr)
			return rows;
		std::string_view text((const char*)ptr, size);
		while (!text.empty()) {
			size_t end = text.find('\n');
			std::string_view line = text.substr(0, end);
			text = (end == text.npos) ? std::string_view() : text.substr(end + 1);
			if (!line.empty() && line.back() == '\r')
				line.remove_suffix(1);
			auto& row = rows.emplace_back();
			while (true) {
				size_t tab = line.find('\t');
				row.emplace_back(line.substr(0, tab));
				if (tab == line.npos)
					break;
				line.remove_prefix(tab + 1);
			}
		}
		return rows;
	}

	const std::unordered_map<std::string, std::string>& names()
	{
		static const auto map = [] {
			std::unordered_map<std::string, std::string> m;
			for (auto& row : readTsv("Names_Arthur.tsv"))
				if (row.size() >= 2)
					m.emplace(row[0], row[1]);
			return m;
			}();
		return map;
	}

	const std::map<std::pair<int, int>, std::string>& types()
	{
		static const auto map = [] {
			std::map<std::pair<int, int>, std::string> m;
			for (auto& row : readTsv("Types_Arthur.tsv"))
				if (row.size() >= 3)
					m.emplace(std::make_pair(atoi(row[0].c_str()), atoi(row[1].c_str())), row[2]);
			return m;
			}();
		return map;
	}

	// English word -> French words that the developers used for it
	const std::multimap<std::string, std::string>& words()
	{
		static const auto map = [] {
			std::multimap<std::string, std::string> m;
			for (auto& row : readTsv("Words_Arthur.tsv"))
				if (row.size() >= 2)
					m.emplace(row[1], row[0]);
			return m;
			}();
		return map;
	}

	bool isDigit(char c) { return c >= '0' && c <= '9'; }

	std::string_view trim(std::string_view s)
	{
		while (!s.empty() && s.front() == ' ') s.remove_prefix(1);
		while (!s.empty() && s.back() == ' ') s.remove_suffix(1);
		return s;
	}

	// Removes and returns a prefix such as "s02_", "mec_" or "Dct_"
	std::string_view takePrefix(std::string_view& s, std::initializer_list<std::string_view> prefixes)
	{
		for (std::string_view p : prefixes) {
			if (s.starts_with(p)) {
				s.remove_prefix(p.size());
				return p;
			}
		}
		return {};
	}

	// Same steps as in arthur-research/tools/translate_names.py: base(), split() and parts()
	std::string translateUncached(std::string_view name)
	{
		name = trim(name.substr(0, name.find(" (/")));
		std::string counter;
		while (true) { // counter at the end, such as _012
			size_t us = name.find_last_not_of("0123456789");
			if (us == name.npos || us + 1 == name.size() || name[us] != '_')
				break;
			counter.insert(0, name.substr(us));
			name = name.substr(0, us);
		}
		name = trim(name);
		if (name.size() > 1 && (name[0] == 's' || name[0] == 'S') && isDigit(name[1])) {
			size_t us = name.find_first_not_of("0123456789", 1);
			if (us != name.npos && name[us] == '_')
				name.remove_prefix(us + 1);
		}
		takePrefix(name, { "mec_", "vie_", "her_", "MEC_", "VIE_" });

		std::string result;
		bool found = false;
		while (true) {
			size_t sep = name.find(" :: ");
			std::string_view part = trim(name.substr(0, sep));
			takePrefix(part, { "Dct_", "Dom_" });
			auto it = names().find(std::string(part));
			if (it != names().end()) {
				found = true;
				result += it->second;
			}
			else
				result += part;
			if (sep == name.npos)
				break;
			result += " :: ";
			name.remove_prefix(sep + 4);
		}
		return found ? result + counter : std::string();
	}

	bool containsNoCase(std::string_view text, std::string_view search)
	{
		auto lower = [](char c) { return (char)std::tolower((unsigned char)c); };
		return std::search(text.begin(), text.end(), search.begin(), search.end(),
			[&](char a, char b) { return lower(a) == lower(b); }) != text.end();
	}

	bool isArthur(const KEnvironment& kenv) { return kenv.version == KEnvironment::KVERSION_ARTHUR; }
}

const std::string& EditorUI::EnglishNames::translate(const KEnvironment& kenv, const char* name)
{
	static const std::string none;
	static std::unordered_map<std::string, std::string> cache;
	if (!isArthur(kenv) || !name)
		return none;
	auto [it, isNew] = cache.try_emplace(name);
	if (isNew)
		it->second = translateUncached(it->first);
	return it->second;
}

const char* EditorUI::EnglishNames::typeName(const KEnvironment& kenv, CKObject* obj)
{
	if (!isArthur(kenv) || !obj)
		return nullptr;
	auto it = types().find({ obj->getClassCategory(), obj->getClassID() });
	return it != types().end() ? it->second.c_str() : nullptr;
}

std::function<const std::string&(CKObject*)> EditorUI::EnglishNames::shortNames;

std::string EditorUI::EnglishNames::label(const KEnvironment& kenv, CKObject* obj, bool withType)
{
	if (shortNames)
		if (const std::string& name = shortNames(obj); !name.empty()) {
			const char* type = withType ? typeName(kenv, obj) : nullptr;
			return type ? name + "  [" + type + "]" : name;
		}
	const char* name = kenv.getObjectName(obj);
	const char* type = typeName(kenv, obj);
	const std::string& english = translate(kenv, name);
	std::string text;
	if (!english.empty())
		text = english + "  ";
	if (withType)
		text += type ? "[" + std::string(type) + "]  " : std::string(obj->getClassName()) + "  ";
	return text + withoutPath(name);
}

std::string EditorUI::EnglishNames::withoutPath(const char* name)
{
	std::string_view s = name;
	for (std::string_view path : { " (/", " (Structure de jeu/" })
		s = s.substr(0, s.find(path));
	return std::string(s);
}

bool EditorUI::EnglishNames::matches(const KEnvironment& kenv, CKObject* obj, const char* searchText)
{
	// Every word must be found somewhere
	const char* name = kenv.getObjectName(obj);
	const char* type = typeName(kenv, obj);
	std::string text = translate(kenv, name) + " " + withoutPath(name) + " " + (type ? type : "") + " " + obj->getClassName();
	if (shortNames)
		text += " " + shortNames(obj);
	std::string_view search = searchText;
	while (!(search = trim(search)).empty()) {
		std::string_view word = search.substr(0, search.find(' '));
		bool found = containsNoCase(text, word);
		if (!found && isArthur(kenv)) {
			// "door" also finds names with "porte" that have no translation
			std::string english(word);
			for (char& c : english)
				c = (char)std::tolower((unsigned char)c);
			auto [first, last] = words().equal_range(english);
			found = std::any_of(first, last, [&](auto& pair) { return containsNoCase(text, pair.second); });
		}
		if (!found)
			return false;
		search.remove_prefix(word.size());
	}
	return true;
}
