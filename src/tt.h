#pragma once

#include "move.h"
#include <cstdint>

enum Bound : uint8_t { BOUND_NONE, BOUND_UPPER, BOUND_LOWER, BOUND_EXACT };

struct TTEntry {
	uint64_t key = 0;
	int16_t score = 0;
	uint8_t depth = 0;
	Bound bound = BOUND_NONE;
	Move move;
};

const TTEntry* tt_probe(uint64_t key);
void tt_store(uint64_t key, int16_t score, uint8_t depth, Bound bound, Move move);
void tt_clear();