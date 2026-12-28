// Simple versions of parts that Qwen has not finished yet. Each one switches itself off as soon as the real part is in arthuritis/parts.
// Delete this file when all of them are there.

#include "../contracts/search.h"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace arthuritis {

#if !__has_include("../parts/search.cpp")
std::vector<int> search(const std::vector<SearchItem>& items, const std::string& query, int maxResults)
{
	auto lower = [](std::string s) {
		for (char& c : s)
			c = (char)std::tolower((unsigned char)c);
		return s;
	};
	std::vector<std::string> words;
	std::istringstream stream(lower(query));
	for (std::string word; stream >> word;)
		words.push_back(word);
	std::vector<int> results;
	for (int i = 0; i < (int)items.size() && (int)results.size() < maxResults; ++i) {
		const std::string text = lower(items[i].ownName + "\n" + items[i].shortName + "\n" + items[i].typeName + "\n" + items[i].originalName);
		if (std::all_of(words.begin(), words.end(), [&](auto& word) { return text.find(word) != text.npos; }))
			results.push_back(i);
	}
	return results;
}
#endif

}
