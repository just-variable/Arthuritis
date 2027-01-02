#pragma once

#include <filesystem>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

struct CKObject;
struct KEnvironment;
namespace EditorUI { struct EditorInterface; }

namespace arthuritis {
	// Short, simple names for everything in a level: no codes, no folders, one language, at most MAX_CHARS characters.
	// Two things of the same type never have the same name. Only for display, the game files are not changed.
	struct Names {
		static const int MAX_CHARS = 30;

		bool useFrench = false;

		// Makes the names again if the level changed. Fast if nothing happened
		void update(EditorUI::EditorInterface& ui);
		const std::string& of(const CKObject* object) const { return get(object, useFrench); }
		const std::string& get(const CKObject* object, bool french) const;	// empty if the object has none
		const std::string& original(const CKObject* object) const;	// as in the game, but without the folder
		const std::string& full(const CKObject* object) const;		// the whole English text, or empty

		// Names given by the user. They are kept in a file of their own, for all levels
		bool isOwn(const CKObject* object) const;
		void setOwn(CKObject* object, const std::string& name);	// empty: back to the normal name
		// Favourites are kept in a file next to the own names
		bool isFavourite(const CKObject* object) const;
		void setFavourite(CKObject* object, bool on);
		const std::vector<CKObject*>& favourites() const { return m_favourites; }	// of this level, sorted by name
		void setFile(const std::string& path);	// default: Documents/Arthuritis/own-names.tsv
		const std::string& file() const { return m_path; }
		std::filesystem::path folder();			// where the files of the user are
		int version() const { return m_version; }	// changes when any name changed

	private:
		struct Entry { std::string english, french, original, full, key; bool own = false; };
		std::unordered_map<const CKObject*, Entry> m_entries;
		std::unordered_map<std::string, std::string> m_own;	// level, type and original name -> own name
		std::string m_path;
		std::set<std::string> m_favouriteKeys;
		std::vector<CKObject*> m_favourites;
		bool m_loaded = false, m_dirty = true;
		size_t m_signature = 0;
		int m_version = 0, m_level = -1;

		void build(EditorUI::EditorInterface& ui);
		void load();
		void save();
		void saveFavourites();
		void sortFavourites();
	};
	Names& names();
	bool writeUserFile(const std::filesystem::path& path, const std::string& text);	// the old one stays if something goes wrong
	std::string simpleName(const KEnvironment& kenv, CKObject* object, bool french);	// the same without own names and numbers, also for other levels

	// Removes codes and folders, so that only the words stay: "S03_mec_Porte_01" -> "Porte 01"
	std::string cleanName(std::string name);
	int sectorOfName(const std::string& name);	// "S03_..." -> 3, or 0
	// Shorter without losing the number at the end. Leaves out unimportant words first
	std::string shortenName(const std::string& name, size_t maxChars);
}
