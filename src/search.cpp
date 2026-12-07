#include "search.h"
#include "eval.h"
#include "movegen.h"
#include <algorithm>
#include <random>

static std::mt19937& rng() {
	static std::mt19937 gen(std::random_device{}());
	return gen;
}

static int random_index(int n) {
	std::uniform_int_distribution<int> dist(0, n - 1);
	return dist(rng());
}

inline int score_move(const Position& pos, Move move) {
	if (move.flags() == EN_PASSANT)
		return 10 * PIECE_VALUE[PAWN] - PIECE_VALUE[PAWN];
	if (move.is_capture()) {
		const int from_type = piece_type(pos.piece_on(move.from()));
		const int to_type = piece_type(pos.piece_on(move.to()));
		const int bonus = move.is_promotion() ? PIECE_VALUE[move.promotion_type()] : 0;
		return 10 * PIECE_VALUE[from_type] - PIECE_VALUE[to_type] + bonus;
	}
	return move.is_promotion() ? PIECE_VALUE[move.promotion_type()] : 0;
}

void score_moves(const Position& pos, const MoveList& moves, int scores[]) {
	for (int i = 0; i < moves.size; ++i)
		scores[i] = score_move(pos, moves.moves[i]);
}

inline void pick_move(MoveList& moves, int scores[], int i) {
	int best = i;
	for (int j = i + 1; j < moves.size; ++j)
		if (scores[j] > scores[best])
			best = j;
	std::swap(moves.moves[i], moves.moves[best]);
	std::swap(scores[i], scores[best]);
}

static int alpha_beta(Position& pos, int depth, int ply, int alpha, int beta) {
	int best = -INF;

	MoveList moves;
	generate_legal_moves(pos, moves);
	if (moves.size == 0)
		return pos.in_check() ? -MATE + ply : 0;

	int scores[256];
	score_moves(pos, moves, scores);

	if (depth == 0)
		return evaluate(pos);

	for (int i = 0; i < moves.size; ++i) {
		pick_move(moves, scores, i);
		Move move = moves.moves[i];

		pos.make_move(move);
		int score = -alpha_beta(pos, depth - 1, ply + 1, -beta, -alpha);
		pos.unmake_move(move);

		if (score > best) {
			best = score;
			if (score > alpha)
				alpha = score;
			if (score >= beta)
				break;
		}
	}

	return best;
}

Move search(Position& pos, const SearchLimits& /*limits*/) {
	MoveList moves;
	int alpha = -INF;
	generate_legal_moves(pos, moves);
	if (moves.size == 0)
		return Move();

	Move best;
	for (Move move : moves) {
		pos.make_move(move);
		int score = -alpha_beta(pos, 4, 1, -INF, -alpha);
		pos.unmake_move(move);

		if (score > alpha) {
			alpha = score;
			best = move;
		}
	}

	return best;
}