#pragma once

#include "move.h"
#include "position.h"

void generate_moves(const Position& pos, MoveList& list);
void generate_captures(const Position& pos, MoveList& list);
void generate_legal_moves(Position& pos, MoveList& list);
void generate_legal_captures(Position& pos, MoveList& list);
