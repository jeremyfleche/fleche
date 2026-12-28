#include "tt.h"
#include <algorithm>
#include <iterator>

static constexpr uint64_t TT_SIZE = 1 << 20;
static TTEntry table[TT_SIZE];

const TTEntry* tt_probe(uint64_t key) {
	const TTEntry& entry = table[key & (TT_SIZE - 1)];
	return entry.key == key ? &entry : nullptr;
}

void tt_store(uint64_t key, int16_t score, uint8_t depth, Bound bound, Move move) {
	TTEntry& entry = table[key & (TT_SIZE - 1)];
	if (!(move == Move()) || entry.key != key)
		entry.move = move;

	entry.key = key;
	entry.score = score;
	entry.depth = depth;
	entry.bound = bound;
}

void tt_clear() { std::fill(std::begin(table), std::end(table), TTEntry{}); }