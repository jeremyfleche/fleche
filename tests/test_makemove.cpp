#include "movegen.h"
#include "position.h"
#include "test.h"
#include <string>

static const char* START_FEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

// make_move() must give `after`, then unmake_move() must give back `before`.
static void check_make_unmake(const char* before, Move m, const char* after) {
	Position pos;
	std::string error;
	CHECK(pos.set_fen(before, &error), std::string(before) + " -> " + error);
	const std::string name = std::string(before) + " + " + move_name(m);

	pos.make_move(m);
	CHECK(pos.fen() == after, name + " -> " + pos.fen() + ", expected " + after);
	CHECK(pos.is_consistent(), name + ": inconsistent after make_move");

	pos.unmake_move(m);
	CHECK(pos.fen() == before, name + " -> unmake gives " + pos.fen());
	CHECK(pos.is_consistent(), name + ": inconsistent after unmake_move");
}

static void test_quiet_moves() {
	// Piece move: halfmove clock +1, fullmove unchanged after white, +1 after black.
	check_make_unmake(START_FEN, Move(G1, F3), "rnbqkbnr/pppppppp/8/8/8/5N2/PPPPPPPP/RNBQKB1R b KQkq - 1 1");
	check_make_unmake("rnbqkbnr/pppppppp/8/8/8/5N2/PPPPPPPP/RNBQKB1R b KQkq - 1 1", Move(G8, F6),
	                  "rnbqkb1r/pppppppp/5n2/8/8/5N2/PPPPPPPP/RNBQKB1R w KQkq - 2 2");

	// Pawn push: halfmove clock reset.
	check_make_unmake("4k3/8/8/8/8/8/4P3/4K3 w - - 5 10", Move(E2, E3), "4k3/8/8/8/8/4P3/8/4K3 b - - 0 10");
	check_make_unmake("4k3/4p3/8/8/8/8/8/4K3 b - - 5 10", Move(E7, E6), "4k3/8/4p3/8/8/8/8/4K3 w - - 0 11");
}

static void test_double_push() {
	// No pawn can take en passant: no en passant square.
	check_make_unmake(START_FEN, Move(E2, E4, DOUBLE_PUSH),
	                  "rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq - 0 1");

	// An enemy pawn can take: en passant square set.
	check_make_unmake("rnbqkbnr/ppp1pppp/8/8/3p4/8/PPPPPPPP/RNBQKBNR w KQkq - 0 3", Move(E2, E4, DOUBLE_PUSH),
	                  "rnbqkbnr/ppp1pppp/8/8/3pP3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 3");
	check_make_unmake("4k3/3p4/8/4P3/8/8/8/4K3 b - - 0 1", Move(D7, D5, DOUBLE_PUSH),
	                  "4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 2");

	// No wrap-around: a pawn on h5 cannot take on a6.
	check_make_unmake("4k3/p7/8/7P/8/8/8/4K3 b - - 0 1", Move(A7, A5, DOUBLE_PUSH), "4k3/8/8/p6P/8/8/8/4K3 w - - 0 2");

	// The en passant square disappears after the next move, and comes back after unmake.
	check_make_unmake("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 2", Move(E1, E2), "4k3/8/8/3pP3/8/8/4K3/8 b - - 1 2");
}

static void test_captures() {
	// Pawn capture.
	check_make_unmake("4k3/8/8/3p4/4P3/8/8/4K3 w - - 3 5", Move(E4, D5, CAPTURE), "4k3/8/8/3P4/8/8/8/4K3 b - - 0 5");

	// Piece capture: halfmove clock reset too.
	check_make_unmake("4k3/8/8/3p4/8/8/8/3QK3 w - - 7 5", Move(D1, D5, CAPTURE), "4k3/8/8/3Q4/8/8/8/4K3 b - - 0 5");
	check_make_unmake("4k3/8/8/3n4/8/8/8/3QK3 b - - 7 5", Move(D5, E3), "4k3/8/8/8/8/4n3/8/3QK3 w - - 8 6");
}

static void test_en_passant() {
	// The captured pawn is behind the target square, not on it.
	check_make_unmake("4k3/8/8/3pP3/8/8/8/4K3 w - d6 0 2", Move(E5, D6, EN_PASSANT), "4k3/8/3P4/8/8/8/8/4K3 b - - 0 2");
	check_make_unmake("4k3/8/8/8/3pP3/8/8/4K3 b - e3 0 1", Move(D4, E3, EN_PASSANT), "4k3/8/8/8/8/4p3/8/4K3 w - - 0 2");

	// Edge files.
	check_make_unmake("4k3/8/8/6pP/8/8/8/4K3 w - g6 0 1", Move(H5, G6, EN_PASSANT), "4k3/8/6P1/8/8/8/8/4K3 b - - 0 1");
	check_make_unmake("4k3/8/8/8/pP6/8/8/4K3 b - b3 0 1", Move(A4, B3, EN_PASSANT), "4k3/8/8/8/8/1p6/8/4K3 w - - 0 2");
}

static void test_promotions() {
	check_make_unmake("8/4P3/8/8/8/8/8/k3K3 w - - 0 1", Move(E7, E8, QUEEN_PROMO), "4Q3/8/8/8/8/8/8/k3K3 b - - 0 1");
	check_make_unmake("8/4P3/8/8/8/8/8/k3K3 w - - 0 1", Move(E7, E8, ROOK_PROMO), "4R3/8/8/8/8/8/8/k3K3 b - - 0 1");
	check_make_unmake("8/4P3/8/8/8/8/8/k3K3 w - - 0 1", Move(E7, E8, BISHOP_PROMO), "4B3/8/8/8/8/8/8/k3K3 b - - 0 1");
	check_make_unmake("8/4P3/8/8/8/8/8/k3K3 w - - 0 1", Move(E7, E8, KNIGHT_PROMO), "4N3/8/8/8/8/8/8/k3K3 b - - 0 1");

	// Promotion with capture: the captured piece comes back after unmake.
	check_make_unmake("3r4/4P3/8/8/8/8/8/k3K3 w - - 0 1", Move(E7, D8, KNIGHT_PROMO_CAPTURE),
	                  "3N4/8/8/8/8/8/8/k3K3 b - - 0 1");
	check_make_unmake("k3K3/8/8/8/8/8/4p3/8 b - - 0 1", Move(E2, E1, ROOK_PROMO), "k3K3/8/8/8/8/8/8/4r3 w - - 0 2");
	check_make_unmake("k3K3/8/8/8/8/8/4p3/5Q2 b - - 0 1", Move(E2, F1, QUEEN_PROMO_CAPTURE),
	                  "k3K3/8/8/8/8/8/8/5q2 w - - 0 2");
}

static void test_castling() {
	// The rook moves with the king, both castling rights of the side are lost.
	check_make_unmake("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1", Move(E1, G1, KING_CASTLE),
	                  "r3k2r/8/8/8/8/8/8/R4RK1 b kq - 1 1");
	check_make_unmake("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1", Move(E1, C1, QUEEN_CASTLE),
	                  "r3k2r/8/8/8/8/8/8/2KR3R b kq - 1 1");
	check_make_unmake("r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1", Move(E8, G8, KING_CASTLE),
	                  "r4rk1/8/8/8/8/8/8/R3K2R w KQ - 1 2");
	check_make_unmake("r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1", Move(E8, C8, QUEEN_CASTLE),
	                  "2kr3r/8/8/8/8/8/8/R3K2R w KQ - 1 2");
}

static void test_castling_rights() {
	// King move: both rights of the side lost.
	check_make_unmake("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1", Move(E1, F1), "r3k2r/8/8/8/8/8/8/R4K1R b kq - 1 1");
	check_make_unmake("r3k2r/8/8/8/8/8/8/R3K2R b KQkq - 0 1", Move(E8, D8), "r2k3r/8/8/8/8/8/8/R3K2R w KQ - 1 2");

	// Rook move: only the right of that rook lost.
	check_make_unmake("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1", Move(H1, G1), "r3k2r/8/8/8/8/8/8/R3K1R1 b Qkq - 1 1");
	check_make_unmake("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1", Move(A1, B1), "r3k2r/8/8/8/8/8/8/1R2K2R b Kkq - 1 1");

	// Rook captured on its starting square: the opponent loses that right too.
	check_make_unmake("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1", Move(H1, H8, CAPTURE),
	                  "r3k2R/8/8/8/8/8/8/R3K3 b Qq - 0 1");
	check_make_unmake("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1", Move(A1, A8, CAPTURE),
	                  "R3k2r/8/8/8/8/8/8/4K2R b Kk - 0 1");
	check_make_unmake("r3k2r/8/8/8/8/8/6b1/R3K2R b KQkq - 0 1", Move(G2, H1, CAPTURE),
	                  "r3k2r/8/8/8/8/8/8/R3K2b w Qkq - 0 2");
	check_make_unmake("r3k3/1P6/8/8/8/8/8/4K3 w q - 0 1", Move(B7, A8, QUEEN_PROMO_CAPTURE),
	                  "Q3k3/8/8/8/8/8/8/4K3 b - - 0 1");
}

static void test_move_sequence() {
	// Italian game with white castling, then everything undone in reverse order.
	const Move moves[] = {
	    Move(E2, E4, DOUBLE_PUSH), Move(E7, E5, DOUBLE_PUSH), Move(G1, F3), Move(B8, C6), Move(F1, C4), Move(G8, F6),
	    Move(E1, G1, KING_CASTLE)};
	Position pos;
	CHECK(pos.set_fen(START_FEN));
	for (Move m : moves)
		pos.make_move(m);
	CHECK(pos.fen() == "r1bqkb1r/pppp1ppp/2n2n2/4p3/2B1P3/5N2/PPPP1PPP/RNBQ1RK1 b kq - 5 4", pos.fen());
	CHECK(pos.is_consistent());

	for (int i = 6; i >= 0; --i)
		pos.unmake_move(moves[i]);
	CHECK(pos.fen() == START_FEN, pos.fen());
	CHECK(pos.is_consistent());
}

// Every generated move, and every reply to it, must be undone exactly.
static void check_all_moves_undone(const char* fen) {
	Position pos;
	std::string error;
	CHECK(pos.set_fen(fen, &error), std::string(fen) + " -> " + error);

	MoveList list;
	generate_moves(pos, list);
	for (Move m1 : list) {
		pos.make_move(m1);
		const std::string mid = pos.fen();
		CHECK(pos.is_consistent(), std::string(fen) + " + " + move_name(m1) + ": inconsistent");

		MoveList replies;
		generate_moves(pos, replies);
		for (Move m2 : replies) {
			pos.make_move(m2);
			pos.unmake_move(m2);
			CHECK(pos.fen() == mid,
			      std::string(fen) + " + " + move_name(m1) + " + " + move_name(m2) + " -> unmake gives " + pos.fen());
		}

		pos.unmake_move(m1);
		CHECK(pos.fen() == fen, std::string(fen) + " + " + move_name(m1) + " -> unmake gives " + pos.fen());
	}
}

static void test_all_moves_undone() {
	const char* fens[] = {
	    START_FEN,
	    "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
	    "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R b KQkq - 0 1",
	    "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
	    "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
	    "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
	    "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10",
	    "rnbqkbnr/ppp1pppp/8/8/3pP3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 3",
	};
	for (const char* fen : fens)
		check_all_moves_undone(fen);
}

void test_makemove() {
	test_quiet_moves();
	test_double_push();
	test_captures();
	test_en_passant();
	test_promotions();
	test_castling();
	test_castling_rights();
	test_move_sequence();
	test_all_moves_undone();
}
