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

constexpr int INF = 32000;
constexpr int MATE = 30000;

Move search(Position& pos, const SearchLimits& /*limits*/) {
	MoveList moves;
	generate_legal_moves(pos, moves);
	if (moves.size == 0)
		return Move();
	int best_score = -INF;
	MoveList best_moves;
	for (Move& move : moves) {
		pos.make_move(move);

		int score;
		MoveList reply_moves;
		generate_legal_moves(pos, reply_moves);
		if (reply_moves.size == 0)
			score = pos.in_check() ? MATE : 0;
		else
			score = -evaluate(pos);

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

int evaluate(const Position& pos) {
	int score = 0;
	for (int pt = PAWN; pt < KING; ++pt)
		score += PIECE_VALUE[pt] * (__builtin_popcountl(pos.pieces(WHITE, static_cast<PieceType>(pt))) -
		                            __builtin_popcountl(pos.pieces(BLACK, static_cast<PieceType>(pt))));
	return pos.side_to_move() == WHITE ? score : -score;
}