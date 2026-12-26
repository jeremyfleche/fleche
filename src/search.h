#pragma once

#include "move.h"
#include "position.h"

struct SearchLimits {
	int time[2] = {0, 0}; // wtime, btime  (indexed by Color)
	int inc[2] = {0, 0};  // winc, binc
	int movestogo = 0;
	int movetime = 0;
	int depth = 0; // 0 = no limit
	bool silent = false;
};

Move search(Position& pos, const SearchLimits& limits);
