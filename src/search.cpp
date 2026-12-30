#include "search.h"
#include "eval.h"
#include "movegen.h"
#include "tt.h"
#include <algorithm>
#include <chrono>
#include <iostream>

static uint64_t nodes;
static std::chrono::steady_clock::time_point deadline;
static bool time_limited;
static bool stopped;
static constexpr int DEFAULT_DEPTH = 6; // no clock, no depth
static constexpr int MAX_DEPTH = 64;    // the clock stops the search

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

static void check_time() {
	if (time_limited && (nodes & 2047) == 0 && std::chrono::steady_clock::now() >= deadline)
		stopped = true;
}

static int quiescence(Position& pos, int alpha, int beta) {
	++nodes;
	check_time();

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
		if (stopped)
			return 0;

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

static int score_to_tt(int score, int ply) {
	if (score > MATE - 256)
		return score + ply;
	if (score < -MATE + 256)
		return score - ply;
	return score;
}

static int score_from_tt(int score, int ply) {
	if (score > MATE - 256)
		return score - ply;
	if (score < -MATE + 256)
		return score + ply;
	return score;
}

static int alpha_beta(Position& pos, int depth, int ply, int alpha, int beta, bool allow_null = true) {
	int best = -INF;
	const int alpha_orig = alpha;

	MoveList moves;
	generate_legal_moves(pos, moves);
	if (moves.size == 0)
		return pos.in_check() ? -MATE + ply : 0;
	if (pos.is_draw())
		return 0;

	if (depth == 0)
		return quiescence(pos, alpha, beta);

	++nodes;
	check_time();
	const TTEntry* entry = tt_probe(pos.hash());
	const Move tt_move = entry != nullptr ? entry->move : Move();

	if (entry != nullptr && entry->depth >= depth) {
		int score = score_from_tt(entry->score, ply);
		if ((entry->bound == BOUND_EXACT) || (entry->bound == BOUND_LOWER && score >= beta) ||
		    (entry->bound == BOUND_UPPER && score <= alpha))
			return score;
	}

	if (allow_null && depth >= 3 && beta < MATE - 256 && pos.has_pieces(pos.side_to_move()) && !pos.in_check() &&
	    evaluate(pos) >= beta) {

		pos.make_null_move();
		const int score = -alpha_beta(pos, depth - 3, ply + 1, -beta, -beta + 1, false);
		pos.unmake_null_move();

		if (stopped)
			return 0;
		if (score >= beta)
			return beta;
	}

	int scores[256];
	score_moves(pos, moves, scores);

	for (int i = 0; i < moves.size; ++i)
		if (moves.moves[i] == tt_move)
			scores[i] = INF;

	Move best_move;
	for (int i = 0; i < moves.size; ++i) {
		pick_move(moves, scores, i);
		Move move = moves.moves[i];

		pos.make_move(move);
		int score = -alpha_beta(pos, depth - 1, ply + 1, -beta, -alpha);
		pos.unmake_move(move);
		if (stopped)
			return 0;

		if (score > best) {
			best = score;
			if (score > alpha) {
				alpha = score;
				best_move = move;
			}
			if (score >= beta)
				break;
		}
	}

	Bound bound = best <= alpha_orig ? BOUND_UPPER : best >= beta ? BOUND_LOWER : BOUND_EXACT;
	tt_store(pos.hash(), score_to_tt(best, ply), depth, bound, best_move);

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
		if (stopped)
			return 0;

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
	stopped = false;
	time_limited = false;

	// Determine time budget in milliseconds for this search
	int time_budget = 0;
	Color side = pos.side_to_move();
	if (limits.movetime > 0) {
		time_budget = limits.movetime;
		time_limited = true;
	} else if (limits.time[side] > 0) {
		time_budget = limits.time[side] / 20 + limits.inc[side] / 2;
		time_budget = std::min(time_budget, limits.time[side] - 50);
		time_budget = std::max(time_budget, 1);
		time_limited = true;
	}

	deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(time_budget);

	MoveList moves;
	generate_legal_moves(pos, moves);

	if (moves.size == 0)
		return Move();

	int max_depth = DEFAULT_DEPTH;
	if (limits.depth > 0)
		max_depth = limits.depth;
	else if (time_limited)
		max_depth = MAX_DEPTH;

	Move best = moves.moves[0];
	for (int d = 1; d <= max_depth; ++d) {
		int score = search_root(pos, d, best);
		if (stopped)
			break;

		if (!limits.silent)
			std::cout << "info depth " << d << " score cp " << score << " nodes " << nodes << std::endl;
	}

	return best;
}