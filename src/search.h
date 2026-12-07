#pragma once

#include "move.h"
#include "position.h"

struct SearchLimits {
	int time[2] = {0, 0}; // wtime, btime  (indexed by Color)
	int inc[2] = {0, 0};  // winc, binc
	int movestogo = 0;
	int movetime = 0;
	int depth = 0; // 0 = no limit
};

inline constexpr std::array<int, 6> PIECE_VALUE = {100, 320, 330, 500, 900, 0};

Move search(Position& pos, const SearchLimits& limits);
int evaluate(const Position& pos);