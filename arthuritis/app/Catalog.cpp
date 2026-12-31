#include "Catalog.h"
#include "File.h"

#include <cstdlib>
#include <set>
#include <sstream>

using namespace arthuritis;

static std::vector<std::string> split(const std::string& text, char at)
{
	std::vector<std::string> parts;
	std::istringstream stream(text);
	for (std::string part; std::getline(stream, part, at);) parts.push_back(part);
	return parts;
}

static const uint32_t BRIDGE = 2 | 45 << 6, CHARACTER = 2 | 208 << 6;	// their first number makes a difference

std::string arthuritis::lookKey(const std::string& look)
{
	const auto parts = split(look, '|');
	if (parts.empty()) return "";
	std::set<std::string> models;
	for (size_t i = 1; i < parts.size(); ++i)
		if (parts[i].find(" - Tex") != std::string::npos || parts[i].find(".kif") != std::string::npos) models.insert(parts[i]);
	if (models.empty()) return look;
	const uint32_t type = strtoul(parts[0].c_str(), nullptr, 10);
	std::string key = parts[0] + "#" + (type == BRIDGE || type == CHARACTER ? parts[1] : "0");
	for (auto& model : models) key += "|" + model;
	return key;
}

const std::vector<Look>& arthuritis::allLooks()
{
	static std::vector<Look> looks;
	if (!looks.empty()) return looks;
	auto [ptr, size] = GetResourceContent("Looks_Arthur.tsv");
	std::istringstream file(std::string((const char*)ptr, size));
	for (std::string line; std::getline(file, line);) {
		if (!line.empty() && line.back() == '\r') line.pop_back();
		if (line.empty() || line[0] == '#') continue;
		const auto cells = split(line, '\t');
		unsigned category, type;
		if (cells.size() < 6 || sscanf_s(cells[0].c_str(), "%u,%u", &category, &type) != 2) continue;
		Look look;
		look.type = category | type << 6;
		look.key = std::to_string(look.type) + "#" + cells[1] + "|" + cells[5];
		for (auto& level : split(cells[2], ',')) look.levels.push_back(atoi(level.c_str()));
		look.english = cells[3];
		look.french = cells[4];
		looks.push_back(std::move(look));
	}
	return looks;
}
