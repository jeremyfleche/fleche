#include "perft.h"
#include "movegen.h"

uint64_t perft(Position& pos, int depth) {
	if (depth == 0)
		return 1;

	MoveList moves;
	generate_moves(pos, moves);
	uint64_t nodes = 0;
	for (Move move : moves) {
		pos.make_move(move);
		if (!pos.king_left_in_check())
			nodes += perft(pos, depth - 1);
		pos.unmake_move(move);
	}
	return nodes;
}