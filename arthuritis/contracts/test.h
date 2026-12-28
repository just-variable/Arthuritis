#pragma once
// Small helper for the tests. A test calls CHECK_EQ(what it got, what it expected).
#include <iostream>
#include <string>
#include <vector>

inline int g_checks = 0, g_failed = 0;

inline std::string show(const std::string& s) { return "\"" + s + "\""; }
inline std::string show(const char* s) { return show(std::string(s)); }
inline std::string show(bool b) { return b ? "true" : "false"; }
template <class T> std::string show(const T& v) { return std::to_string(v); }
template <class T> std::string show(const std::vector<T>& v)
{
	std::string r = "{";
	for (size_t i = 0; i < v.size() && i < 12; ++i)
		r += (i ? ", " : "") + show(T(v[i]));
	return r + (v.size() > 12 ? ", ...}" : "}");
}

template <class A, class B> void checkEq(const A& got, const B& want, const char* call, int line)
{
	++g_checks;
	if (got == want)
		return;
	if (++g_failed <= 5)
		std::cout << "FAILED (test line " << line << "): " << call << "\n   got:      " << show(got) << "\n   expected: " << show(want) << "\n";
}
#define CHECK_EQ(got, want) checkEq((got), (want), #got, __LINE__)

inline int finish()
{
	if (g_failed)
		std::cout << g_failed << " of " << g_checks << " checks failed.\n";
	else
		std::cout << "ALL " << g_checks << " CHECKS OK\n";
	return g_failed ? 1 : 0;
}
