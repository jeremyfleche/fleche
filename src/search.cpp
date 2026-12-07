#include "search.h"
#include "movegen.h"
#include "eval.h"
#include <random>

static std::mt19937& rng() {
	static std::mt19937 gen(std::random_device{}());
	return gen;
}

static int random_index(int n) {
	std::uniform_int_distribution<int> dist(0, n - 1);
	return dist(rng());
}

static int alpha_beta(Position& pos, int depth, int ply, int alpha, int beta) {
	int best = -INF;
	
	MoveList moves;
	generate_legal_moves(pos, moves);
	if (moves.size == 0)
		return pos.in_check() ? -MATE + ply : 0;
	
	if (depth == 0)
		return evaluate(pos);
	
	for (Move move : moves) {
		pos.make_move(move);
		int score = -alpha_beta(pos, depth-1, ply+1, -beta, -alpha);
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
		int score = -alpha_beta(pos, 3, 1, -INF, -alpha);
		pos.unmake_move(move);

		if (score > alpha) {
			alpha = score;
			best = move;
		}
	}

	return best;
}