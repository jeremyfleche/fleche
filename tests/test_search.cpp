#include "movegen.h"
#include "position.h"
#include "search.h"
#include "test.h"
#include <string>

// The search picks randomly among moves with the same score, so every check below either has a single
// right answer or checks a property of the move played, and runs several times.
static constexpr int RUNS = 3;

static Move search_fen(Position& pos, const char* fen) {
	std::string error;
	CHECK(pos.set_fen(fen, &error), std::string(fen) + " -> " + error);
	SearchLimits limits;
	limits.depth = 3;
	limits.silent = true;
	return search(pos, limits);
}

// After `move`, is the side to move checkmated (or stalemated)?
static bool no_legal_move_after(Position& pos, Move move, bool want_check) {
	pos.make_move(move);
	MoveList replies;
	generate_legal_moves(pos, replies);
	const bool result = replies.size == 0 && pos.in_check() == want_check;
	pos.unmake_move(move);
	return result;
}

// No legal move at the root: the null move.
static void test_no_legal_move() {
	Position pos;
	CHECK(search_fen(pos, "R5k1/5ppp/8/8/8/8/8/6K1 b - - 0 1") == Move(), "checkmated");
	CHECK(search_fen(pos, "7k/5Q2/8/8/8/8/8/6K1 b - - 0 1") == Move(), "stalemated");
}

// The search must not change the position.
static void test_position_unchanged() {
	const char* fens[] = {
	    "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1",
	    "r3k2r/8/8/3pP3/8/8/8/R3K2R w KQkq d6 0 1", // castling and en passant
	};
	for (const char* fen : fens) {
		Position pos;
		search_fen(pos, fen);
		CHECK(pos.fen() == fen, std::string(fen) + " -> " + pos.fen());
		CHECK(pos.is_consistent(), fen);
	}
}

// Free material is taken.
static void test_takes_hanging_piece() {
	for (int i = 0; i < RUNS; ++i) {
		Position pos;
		CHECK(search_fen(pos, "4k3/8/8/3q4/8/8/8/3RK3 w - - 0 1") == Move(D1, D5, CAPTURE), "rook takes queen");
		CHECK(search_fen(pos, "3rk3/8/8/8/3Q4/8/8/4K3 b - - 0 1") == Move(D8, D4, CAPTURE), "black rook takes queen");
	}
}

// Depth > 1: the queen does not take a pawn that is defended.
static void test_avoids_defended_pawn() {
	for (int i = 0; i < RUNS; ++i) {
		Position pos;
		const Move m = search_fen(pos, "4k3/8/2p5/3p4/8/8/8/3QK3 w - - 0 1");
		CHECK(m != Move(D1, D5, CAPTURE), "Qxd5 loses the queen to cxd5");
	}
}

// Mate in 1 is always played.
static void test_mate_in_one() {
	for (int i = 0; i < RUNS; ++i) {
		Position pos;
		CHECK(search_fen(pos, "6k1/5ppp/8/8/8/8/8/R5K1 w - - 0 1") == Move(A1, A8), "back rank mate");
		CHECK(search_fen(pos, "r5k1/8/8/8/8/8/5PPP/6K1 b - - 0 1") == Move(A8, A1), "black back rank mate");
	}
}

// Mate in 2 (3 plies, so it needs mate detection at the last depth): the move played must not be a mate in 1,
// and after it, every defence must allow a mate in 1.
static bool has_mate_in_one(Position& pos) {
	MoveList moves;
	generate_legal_moves(pos, moves);
	for (Move m : moves)
		if (no_legal_move_after(pos, m, true))
			return true;
	return false;
}

static void test_mate_in_two() {
	const char* fens[] = {
	    "7k/8/8/8/8/8/R7/1R4K1 w - - 0 1", // rook ladder
	    "1r4k1/r7/8/8/8/8/8/7K b - - 0 1", // same for black
	};
	for (const char* fen : fens) {
		for (int i = 0; i < RUNS; ++i) {
			Position pos;
			const Move first = search_fen(pos, fen);
			CHECK(!has_mate_in_one(pos), std::string(fen) + ": the test position must not have a mate in 1");
			pos.make_move(first);

			MoveList defences;
			generate_legal_moves(pos, defences);
			CHECK(defences.size > 0, std::string(fen) + ": " + first.to_uci() + " is not a mate in 2");
			for (Move defence : defences) {
				pos.make_move(defence);
				CHECK(has_mate_in_one(pos),
				      std::string(fen) + ": " + first.to_uci() + " " + defence.to_uci() + " leaves no mate");
				pos.unmake_move(defence);
			}
		}
	}
}

// With a winning position, the search does not stalemate the opponent.
static void test_avoids_stalemate() {
	const char* fens[] = {
	    "7k/8/6Q1/8/8/8/8/6K1 w - - 0 1",
	    "k7/2Q5/8/8/8/8/8/6K1 w - - 0 1",
	};
	for (const char* fen : fens)
		for (int i = 0; i < RUNS; ++i) {
			Position pos;
			const Move m = search_fen(pos, fen);
			CHECK(!no_legal_move_after(pos, m, false), std::string(fen) + ": " + m.to_uci() + " stalemates");
		}
}

void test_search() {
	test_no_legal_move();
	test_position_unchanged();
	test_takes_hanging_piece();
	test_avoids_defended_pawn();
	test_mate_in_one();
	test_mate_in_two();
	test_avoids_stalemate();
}
