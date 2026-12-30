#pragma once

#include <functional>
#include <string>

struct CKObject;
struct KEnvironment;

namespace EditorUI
{
	struct EditorInterface;

	// Arthur: English texts for the French object names of the developers, and plain names for the object types.
	// Only for display, the names in the game files are not changed.
	namespace EnglishNames
	{
		// Translation of an object name, or an empty string if there is none
		const std::string& translate(const KEnvironment& kenv, const char* name);
		// Plain name of the object's type, or nullptr if unknown
		const char* typeName(const KEnvironment& kenv, CKObject* obj);
		// "English name [type]  French name" if available, else "class name"
		std::string label(const KEnvironment& kenv, CKObject* obj, bool withType = true);
		// Another program, such as Arthuritis, can give short names for objects. label() then uses them. An empty text means: none
		extern std::function<const std::string&(CKObject*)> shortNames;
		// Removes the folder path that some names end with, such as " (/S00_Domaine racine/...)"
		std::string withoutPath(const char* name);
		// Search text of an object: French and English name, type and class
		bool matches(const KEnvironment& kenv, CKObject* obj, const char* searchText);
	}
}
