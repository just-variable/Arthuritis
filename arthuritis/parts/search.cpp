#include "../contracts/search.h"

#include <algorithm>
#include <cstdint>

namespace arthuritis {

namespace {
	// Small letters without accents. Letters of other alphabets stay as they are
	std::string simplify(const std::string& text)
	{
		std::string result;
		result.reserve(text.size());
		for (size_t i = 0; i < text.size(); ++i) {
			const uint8_t c = (uint8_t)text[i];
			if (c >= 'A' && c <= 'Z') {
				result += (char)(c + 32);
				continue;
			}
			if (c == 0xC3 && i + 1 < text.size()) {
				// U+00C0 to U+00FF. Big letters are 32 below the small ones
				uint8_t d = (uint8_t)text[i + 1];
				if (d >= 0x80 && d <= 0x9E && d != 0x97) d += 0x20;
				const char* plain = nullptr;
				switch (d) {
				case 0xA0: case 0xA2: case 0xA4: plain = "a"; break;
				case 0xA7: plain = "c"; break;
				case 0xA8: case 0xA9: case 0xAA: case 0xAB: plain = "e"; break;
				case 0xAE: case 0xAF: plain = "i"; break;
				case 0xB4: case 0xB6: plain = "o"; break;
				case 0xB9: case 0xBB: case 0xBC: plain = "u"; break;
				}
				if (plain) result += plain;
				else { result += (char)c; result += (char)d; }
				++i;
				continue;
			}
			result += (char)c;
		}
		return result;
	}

	bool isWordChar(char c)
	{
		return c >= 'a' && c <= 'z' || c >= '0' && c <= '9' || (uint8_t)c >= 0x80;
	}

	int points(const std::string& text, const std::string& word, int atStart, int inside)
	{
		int best = 0;
		for (size_t p = text.find(word); p != text.npos; p = text.find(word, p + 1)) {
			if (p == 0 || !isWordChar(text[p - 1]))
				return atStart;
			best = inside;
		}
		return best;
	}
}

std::vector<int> search(const std::vector<SearchItem>& items, const std::string& query, int maxResults)
{
	std::vector<std::string> words;
	std::string word;
	for (char c : simplify(query) + " ") {
		if (c != ' ') word += c;
		else if (!word.empty()) words.push_back(std::move(word)), word.clear();
	}
	std::vector<int> results;
	std::vector<int> scores(items.size(), 0);
	for (int i = 0; i < (int)items.size(); ++i) {
		if (!words.empty()) {
			const SearchItem& item = items[i];
			const std::string own = simplify(item.ownName), name = simplify(item.shortName), type = simplify(item.typeName), original = simplify(item.originalName);
			for (auto& w : words) {
				const int p = std::max({ points(own, w, 100, 60), points(name, w, 80, 40), points(type, w, 50, 20), points(original, w, 30, 10) });
				if (p == 0) {
					scores[i] = 0;
					break;
				}
				scores[i] += p;
			}
			if (scores[i] == 0)
				continue;
		}
		results.push_back(i);
	}
	if (!words.empty())
		std::stable_sort(results.begin(), results.end(), [&](int a, int b) {
			if (scores[a] != scores[b]) return scores[a] > scores[b];
			return items[a].shortName.size() < items[b].shortName.size();
		});
	if ((int)results.size() > maxResults)
		results.resize(std::max(maxResults, 0));
	return results;
}

}
