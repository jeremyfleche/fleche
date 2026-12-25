#pragma once

#include "move.h"
#include "position.h"

enum GenType { CAPTURES, ALL };

void generate_moves(const Position& pos, MoveList& list);
void generate_legal_moves(Position& pos, MoveList& list);
