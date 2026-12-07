#include "eval.h"
#include "position.h"
#include "test.h"
#include <string>

static constexpr const char* START_FEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
static constexpr const char* KIWIPETE = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1";

static int eval_of(const char* fen) {
	Position pos;
	std::string error;
	CHECK(pos.set_fen(fen, &error), std::string(fen) + " -> " + error);
	return evaluate(pos);
}

// Balanced material gives 0.
static void test_balanced() {
	CHECK(eval_of(START_FEN) == 0);
	CHECK(eval_of(KIWIPETE) == 0);
	CHECK(eval_of("4k3/8/8/8/8/8/8/4K3 w - - 0 1") == 0);
	CHECK(eval_of("r3k3/8/8/8/8/8/8/R3K3 b - - 0 1") == 0);
}

// Each piece counts with its value; the king counts for nothing.
static void test_piece_values() {
	CHECK(eval_of("4k3/8/8/8/8/8/4P3/4K3 w - - 0 1") == PIECE_VALUE[PAWN]);
	CHECK(eval_of("4k3/8/8/8/8/8/8/1N2K3 w - - 0 1") == PIECE_VALUE[KNIGHT]);
	CHECK(eval_of("4k3/8/8/8/8/8/8/2B1K3 w - - 0 1") == PIECE_VALUE[BISHOP]);
	CHECK(eval_of("4k3/8/8/8/8/8/8/R3K3 w - - 0 1") == PIECE_VALUE[ROOK]);
	CHECK(eval_of("4k3/8/8/8/8/8/8/3QK3 w - - 0 1") == PIECE_VALUE[QUEEN]);

	// Several pieces add up: queen + rook against a knight.
	CHECK(eval_of("1n2k3/8/8/8/8/8/8/R2QK3 w - - 0 1") == PIECE_VALUE[QUEEN] + PIECE_VALUE[ROOK] - PIECE_VALUE[KNIGHT]);
}

// The score is for the side to move: same position, other side to move, opposite score.
static void test_side_to_move() {
	CHECK(eval_of("4k3/8/8/8/8/8/8/3QK3 w - - 0 1") == 900);
	CHECK(eval_of("4k3/8/8/8/8/8/8/3QK3 b - - 0 1") == -900);
	CHECK(eval_of("3qk3/8/8/8/8/8/8/4K3 w - - 0 1") == -900);
	CHECK(eval_of("3qk3/8/8/8/8/8/8/4K3 b - - 0 1") == 900);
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
	test_piece_values();
	test_side_to_move();
	test_symmetry();
}
