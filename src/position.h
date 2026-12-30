#pragma once

#include "move.h"
#include "types.h"
#include "zobrist.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstring>
#include <string>

struct StateInfo {
	uint8_t castling;
	Square ep_square;
	uint8_t halfmove;
	uint8_t captured = EMPTY;
	uint64_t hash;
};

class Position {
  public:
	Position() {
		std::memset(board_, EMPTY, sizeof(board_));
		hash_ = compute_hash();
	}

	Bitboard pieces(PieceType type) const { return pieces_[type]; }
	Bitboard pieces(Color color, PieceType type) const { return pieces_[type] & colors_[color]; }
	Bitboard colors(Color color) const { return colors_[color]; }
	int piece_on(Square sq) const { return board_[sq]; }
	Color side_to_move() const { return side_to_move_; }
	Square ep_square() const { return ep_square_; }
	uint64_t hash() const { return hash_; }
	uint8_t castling() const { return castling_; }
	uint8_t halfmove() const { return halfmove_; }
	uint16_t fullmove() const { return fullmove_; }
	Bitboard occupied() const { return colors_[WHITE] | colors_[BLACK]; }

	bool set_fen(const std::string& fen, std::string* error = nullptr);
	std::string fen() const;
	bool is_consistent() const;
	void display() const;
	Bitboard attackers_to(Square square, Bitboard occ) const;
	bool is_square_attacked(Square square, Color by) const;
	uint64_t compute_hash() const;

	void put_piece(int piece, int square) {
		assert(board_[square] == EMPTY);
		pieces_[piece_type(piece)] |= sq_bb(square);
		colors_[piece_color(piece)] |= sq_bb(square);
		board_[square] = piece;
		hash_ ^= ZOBRIST.pieces[piece][square];
	}

	void put_piece(Color color, PieceType type, int square) { put_piece(make_piece(color, type), square); }

	void remove_piece(int piece, int square) {
		assert(board_[square] == piece);
		pieces_[piece_type(piece)] ^= sq_bb(square);
		colors_[piece_color(piece)] ^= sq_bb(square);
		board_[square] = EMPTY;
		hash_ ^= ZOBRIST.pieces[piece][square];
	}

	void remove_piece(Color color, PieceType type, int square) { remove_piece(make_piece(color, type), square); }

	void move_piece(int piece, int from, int to) {
		assert(board_[from] == piece && board_[to] == EMPTY);
		Bitboard fromto = sq_bb(from) | sq_bb(to);
		pieces_[piece_type(piece)] ^= fromto;
		colors_[piece_color(piece)] ^= fromto;
		board_[from] = EMPTY;
		board_[to] = piece;

		hash_ ^= ZOBRIST.pieces[piece][from] ^ ZOBRIST.pieces[piece][to];
	}

	void move_piece(Color color, PieceType type, int from, int to) { move_piece(make_piece(color, type), from, to); }
	void make_move(Move move);
	void unmake_move(Move move);

	inline Square king_square(Color c) const { return Square(__builtin_ctzll(pieces(c, KING))); }

	// Check if the current side to move is in check
	inline bool in_check() {
		const Color them = Color(side_to_move_ ^ 1);
		return is_square_attacked(king_square(side_to_move()), them);
	}

	// Check if the current side to move's king is left in check after a move
	inline bool king_left_in_check() {
		const Color mover = Color(side_to_move_ ^ 1);
		return is_square_attacked(king_square(mover), side_to_move_);
	}

	bool is_draw() const {
		if (halfmove_ >= 100)
			return true; // 50-move rule
		const int limit = std::min(ply_, static_cast<int>(halfmove_));
		for (int i = 4; i <= limit; i += 2)
			if (history_[ply_ - i].hash == hash_)
				return true; // repetition
		return false;
	}

	void make_null_move();
	void unmake_null_move();

	bool has_pieces(Color c) const { return (colors(c) & ~(pieces(PAWN) | pieces(KING))) != 0; }

  private:
	Bitboard pieces_[6] = {};
	Bitboard colors_[2] = {};
	uint8_t board_[64]; // 0xFF = empty, otherwise piece code (color << 3 | type)

	Color side_to_move_ = WHITE;
	uint8_t castling_ = 0;         // WHITE_OO, WHITE_OOO, BLACK_OO, BLACK_OOO
	Square ep_square_ = NO_SQUARE; // en passant square
	uint8_t halfmove_ = 0;         // 50 moves rule
	uint16_t fullmove_ = 1;        // move number
	uint64_t hash_ = 0;            // zobrist hash

	static constexpr int MAX_PLY = 1024;
	std::array<StateInfo, MAX_PLY> history_;
	int ply_ = 0;
};