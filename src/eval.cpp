#include "eval.h"

int evaluate(const Position& pos) {
	int score = 0;
	for (int pt = PAWN; pt < KING; ++pt)
		score += PIECE_VALUE[pt] * (__builtin_popcountll(pos.pieces(WHITE, static_cast<PieceType>(pt))) -
		                            __builtin_popcountll(pos.pieces(BLACK, static_cast<PieceType>(pt))));
	return pos.side_to_move() == WHITE ? score : -score;
}