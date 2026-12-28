#pragma once
#include <string>

namespace arthuritis {
	// Shortens a text so that it has at most maxChars characters.
	// - A character is one UTF-8 character: the two bytes of "é" count as 1 and are never separated.
	// - A text that fits is returned unchanged.
	// - Otherwise the end is replaced by "..." (3 characters, they count too).
	// - Cut between two words if possible: keep as many whole words as fit, words are separated by one space.
	// - If not even the first word fits, cut inside that word.
	// - Directly before "..." there is never a space, comma, minus or underscore: remove them.
	// - If maxChars is less than 4, return the first maxChars characters without "...". 0 or less gives "".
	std::string cutText(const std::string& text, int maxChars);
}
