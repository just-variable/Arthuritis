#pragma once
#include <string>
#include <vector>

namespace arthuritis {
	struct SearchItem {
		std::string ownName;		// given by the user, often empty
		std::string shortName;		// short English name
		std::string typeName;		// such as "Pressure plate"
		std::string originalName;	// French name from the game files
	};

	// Returns the indices of the items that match, best first, at most maxResults.
	// - The query is split into words at spaces. An empty query (or only spaces) returns all items in their order.
	// - Big and small letters are the same, and accents do not matter: "selenia" finds "Sélénia".
	//   Handle the UTF-8 letters à â ä ç é è ê ë î ï ô ö ù û ü and their big versions.
	// - An item matches if every word of the query is found in at least one of its four texts.
	// - Points of one word = the best of these:
	//       at the start of     inside a word
	//       a word of the text  of the text
	//   ownName        100           60
	//   shortName       80           40
	//   typeName        50           20
	//   originalName    30           10
	//   A word of a text starts at the beginning or after a character that is not a letter or digit ("_", " ", "(", ...).
	// - Points of an item = sum over all words of the query. More points come first.
	//   Equal points: the shorter shortName (in bytes) first, then the order of the items.
	std::vector<int> search(const std::vector<SearchItem>& items, const std::string& query, int maxResults);
}
