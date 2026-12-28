#include "test.h"
#include "text_cut.h"
using arthuritis::cutText;

int main()
{
	CHECK_EQ(cutText("Gate plate", 30), "Gate plate");
	CHECK_EQ(cutText("Gate plate", 10), "Gate plate");
	CHECK_EQ(cutText("", 10), "");
	CHECK_EQ(cutText("Gate plate near the bridge", 16), "Gate plate...");
	CHECK_EQ(cutText("Gate plate near the bridge", 17), "Gate plate...");
	CHECK_EQ(cutText("Gate plate near the bridge", 18), "Gate plate near...");
	CHECK_EQ(cutText("Gate plate near the bridge", 13), "Gate plate...");
	CHECK_EQ(cutText("Gate plate near the bridge", 12), "Gate...");
	CHECK_EQ(cutText("Unbelievable gate", 8), "Unbel...");
	CHECK_EQ(cutText("Unbelievable", 11), "Unbeliev...");
	CHECK_EQ(cutText("Gate - plate of the bridge", 9), "Gate...");
	CHECK_EQ(cutText("Gate, plate, bridge", 14), "Gate...");
	CHECK_EQ(cutText("Gate, plate, bridge", 15), "Gate, plate...");
	CHECK_EQ(cutText("ab_-_cdefghij", 8), "ab...");
	CHECK_EQ(cutText("Séléniaé", 8), "Séléniaé");
	CHECK_EQ(cutText("Séléniaés", 8), "Sélén...");
	CHECK_EQ(cutText("éééééééééé", 5), "éé...");
	CHECK_EQ(cutText("éééé", 3), "ééé");
	CHECK_EQ(cutText("Gate", 3), "Gat");
	CHECK_EQ(cutText("Gate", 0), "");
	CHECK_EQ(cutText("Gate", -2), "");
	CHECK_EQ(cutText("Gate plate", 4), "G...");
	return finish();
}
