#pragma once
#include "move.h"
#include "position.h"
#include <sstream>

struct SearchLimits {
	int time[2] = {0, 0}; // wtime, btime  (indexed by Color)
	int inc[2] = {0, 0};  // winc, binc
	int movestogo = 0;
	int movetime = 0;
	int depth = 0; // 0 = no limit
};

Move parse_move(const Position& pos, const std::string& text);
void handle_position(Position& pos, std::istringstream& iss);
void handle_go(Position& pos, std::istringstream& iss);
void uci_loop();