#include "test.h"
#include "search.h"
#include <chrono>
using namespace arthuritis;
using V = std::vector<int>;

int main()
{
	std::vector<SearchItem> items = {
		{ "", "Gate plate", "Pressure plate", "s01_mec_Dalle_pression_Grille" },		// 0
		{ "", "Gate", "Door", "s01_mec_Porte" },										// 1
		{ "My gate", "Side door", "Door", "s02_mec_Porte" },							// 2
		{ "", "Sélénia's sword", "Item", "S09_epee_Sélénia" },							// 3
		{ "", "Investigate the hole", "Scene", "S03_trou" },							// 4
		{ "", "Far door", "Door", "S04_Porte_loin" },									// 5
		{ "", "Écran", "Scene", "S05_ECRAN" },											// 6
	};
	CHECK_EQ(search(items, "", 99), (V{ 0, 1, 2, 3, 4, 5, 6 }));
	CHECK_EQ(search(items, "   ", 3), (V{ 0, 1, 2 }));
	CHECK_EQ(search(items, "gate", 99), (V{ 2, 1, 0, 4 }));				// 100, 80 and shorter, 80, 40
	CHECK_EQ(search(items, "GATE", 2), (V{ 2, 1 }));
	CHECK_EQ(search(items, "gate", 0), V{});
	CHECK_EQ(search(items, "door", 99), (V{ 5, 2, 1 }));					// 80 shorter, 80, 50
	CHECK_EQ(search(items, "gate plate", 99), (V{ 0 }));
	CHECK_EQ(search(items, "  plate   gate ", 99), (V{ 0 }));
	CHECK_EQ(search(items, "porte", 99), (V{ 1, 5, 2 }));					// all 30, shortest name first
	CHECK_EQ(search(items, "selenia", 99), (V{ 3 }));
	CHECK_EQ(search(items, "SÉLÉNIA", 99), (V{ 3 }));
	CHECK_EQ(search(items, "ecran", 99), (V{ 6 }));
	CHECK_EQ(search(items, "éCRAN", 99), (V{ 6 }));
	CHECK_EQ(search(items, "s01", 99), (V{ 1, 0 }));
	CHECK_EQ(search(items, "door s04", 99), (V{ 5 }));
	CHECK_EQ(search(items, "nothing", 99), V{});
	CHECK_EQ(search(items, "gate nothing", 99), V{});
	CHECK_EQ(search({}, "gate", 99), V{});

	std::vector<SearchItem> many;
	for (int i = 0; i < 20000; ++i)
		many.push_back({ "", "Thing number " + std::to_string(i), "Breakable object", "S03_mec_Objet_cassable_" + std::to_string(i) });
	auto start = std::chrono::steady_clock::now();
	auto r = search(many, "breakable 1999", 50);
	auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
	CHECK_EQ(r.empty() ? -1 : r[0], 1999);
	CHECK_EQ(ms < 300, true);		// 20000 items in less than 0.3 seconds
	return finish();
}
