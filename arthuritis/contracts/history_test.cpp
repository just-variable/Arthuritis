#include "test.h"
#include "history.h"
using arthuritis::History;
using V = std::vector<uint32_t>;

int main()
{
	History h;
	CHECK_EQ(h.current(), 0u); CHECK_EQ(h.canGoBack(), false); CHECK_EQ(h.canGoForward(), false);
	CHECK_EQ(h.back(), 0u); CHECK_EQ(h.forward(), 0u); CHECK_EQ(h.recent(5), V{});
	h.visit(0); CHECK_EQ(h.current(), 0u);
	h.visit(1); h.visit(2); h.visit(2); h.visit(3);
	CHECK_EQ(h.current(), 3u); CHECK_EQ(h.canGoBack(), true); CHECK_EQ(h.canGoForward(), false);
	CHECK_EQ(h.back(), 2u); CHECK_EQ(h.back(), 1u); CHECK_EQ(h.canGoBack(), false); CHECK_EQ(h.back(), 1u);
	CHECK_EQ(h.canGoForward(), true); CHECK_EQ(h.forward(), 2u);
	CHECK_EQ(h.recent(5), (V{ 3, 2, 1 })); CHECK_EQ(h.recent(2), (V{ 3, 2 })); CHECK_EQ(h.recent(0), V{}); CHECK_EQ(h.recent(-1), V{});
	h.visit(2); CHECK_EQ(h.canGoForward(), true);				// already the current one: nothing is dropped
	h.visit(4); CHECK_EQ(h.canGoForward(), false); CHECK_EQ(h.forward(), 4u);
	CHECK_EQ(h.back(), 2u); CHECK_EQ(h.back(), 1u); h.forward(); h.forward();
	h.visit(1); CHECK_EQ(h.recent(9), (V{ 1, 4, 3, 2 }));

	History f;													// 1 2 1 3, current 3
	f.visit(1); f.visit(2); f.visit(1); f.visit(3);
	f.forget(2);												// 1 3
	CHECK_EQ(f.current(), 3u); CHECK_EQ(f.back(), 1u); CHECK_EQ(f.canGoBack(), false); CHECK_EQ(f.recent(9), (V{ 3, 1 }));
	f.forget(1); CHECK_EQ(f.current(), 3u); CHECK_EQ(f.canGoBack(), false); CHECK_EQ(f.canGoForward(), false);
	f.forget(99); CHECK_EQ(f.current(), 3u);
	f.forget(3); CHECK_EQ(f.current(), 0u); CHECK_EQ(f.canGoBack(), false); CHECK_EQ(f.canGoForward(), false); CHECK_EQ(f.recent(9), V{});
	f.visit(5); CHECK_EQ(f.current(), 5u);

	History g;													// current in the middle: 1 2 [3] 2 4
	for (uint32_t i : { 1, 2, 3, 2, 4 }) g.visit(i);
	g.back(); g.back(); CHECK_EQ(g.current(), 3u);
	g.forget(3);												// 1 [2] 4
	CHECK_EQ(g.current(), 2u); CHECK_EQ(g.forward(), 4u); CHECK_EQ(g.canGoForward(), false); g.back(); CHECK_EQ(g.back(), 1u); CHECK_EQ(g.canGoBack(), false);

	History s;													// the first one is current and is deleted: [7] 8 9
	s.visit(7); s.visit(8); s.visit(9); s.back(); s.back(); s.forget(7);
	CHECK_EQ(s.current(), 8u); CHECK_EQ(s.canGoBack(), false); CHECK_EQ(s.forward(), 9u);

	History b;
	for (uint32_t i = 1; i <= 250; ++i) b.visit(i);
	CHECK_EQ(b.current(), 250u);
	int steps = 0;
	while (b.canGoBack() && steps < 1000) { b.back(); ++steps; }
	CHECK_EQ(steps, 199); CHECK_EQ(b.current(), 51u); CHECK_EQ(b.recent(3), (V{ 250, 249, 248 }));
	return finish();
}
