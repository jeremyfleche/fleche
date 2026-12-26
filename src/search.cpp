#include "search.h"
#include "eval.h"
#include "movegen.h"
#include <algorithm>
#include <iostream>

static uint64_t nodes;
static constexpr int DEFAULT_DEPTH = 6;

static int score_move(const Position& pos, Move move) {
	if (move.flags() == EN_PASSANT)
		return 10 * PIECE_VALUE[PAWN] - PIECE_VALUE[PAWN];
	if (move.is_capture()) {
		const int attacker = piece_type(pos.piece_on(move.from()));
		const int victim = piece_type(pos.piece_on(move.to()));
		const int bonus = move.is_promotion() ? PIECE_VALUE[move.promotion_type()] : 0;
		return 10 * PIECE_VALUE[victim] - PIECE_VALUE[attacker] + bonus;
	}
	return move.is_promotion() ? PIECE_VALUE[move.promotion_type()] : 0;
}

static void score_moves(const Position& pos, const MoveList& moves, int scores[]) {
	for (int i = 0; i < moves.size; ++i)
		scores[i] = score_move(pos, moves.moves[i]);
}

static void pick_move(MoveList& moves, int scores[], int i) {
	int best = i;
	for (int j = i + 1; j < moves.size; ++j)
		if (scores[j] > scores[best])
			best = j;
	std::swap(moves.moves[i], moves.moves[best]);
	std::swap(scores[i], scores[best]);
}

static int quiescence(Position& pos, int alpha, int beta) {
	++nodes;

	int best = evaluate(pos);
	if (best >= beta)
		return best;
	if (best > alpha)
		alpha = best;

	MoveList moves;
	generate_legal_captures(pos, moves);

	int scores[256];
	score_moves(pos, moves, scores);

	for (int i = 0; i < moves.size; ++i) {
		pick_move(moves, scores, i);
		Move move = moves.moves[i];

		pos.make_move(move);
		int score = -quiescence(pos, -beta, -alpha);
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

static int alpha_beta(Position& pos, int depth, int ply, int alpha, int beta) {
	int best = -INF;

	MoveList moves;
	generate_legal_moves(pos, moves);
	if (moves.size == 0)
		return pos.in_check() ? -MATE + ply : 0;

	if (depth == 0)
		return quiescence(pos, alpha, beta);

	++nodes;
	int scores[256];
	score_moves(pos, moves, scores);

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

static int search_root(Position& pos, int depth, Move& best) {
	int alpha = -INF;

	MoveList moves;
	generate_legal_moves(pos, moves);

	int scores[256];
	score_moves(pos, moves, scores);

	for (int i = 0; i < moves.size; ++i)
		if (moves.moves[i] == best)
			scores[i] = INF;

	Move new_best;
	for (int i = 0; i < moves.size; ++i) {
		pick_move(moves, scores, i);
		Move move = moves.moves[i];

		pos.make_move(move);
		int score = -alpha_beta(pos, depth - 1, 1, -INF, -alpha);
		pos.unmake_move(move);

		if (score > alpha) {
			alpha = score;
			new_best = move;
		}
	}

	best = new_best;
	return alpha;
}

Move search(Position& pos, const SearchLimits& limits) {
	nodes = 0;

	MoveList moves;
	generate_legal_moves(pos, moves);

	if (moves.size == 0)
		return Move();

	int max_depth = limits.depth > 0 ? limits.depth : DEFAULT_DEPTH;

	Move best;
	for (int d = 1; d <= max_depth; ++d) {
		int score = search_root(pos, d, best);

		if (!limits.silent)
			std::cout << "info depth " << d << " score cp " << score << " nodes " << nodes << std::endl;
	}

	return best;
}