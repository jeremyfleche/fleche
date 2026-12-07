#include "search.h"
#include "movegen.h"
#include <random>

static std::mt19937& rng() {
	static std::mt19937 gen(std::random_device{}());
	return gen;
}

static int random_index(int n) {
	std::uniform_int_distribution<int> dist(0, n - 1);
	return dist(rng());
}

Move search(Position& pos, const SearchLimits& /*limits*/) {
	MoveList moves;
	generate_legal_moves(pos, moves);
	if (moves.size == 0)
		return Move();
	return moves.moves[random_index(moves.size)];
}