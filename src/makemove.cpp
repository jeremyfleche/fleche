#include "attacks.h"
#include "position.h"

constexpr std::array<uint8_t, 64> init_castling_mask() {
	std::array<uint8_t, 64> mask{};
	for (int sq = 0; sq < 64; ++sq)
		mask[sq] = WHITE_OO | WHITE_OOO | BLACK_OO | BLACK_OOO; // 15: keep every right

	mask[E1] &= ~(WHITE_OO | WHITE_OOO); // white king moves: both white rights lost
	mask[H1] &= ~WHITE_OO;               // h1 rook moves or is captured
	mask[A1] &= ~WHITE_OOO;              // a1 rook moves or is captured
	mask[E8] &= ~(BLACK_OO | BLACK_OOO);
	mask[H8] &= ~BLACK_OO;
	mask[A8] &= ~BLACK_OOO;
	return mask;
}

static constexpr std::array<uint8_t, 64> CASTLING_MASK = init_castling_mask();

void Position::make_move(Move move) {
	assert(ply_ < MAX_PLY);
	Square from = move.from();
	Square to = move.to();
	Color us = side_to_move();
	Square behind = static_cast<Square>(to + ((us == WHITE) ? -8 : 8));
	StateInfo& st = history_[ply_++];
	st.castling = castling_;
	st.ep_square = ep_square_;
	st.halfmove = halfmove_;
	st.captured = EMPTY;
	st.hash = hash_;

	const int piece = board_[from];

	if (ep_square_ != NO_SQUARE)
		hash_ ^= ZOBRIST.ep[ep_square_ % 8];
	ep_square_ = NO_SQUARE;

	side_to_move_ = Color(us ^ 1);
	hash_ ^= ZOBRIST.side;

	++halfmove_;
	if (move.is_capture() || piece_type(piece) == PAWN)
		halfmove_ = 0;

	if (us == BLACK)
		++fullmove_;

	if (move.is_capture()) {
		const Square cap_sq = (move.flags() == EN_PASSANT) ? behind : to;
		st.captured = board_[cap_sq];
		remove_piece(st.captured, cap_sq);
	}

	if (move.is_promotion()) {
		remove_piece(piece, from);
		put_piece(us, move.promotion_type(), to);
	} else
		move_piece(piece, from, to);

	if (move.flags() == KING_CASTLE) {
		move_piece(make_piece(us, ROOK), Square(to + 1), Square(to - 1));
	} else if (move.flags() == QUEEN_CASTLE) {
		move_piece(make_piece(us, ROOK), Square(to - 2), Square(to + 1));
	} else if (move.flags() == DOUBLE_PUSH && (pawn_attacks(us, behind) & pieces(Color(us ^ 1), PAWN))) {
		ep_square_ = behind;
		hash_ ^= ZOBRIST.ep[behind % 8];
	}

	hash_ ^= ZOBRIST.castling[castling_];
	castling_ &= CASTLING_MASK[from] & CASTLING_MASK[to];
	hash_ ^= ZOBRIST.castling[castling_];

	assert(is_consistent());
}

void Position::unmake_move(Move move) {
	assert(ply_ > 0);
	Square from = move.from();
	Square to = move.to();
	side_to_move_ = Color(side_to_move_ ^ 1);
	const Color us = side_to_move_;

	if (side_to_move_ == BLACK)
		--fullmove_;

	const StateInfo& st = history_[--ply_];

	const int piece = board_[to];
	Square behind = static_cast<Square>(to + ((us == WHITE) ? -8 : 8));

	if (move.flags() == KING_CASTLE)
		move_piece(make_piece(us, ROOK), Square(to - 1), Square(to + 1));
	else if (move.flags() == QUEEN_CASTLE)
		move_piece(make_piece(us, ROOK), Square(to + 1), Square(to - 2));

	if (move.is_promotion()) {
		remove_piece(piece, to);
		put_piece(make_piece(us, PAWN), from);
	} else
		move_piece(piece, to, from);

	if (st.captured != EMPTY) {
		const Square cap_sq = (move.flags() == EN_PASSANT) ? behind : to;
		put_piece(st.captured, cap_sq);
	}

	castling_ = st.castling;
	ep_square_ = st.ep_square;
	halfmove_ = st.halfmove;
	hash_ = st.hash;

	assert(is_consistent());
}

void Position::make_null_move() {
	StateInfo& st = history_[ply_++];
	st.castling = castling_;
	st.ep_square = ep_square_;
	st.halfmove = halfmove_;
	st.captured = EMPTY;
	st.hash = hash_;

	if (ep_square_ != NO_SQUARE)
		hash_ ^= ZOBRIST.ep[ep_square_ % 8];
	ep_square_ = NO_SQUARE;

	halfmove_ = 0;
	side_to_move_ = Color(side_to_move_ ^ 1);
	hash_ ^= ZOBRIST.side;
}

void Position::unmake_null_move() {
	const StateInfo& st = history_[--ply_];
	side_to_move_ = Color(side_to_move_ ^ 1);
	ep_square_ = st.ep_square;
	halfmove_ = st.halfmove;
	hash_ = st.hash;
}