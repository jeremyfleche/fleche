#pragma once

#include <array>
#include <cstdint>

struct ZobristKeys {
	std::array<std::array<uint64_t, 64>, 16> pieces;
	std::array<uint64_t, 16> castling;
	std::array<uint64_t, 8> ep;
	uint64_t side;
};

constexpr uint64_t xorshift64(uint64_t& state) {
	state ^= state << 13;
	state ^= state >> 7;
	state ^= state << 17;
	return state;
}

constexpr ZobristKeys init_zobrist() {
	ZobristKeys keys{};
	uint64_t state = 0x9E3779B97F4A7C15;

	for (auto& row : keys.pieces)
		for (auto& key : row)
			key = xorshift64(state);

	for (auto& key : keys.castling)
		key = xorshift64(state);

	for (auto& key : keys.ep)
		key = xorshift64(state);

	keys.side = xorshift64(state);

	return keys;
}

inline constexpr ZobristKeys ZOBRIST = init_zobrist();