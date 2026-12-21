#include "../src/RefreshQueue.h"
#include <cassert>
#include <cstdio>

int main() {
	using namespace std::chrono;
	WRF::Mechanics::RefreshQueue queue;
	const auto now = steady_clock::now();
	assert(!queue.Consume(now));
	queue.AfterLoad(now);
	queue.AfterDraw(now);
	queue.AfterDraw(now + 100ms);
	assert(!queue.Consume(now + 149ms));
	assert(queue.Consume(now + 150ms));
	assert(!queue.Consume(now + 250ms));
	queue.Request();
	queue.Request();
	assert(queue.Consume(now + 251ms));
	assert(!queue.Consume(now + 251ms));
	assert(!queue.Consume(now + 1499ms));
	assert(queue.Consume(now + 1500ms));
	queue.AfterDraw(now + 1600ms);
	queue.Request();
	queue.AfterLoad(now + 1650ms);
	assert(!queue.Consume(now + 1750ms));
	queue.AfterDraw(now + 3000ms);
	queue.Request();
	assert(queue.Consume(now + 3150ms));
	assert(!queue.Consume(now + 3151ms));
	puts("WRF refresh schedule PASS");
}
