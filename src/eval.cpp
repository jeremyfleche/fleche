#include "eval.h"
#include "pst.h"

static const int PHASE[6] = {0, 1, 1, 2, 4, 0};

int evaluate(const Position& pos) {
	int mg = 0, eg = 0, phase = 0;
	for (int pt = PAWN; pt <= KING; ++pt) {
		Bitboard white = pos.pieces(WHITE, static_cast<PieceType>(pt));
		while (white) {
			const Square sq = pop_lsb(white);
			mg += MG_VALUE[pt] + MG_TABLE[pt][sq ^ 56];
			eg += EG_VALUE[pt] + EG_TABLE[pt][sq ^ 56];
			phase += PHASE[pt];
		}

		Bitboard black = pos.pieces(BLACK, static_cast<PieceType>(pt));
		while (black) {
			const Square sq = pop_lsb(black);
			mg -= MG_VALUE[pt] + MG_TABLE[pt][sq];
			eg -= EG_VALUE[pt] + EG_TABLE[pt][sq];
			phase += PHASE[pt];
		}
	}

	phase = std::min(phase, 24);
	int score = (mg * phase + eg * (24 - phase)) / 24;
	return pos.side_to_move() == WHITE ? score : -score;
}