#include "movegen.h"
#include "position.h"
#include "test.h"
#include "zobrist.h"
#include <algorithm>
#include <string>
#include <vector>

static constexpr const char* START_FEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
static constexpr const char* KIWIPETE = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1";

static uint64_t hash_of(const char* fen) {
	Position pos;
	std::string error;
	CHECK(pos.set_fen(fen, &error), std::string(fen) + " -> " + error);
	return pos.hash();
}

// Every key must be non-zero and different from all the others.
static void test_keys() {
	std::vector<uint64_t> keys;
	for (const auto& row : ZOBRIST.pieces)
		for (uint64_t key : row)
			keys.push_back(key);
	for (uint64_t key : ZOBRIST.castling)
		keys.push_back(key);
	for (uint64_t key : ZOBRIST.ep)
		keys.push_back(key);
	keys.push_back(ZOBRIST.side);

	CHECK(keys.size() == 16 * 64 + 16 + 8 + 1);
	std::sort(keys.begin(), keys.end());
	CHECK(keys.front() != 0, "a key is zero");
	CHECK(std::adjacent_find(keys.begin(), keys.end()) == keys.end(), "two keys are equal");
}

// The hash after set_fen() must match the hash computed from scratch.
static void test_set_fen() {
	const char* fens[] = {
	    START_FEN,
	    KIWIPETE,
	    "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
	    "rnbqkbnr/ppp1pppp/8/8/3pP3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 3",
	    "4k3/8/8/8/8/8/8/4K3 b - - 0 1",
	};
	for (const char* fen : fens) {
		Position pos;
		CHECK(pos.set_fen(fen), fen);
		CHECK(pos.hash() == pos.compute_hash(), fen);
	}

	// An empty position is consistent too.
	Position empty;
	CHECK(empty.hash() == empty.compute_hash());
}

// Positions that differ only by the side to move, the castling rights or the en passant square
// must have different hashes.
static void test_state_changes_hash() {
	const uint64_t white = hash_of("4k3/8/8/8/8/8/8/4K3 w - - 0 1");
	const uint64_t black = hash_of("4k3/8/8/8/8/8/8/4K3 b - - 0 1");
	CHECK(white != black, "side to move");
	CHECK((white ^ black) == ZOBRIST.side, "side to move changes exactly the side key");

	const uint64_t all = hash_of("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
	const uint64_t white_only = hash_of("r3k2r/8/8/8/8/8/8/R3K2R w KQ - 0 1");
	const uint64_t none = hash_of("r3k2r/8/8/8/8/8/8/R3K2R w - - 0 1");
	CHECK(all != white_only && all != none && white_only != none, "castling rights");

	const uint64_t with_ep = hash_of("rnbqkbnr/ppp1pppp/8/8/3pP3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 3");
	const uint64_t without_ep = hash_of("rnbqkbnr/ppp1pppp/8/8/3pP3/8/PPPP1PPP/RNBQKBNR b KQkq - 0 3");
	CHECK(with_ep != without_ep, "en passant square");
}

// The same position reached by two move orders must have the same hash.
static void test_transposition() {
	Position a, b;
	CHECK(a.set_fen(START_FEN));
	CHECK(b.set_fen(START_FEN));

	for (Move m : {Move(G1, F3), Move(G8, F6), Move(B1, C3), Move(B8, C6)})
		a.make_move(m);
	for (Move m : {Move(B1, C3), Move(B8, C6), Move(G1, F3), Move(G8, F6)})
		b.make_move(m);

	CHECK(a.fen() == b.fen(), a.fen() + " vs " + b.fen());
	CHECK(a.hash() == b.hash(), "transposition gives a different hash");

	// Going back and forth returns to the start hash: this is what repetition detection relies on.
	Position c;
	CHECK(c.set_fen(START_FEN));
	const uint64_t start = c.hash();
	for (Move m : {Move(G1, F3), Move(G8, F6), Move(F3, G1), Move(F6, G8)})
		c.make_move(m);
	CHECK(c.hash() == start, "repetition gives a different hash");
}

// After a sequence of moves, the incremental hash must equal the hash of the same position loaded from its FEN.
// The sequences cover castling, en passant, captures and promotions.
static void check_sequence(const char* fen, std::initializer_list<Move> moves) {
	Position pos;
	CHECK(pos.set_fen(fen), fen);
	const uint64_t start = pos.hash();

	for (Move m : moves) {
		pos.make_move(m);
		Position fresh;
		CHECK(fresh.set_fen(pos.fen()), pos.fen());
		CHECK(pos.hash() == fresh.hash(), std::string(fen) + " + " + move_name(m) + " -> " + pos.fen());
	}

	std::vector<Move> list(moves);
	for (auto it = list.rbegin(); it != list.rend(); ++it)
		pos.unmake_move(*it);
	CHECK(pos.hash() == start, std::string(fen) + ": hash not restored after unmake");
}

static void test_sequences() {
	// Italian game, then white castles king side.
	check_sequence(START_FEN, {Move(E2, E4, DOUBLE_PUSH), Move(E7, E5, DOUBLE_PUSH), Move(G1, F3), Move(B8, C6),
	                           Move(F1, C4), Move(G8, F6), Move(E1, G1, KING_CASTLE)});

	// En passant square created, then taken.
	check_sequence("4k3/3p4/8/4P3/8/8/8/4K3 b - - 0 1", {Move(D7, D5, DOUBLE_PUSH), Move(E5, D6, EN_PASSANT)});

	// En passant square created, then ignored: it must disappear from the hash.
	check_sequence("4k3/3p4/8/4P3/8/8/8/4K3 b - - 0 1", {Move(D7, D5, DOUBLE_PUSH), Move(E1, E2)});

	// Queen side castling, rook captured on its start square (removes the opponent's right).
	check_sequence("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1", {Move(E1, C1, QUEEN_CASTLE), Move(H8, H1, CAPTURE)});

	// Promotion, and promotion with capture.
	check_sequence("1r2k3/P7/8/8/8/8/6p1/4K2R w K - 0 1",
	               {Move(A7, A8, QUEEN_PROMO), Move(G2, H1, KNIGHT_PROMO_CAPTURE)});
	check_sequence("1r2k3/P7/8/8/8/8/8/4K3 w - - 0 1", {Move(A7, B8, ROOK_PROMO_CAPTURE)});
}

// Every move and every reply must give back the exact hash after unmake.
static void check_all_moves_restore_hash(const char* fen) {
	Position pos;
	CHECK(pos.set_fen(fen), fen);
	const uint64_t start = pos.hash();

	MoveList list;
	generate_moves(pos, list);
	for (Move m1 : list) {
		pos.make_move(m1);
		const uint64_t mid = pos.hash();
		CHECK(mid != start, std::string(fen) + " + " + move_name(m1) + ": hash unchanged");

		MoveList replies;
		generate_moves(pos, replies);
		for (Move m2 : replies) {
			pos.make_move(m2);
			pos.unmake_move(m2);
			CHECK(pos.hash() == mid, std::string(fen) + " + " + move_name(m1) + " + " + move_name(m2));
		}

		pos.unmake_move(m1);
		CHECK(pos.hash() == start, std::string(fen) + " + " + move_name(m1));
	}
}

static void test_make_unmake() {
	check_all_moves_restore_hash(START_FEN);
	check_all_moves_restore_hash(KIWIPETE);
	check_all_moves_restore_hash("r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1");
	check_all_moves_restore_hash("rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8");
}

void test_zobrist() {
	test_keys();
	test_set_fen();
	test_state_changes_hash();
	test_transposition();
	test_sequences();
	test_make_unmake();
}
