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

static int negamax(Position& pos, int depth, int ply) {
	int best = -INF;
	MoveList moves;
	generate_legal_moves(pos, moves);
	if (moves.size == 0)
		return pos.in_check() ? -MATE + ply : 0;
	if (depth == 0)
		return evaluate(pos);
	for (Move move : moves) {
		pos.make_move(move);
		int score = -negamax(pos, depth - 1, ply + 1);
		if (score > best)
			best = score;
		pos.unmake_move(move);
	}
	return best;
}

Move search(Position& pos, const SearchLimits& /*limits*/) {
	MoveList moves;
	generate_legal_moves(pos, moves);
	if (moves.size == 0)
		return Move();

	int best_score = -INF;
	MoveList best_moves;
	for (Move move : moves) {
		pos.make_move(move);

		int score = -negamax(pos, 3, 1);

		if (score > best_score) {
			best_score = score;
			best_moves.clean();
			best_moves.add(move);
		} else if (score == best_score) {
			best_moves.add(move);
		}

		pos.unmake_move(move);
	}

	return best_moves.moves[random_index(best_moves.size)];
}