#include "test.h"
#include "unique_names.h"
#include <chrono>
#include <set>
using namespace arthuritis;
using V = std::vector<std::string>;

int main()
{
	CHECK_EQ(makeUnique({}), V{});
	CHECK_EQ(makeUnique({ { "Gate", 1 }, { "Plate", 1 } }), (V{ "Gate", "Plate" }));
	CHECK_EQ(makeUnique({ { "Gate", 1 }, { "Plate", 1 }, { "Gate", 1 } }), (V{ "Gate 1", "Plate", "Gate 2" }));
	CHECK_EQ(makeUnique({ { "Gate", 1 }, { "Gate", 3 }, { "Gate", 0 } }), (V{ "Gate (S1)", "Gate (S3)", "Gate (common)" }));
	CHECK_EQ(makeUnique({ { "Gate", 3 }, { "Gate", 1 }, { "Gate", 3 } }), (V{ "Gate 1 (S3)", "Gate (S1)", "Gate 2 (S3)" }));
	CHECK_EQ(makeUnique({ { "Gate", 1 }, { "Gate 1", 1 }, { "Gate", 1 } }), (V{ "Gate 2", "Gate 1", "Gate 3" }));
	CHECK_EQ(makeUnique({ { "Gate", 1 }, { "Gate", 1 }, { "Gate 1", 5 }, { "Gate 3", 5 } }), (V{ "Gate 2", "Gate 4", "Gate 1", "Gate 3" }));
	CHECK_EQ(makeUnique({ { "Gate", 3 }, { "Gate", 1 }, { "Gate (S3)", 1 } }), (V{ "Gate 2 (S3)", "Gate (S1)", "Gate (S3)" }));
	CHECK_EQ(makeUnique({ { "", 1 }, { "", 1 } }), (V{ " 1", " 2" }));

	std::vector<NamedThing> many;
	for (int i = 0; i < 20000; ++i)
		many.push_back({ "Thing " + std::to_string(i % 700), i % 13 });
	auto start = std::chrono::steady_clock::now();
	V r = makeUnique(many);
	auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
	CHECK_EQ(r.size(), many.size());
	CHECK_EQ(std::set<std::string>(r.begin(), r.end()).size(), many.size());
	CHECK_EQ(ms < 1000, true);		// 20000 names in less than a second
	return finish();
}
