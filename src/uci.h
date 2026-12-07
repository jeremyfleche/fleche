#pragma once
#include "move.h"
#include "position.h"
#include <sstream>

Move parse_move(const Position& pos, const std::string& text);
void handle_position(Position& pos, std::istringstream& iss);
void handle_go(Position& pos, std::istringstream& iss);
void uci_loop();