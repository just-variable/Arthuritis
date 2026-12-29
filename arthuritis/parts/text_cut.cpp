#include "../contracts/text_cut.h"
#include <string>
#include <vector>
#include <algorithm>

namespace arthuritis {

namespace {

// Count UTF-8 characters (not bytes) in a string
int countUtf8Chars(const std::string& s) {
    int count = 0;
    for (unsigned char c : s) {
        // If byte starts with 0b10, it's a continuation byte, not a new character
        if ((c & 0xC0) != 0x80) {
            count++;
        }
    }
    return count;
}

// Get substring that contains at most maxChars UTF-8 characters
std::string utf8Substring(const std::string& s, int maxChars) {
    int count = 0;
    int pos = 0;
    for (int i = 0; i < (int)s.size(); i++) {
        unsigned char c = (unsigned char)s[i];
        if ((c & 0xC0) != 0x80) {
            if (count >= maxChars) {
                break;
            }
            count++;
        }
        pos = i + 1;
    }
    return s.substr(0, pos);
}

// Remove trailing punctuation (space, comma, minus, underscore)
std::string trimTrailingPunctuation(const std::string& s) {
    int end = (int)s.size() - 1;
    while (end >= 0) {
        char c = s[end];
        if (c == ' ' || c == ',' || c == '-' || c == '_') {
            end--;
        } else {
            break;
        }
    }
    return s.substr(0, end + 1);
}

} // anonymous namespace

std::string cutText(const std::string& text, int maxChars) {
    // If maxChars is 0 or less, return empty string
    if (maxChars <= 0) {
        return "";
    }
    
    // If maxChars < 4, return first maxChars characters without "..."
    if (maxChars < 4) {
        return utf8Substring(text, maxChars);
    }
    
    // If text fits, return unchanged
    if (countUtf8Chars(text) <= maxChars) {
        return text;
    }
    
    // We need space for "..." (3 chars)
    int maxWordsChars = maxChars - 3;
    
    // Try to cut at word boundaries
    // Build the text word by word
    std::string result = "";
    std::string currentWord = "";
    
    for (size_t i = 0; i < text.size(); i++) {
        char c = text[i];
        if (c == ' ') {
            // Try adding the word and space
            std::string candidate = result + currentWord + " ";
            if (countUtf8Chars(candidate) <= maxWordsChars) {
                result = candidate;
                currentWord = "";
            } else {
                break;
            }
        } else {
            currentWord += c;
        }
    }
    
    // If we have a remaining word, try to add it
    if (!currentWord.empty()) {
        std::string candidate = result + currentWord;
        if (countUtf8Chars(candidate) <= maxWordsChars) {
            result = candidate;
            currentWord = "";
        }
    }
    
    // If result is empty but we have a long word, cut inside the word
    if (result.empty() && !currentWord.empty()) {
        result = utf8Substring(currentWord, maxWordsChars);
    }
    
    // Remove trailing punctuation
    result = trimTrailingPunctuation(result);
    
    // Append "..." if text was truncated
    if (countUtf8Chars(result) < (int)text.size() && countUtf8Chars(result) > 0) {
        // Remove trailing punctuation again after potential word cut
        result = trimTrailingPunctuation(result);
        return result + "...";
    }
    
    // If result is empty, cut at character level
    if (result.empty()) {
        result = utf8Substring(text, maxChars);
    }
    
    return result;
}

} // namespace arthuritis
