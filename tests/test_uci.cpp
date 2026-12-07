#include "movegen.h"
#include "position.h"
#include "test.h"
#include "uci.h"
#include <sstream>
#include <string>

static constexpr const char* START_FEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
static constexpr const char* KIWIPETE = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1";

// Text form of every kind of move: castling is the king move, promotions end with a lowercase letter.
static void test_to_uci() {
	CHECK(Move(E2, E4, DOUBLE_PUSH).to_uci() == "e2e4");
	CHECK(Move(G1, F3).to_uci() == "g1f3");
	CHECK(Move(E5, D6, EN_PASSANT).to_uci() == "e5d6");
	CHECK(Move(D1, D8, CAPTURE).to_uci() == "d1d8");

	CHECK(Move(E1, G1, KING_CASTLE).to_uci() == "e1g1");
	CHECK(Move(E1, C1, QUEEN_CASTLE).to_uci() == "e1c1");
	CHECK(Move(E8, G8, KING_CASTLE).to_uci() == "e8g8");
	CHECK(Move(E8, C8, QUEEN_CASTLE).to_uci() == "e8c8");

	CHECK(Move(E7, E8, QUEEN_PROMO).to_uci() == "e7e8q");
	CHECK(Move(E7, E8, ROOK_PROMO).to_uci() == "e7e8r");
	CHECK(Move(E7, E8, BISHOP_PROMO).to_uci() == "e7e8b");
	CHECK(Move(E7, E8, KNIGHT_PROMO).to_uci() == "e7e8n");
	CHECK(Move(A2, B1, KNIGHT_PROMO_CAPTURE).to_uci() == "a2b1n");
	CHECK(Move(H7, G8, QUEEN_PROMO_CAPTURE).to_uci() == "h7g8q");
}

// Every legal move must be found again from its text, with the right flags.
static void check_round_trip(const char* fen) {
	Position pos;
	std::string error;
	CHECK(pos.set_fen(fen, &error), std::string(fen) + " -> " + error);

	MoveList list;
	generate_moves(pos, list);
	int legal = 0;
	for (Move m : list) {
		pos.make_move(m);
		const bool illegal = pos.king_left_in_check();
		pos.unmake_move(m);
		if (illegal)
			continue;

		++legal;
		const Move parsed = parse_move(pos, m.to_uci());
		CHECK(parsed == m, std::string(fen) + ": " + m.to_uci() + " parsed as " + move_name(parsed));
	}
	CHECK(legal > 0, fen);
}

static void test_parse_move() {
	check_round_trip(START_FEN);
	check_round_trip(KIWIPETE);
	check_round_trip("r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1"); // promotions
	check_round_trip("r2q1rk1/pP1p2pp/Q4n2/bbp1p3/Np6/1B3NBn/pPPP1PPP/R3K2R b KQ - 0 1"); // black promotions
	check_round_trip("rnbqkbnr/ppp1p1pp/8/3pPp2/8/8/PPPP1PPP/RNBQKBNR w KQkq f6 0 3");    // en passant

	// The flags come from the position, not from the text.
	Position pos;
	CHECK(pos.set_fen(START_FEN));
	CHECK(parse_move(pos, "e2e4") == Move(E2, E4, DOUBLE_PUSH));
	CHECK(parse_move(pos, "e2e3") == Move(E2, E3));
	CHECK(pos.set_fen("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1"));
	CHECK(parse_move(pos, "e1g1") == Move(E1, G1, KING_CASTLE));
	CHECK(parse_move(pos, "e1c1") == Move(E1, C1, QUEEN_CASTLE));

	// Text that matches no move gives the null move.
	CHECK(pos.set_fen(START_FEN));
	CHECK(parse_move(pos, "e2e5") == Move(), "e2e5");   // not a pawn move
	CHECK(parse_move(pos, "e7e5") == Move(), "e7e5");   // not white's pawn
	CHECK(parse_move(pos, "e1g1") == Move(), "e1g1");   // castling blocked
	CHECK(parse_move(pos, "e2e4q") == Move(), "e2e4q"); // promotion letter on a normal move
	CHECK(parse_move(pos, "") == Move(), "empty");
	CHECK(parse_move(pos, "0000") == Move(), "0000");

	// A promotion needs its letter.
	CHECK(pos.set_fen("4k3/P7/8/8/8/8/8/4K3 w - - 0 1"));
	CHECK(parse_move(pos, "a7a8") == Move(), "a7a8 without a letter");
	CHECK(parse_move(pos, "a7a8n") == Move(A7, A8, KNIGHT_PROMO));
}

// Runs handle_position on the text that follows "position" and checks the resulting FEN.
static void check_position(const std::string& args, const std::string& expected) {
	Position pos;
	std::istringstream iss(args);
	handle_position(pos, iss);
	CHECK(pos.fen() == expected, "position " + args + " -> " + pos.fen() + ", expected " + expected);
	CHECK(pos.is_consistent(), "position " + args + ": inconsistent");
}

static void test_handle_position() {
	// startpos, with and without moves.
	check_position("startpos", START_FEN);
	check_position("startpos moves", START_FEN);
	check_position("startpos moves e2e4", "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq - 0 1");
	check_position("startpos moves e2e4 e7e5 g1f3", "rnbqkbnr/pppp1ppp/8/4p3/4P3/5N2/PPPP1PPP/RNBQKB1R b KQkq - 1 2");

	// Italian game, white castles.
	check_position("startpos moves e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 e1g1",
	               "r1bqkb1r/pppp1ppp/2n2n2/4p3/2B1P3/5N2/PPPP1PPP/RNBQ1RK1 b kq - 5 4");

	// fen: the six fields are read together, with and without moves.
	check_position(std::string("fen ") + KIWIPETE, KIWIPETE);
	check_position("fen 4k3/8/8/8/8/8/8/4K3 b - - 12 40", "4k3/8/8/8/8/8/8/4K3 b - - 12 40");
	check_position(std::string("fen ") + KIWIPETE + " moves e1c1 e8g8",
	               "r4rk1/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/2KR3R w - - 2 2");

	// En passant: the square is set by the double push, then taken.
	check_position("fen 4k3/3p4/8/4P3/8/8/8/4K3 b - - 0 1 moves d7d5", "4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 2");
	check_position("fen 4k3/3p4/8/4P3/8/8/8/4K3 b - - 0 1 moves d7d5 e5d6", "4k3/8/3P4/8/8/8/8/4K3 b - - 0 2");

	// Promotions, with and without capture.
	check_position("fen 1r2k3/P7/8/8/8/8/8/4K3 w - - 0 1 moves a7a8q", "Qr2k3/8/8/8/8/8/8/4K3 b - - 0 1");
	check_position("fen 1r2k3/P7/8/8/8/8/8/4K3 w - - 0 1 moves a7b8n", "1N2k3/8/8/8/8/8/8/4K3 b - - 0 1");

	// A new position command replaces the previous position completely.
	Position pos;
	std::istringstream first("startpos moves e2e4 e7e5");
	handle_position(pos, first);
	std::istringstream second("startpos moves d2d4");
	handle_position(pos, second);
	CHECK(pos.fen() == "rnbqkbnr/pppppppp/8/8/3P4/8/PPP1PPPP/RNBQKBNR b KQkq - 0 1", pos.fen());

	// The hash is the same whatever the move order (needed for repetitions later).
	Position a, b;
	std::istringstream order1("startpos moves g1f3 g8f6 b1c3 b8c6");
	std::istringstream order2("startpos moves b1c3 b8c6 g1f3 g8f6");
	handle_position(a, order1);
	handle_position(b, order2);
	CHECK(a.hash() == b.hash(), "transposition through handle_position");
}

void test_uci() {
	test_to_uci();
	test_parse_move();
	test_handle_position();
}
