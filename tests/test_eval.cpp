#include "eval.h"
#include "position.h"
#include "test.h"
#include <string>

static constexpr const char* START_FEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

static int eval_of(const char* fen) {
	Position pos;
	std::string error;
	CHECK(pos.set_fen(fen, &error), std::string(fen) + " -> " + error);
	return evaluate(pos);
}

static void check_eval(const char* fen, int expected) {
	const int score = eval_of(fen);
	CHECK(score == expected,
	      std::string(fen) + " -> " + std::to_string(score) + ", expected " + std::to_string(expected));
}

// Mirrored positions give 0.
static void test_balanced() {
	check_eval(START_FEN, 0);
	check_eval("4k3/8/8/8/8/8/8/4K3 w - - 0 1", 0);
	check_eval("r3k3/8/8/8/8/8/8/R3K3 b - - 0 1", 0);
}

// Only pawns left: pure endgame score. The kings on e1 and e8 cancel out.
// The two pawns also catch tables read upside down.
static void test_table_orientation() {
	check_eval("4k3/8/8/8/8/8/4P3/4K3 w - - 0 1", 94 + 13);  // white pawn on e2
	check_eval("4k3/4P3/8/8/8/8/8/4K3 w - - 0 1", 94 + 147); // white pawn on e7, about to promote
	check_eval("4k3/4p3/8/8/8/8/8/4K3 w - - 0 1", -(94 + 13));
	check_eval("4k3/8/8/8/8/8/4p3/4K3 w - - 0 1", -(94 + 147));
}

// One queen: phase 4 out of 24.
static void test_tapered() {
	const int mg = 1025 + 10;
	const int eg = 936 - 43;
	check_eval("4k3/8/8/8/8/8/8/3QK3 w - - 0 1", (mg * 4 + eg * 20) / 24);
}

// Seven queens: the phase is capped at 24, so only the middlegame score counts.
static void test_phase_cap() {
	const int queens = 7 * 1025 - 1 - 18 - 9 + 10 - 15 - 25 - 31;
	const int kings = 14 - (-54); // white king on h1, black king on d8
	check_eval("3k4/8/8/8/8/8/8/QQQQQQQK b - - 0 1", -(queens + kings));
}

// In the endgame, a king in the centre is better than a king on its first rank.
static void test_king_endgame() {
	CHECK(eval_of("4k3/8/8/8/4K3/8/8/8 w - - 0 1") > 0);
	CHECK(eval_of("8/8/8/4k3/8/8/8/4K3 w - - 0 1") < 0);
}

// The score is for the side to move: same position, other side to move, opposite score.
static void test_side_to_move() {
	const char* pairs[][2] = {
	    {"4k3/8/8/8/8/8/8/3QK3 w - - 0 1", "4k3/8/8/8/8/8/8/3QK3 b - - 0 1"},
	    {"3qk3/8/8/8/8/8/8/4K3 w - - 0 1", "3qk3/8/8/8/8/8/8/4K3 b - - 0 1"},
	};
	for (const auto& pair : pairs)
		CHECK(eval_of(pair[0]) == -eval_of(pair[1]), pair[0]);
	CHECK(eval_of(pairs[0][0]) > 0);
	CHECK(eval_of(pairs[1][0]) < 0);
}

// A position and its colour-flipped mirror (side to move flipped too) have the same score.
static void test_symmetry() {
	const char* pairs[][2] = {
	    {"r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
	     "r2q1rk1/pP1p2pp/Q4n2/bbp1p3/Np6/1B3NBn/pPPP1PPP/R3K2R b KQ - 0 1"},
	    {"4k3/8/8/8/8/8/4P3/1N1QK3 w - - 0 1", "1n1qk3/4p3/8/8/8/8/8/4K3 b - - 0 1"},
	    {"rnb1kbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq - 0 1",
	     "rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNB1KBNR b KQkq - 0 1"},
	};
	for (const auto& pair : pairs)
		CHECK(eval_of(pair[0]) == eval_of(pair[1]), std::string(pair[0]) + " vs its mirror");
}

void test_eval() {
	test_balanced();
	test_table_orientation();
	test_tapered();
	test_phase_cap();
	test_king_endgame();
	test_side_to_move();
	test_symmetry();
}
