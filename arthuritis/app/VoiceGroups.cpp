#include "VoiceGroups.h"

#include "Names.h"
#include "Voices.h"

#include "GuiUtils.h"

#include <algorithm>
#include <cmath>
#include <cwctype>
#include <filesystem>
#include <fstream>

using namespace arthuritis;

namespace {
	std::filesystem::path groupsFile() { return names().folder() / "voice-groups.tsv"; }

	std::wstring lowerCase(const std::string& text)
	{
		std::wstring wide = GuiUtils::utf8ToWchar(text);
		while (!wide.empty() && wide.back() == 0) wide.pop_back();
		for (wchar_t& c : wide) c = towlower(c);
		return wide;
	}

	std::tuple<int, int, int> keyOf(const VoiceLine& line) { return { line.level, line.recording, line.part }; }
}

std::string VoiceGroups::tidy(const std::string& name)
{
	std::string result;
	for (char c : name) {
		if (c == 0) break;
		result += (unsigned char)c < 32 ? ' ' : c;
	}
	const size_t start = result.find_first_not_of(' ');
	return start == result.npos ? "" : result.substr(start, result.find_last_not_of(' ') - start + 1);
}

void VoiceGroups::load()
{
	m_groups.clear();
	m_lines.clear();
	std::ifstream in(groupsFile(), std::ios::binary);
	for (std::string line; std::getline(in, line);) {
		if (!line.empty() && line.back() == '\r') line.pop_back();
		std::vector<std::string> cells;
		for (size_t at = 0;;) {
			const size_t tab = line.find('\t', at);
			cells.push_back(line.substr(at, tab == line.npos ? tab : tab - at));
			if (tab == line.npos) break;
			at = tab + 1;
		}
		if (cells[0] == "group" && cells.size() == 2) add(cells[1]);
		if (cells[0] == "line" && cells.size() == 5)
			if (const int id = add(cells[4]); id != NONE) m_lines[{ atoi(cells[1].c_str()), atoi(cells[2].c_str()), atoi(cells[3].c_str()) }] = id;
	}
}

bool VoiceGroups::save() const
{
	std::string text = "# Groups of voice lines from Arthuritis. group: name. line: level, recording, part, group\n";
	for (auto& group : m_groups) text += "group\t" + group.name + '\n';
	for (auto& [key, id] : m_lines)
		text += "line\t" + std::to_string(std::get<0>(key)) + '\t' + std::to_string(std::get<1>(key)) + '\t' + std::to_string(std::get<2>(key)) + '\t' + name(id) + '\n';
	return writeUserFile(groupsFile(), text);
}

int VoiceGroups::of(const VoiceLine& line) const
{
	auto it = m_lines.find(keyOf(line));
	return it == m_lines.end() ? NONE : it->second;
}

const std::string& VoiceGroups::name(int id) const
{
	static const std::string none;
	auto it = std::find_if(m_groups.begin(), m_groups.end(), [&](auto& group) { return group.id == id; });
	return it == m_groups.end() ? none : it->name;
}

bool VoiceGroups::isEmpty(int id) const
{
	return std::none_of(m_lines.begin(), m_lines.end(), [&](auto& line) { return line.second == id; });
}

int VoiceGroups::add(const std::string& wanted)
{
	const std::string name = tidy(wanted);
	if (name.empty()) return NONE;
	const std::wstring lower = lowerCase(name);
	for (auto& group : m_groups)
		if (lowerCase(group.name) == lower) return group.id;
	const auto place = std::find_if(m_groups.begin(), m_groups.end(), [&](auto& group) { return lowerCase(group.name) > lower; });
	return m_groups.insert(place, { m_nextId++, name })->id;
}

void VoiceGroups::removeEmpty(int id)
{
	if (isEmpty(id)) std::erase_if(m_groups, [&](auto& group) { return group.id == id; });
}

void VoiceGroups::set(const VoiceLine& line, int id, const std::vector<VoiceLine>& lines)
{
	auto put = [&](const VoiceLine& one) {
		if (id == NONE) m_lines.erase(keyOf(one));
		else m_lines[keyOf(one)] = id;
	};
	put(line);
	// The same words can also be recorded twice, in another mood. Then the length is different
	for (auto& other : lines)
		if (other.speaker == line.speaker && std::abs(other.length - line.length) < 0.002f && other.text == line.text) put(other);
}
