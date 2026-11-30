#include "perft.h"
#include "movegen.h"
#include <fstream>
#include <sstream>
#include <string>

uint64_t perft(Position& pos, int depth) {
	if (depth == 0)
		return 1;

	MoveList moves;
	generate_moves(pos, moves);
	uint64_t nodes = 0;
	for (Move move : moves) {
		pos.make_move(move);
		if (!pos.king_left_in_check())
			nodes += perft(pos, depth - 1);
		pos.unmake_move(move);
	}
	return nodes;
}

int perft_suite(const std::string& path, int max_depth, bool verbose) {
	std::ifstream file(path);
	if (!file.is_open()) {
		std::printf("cannot open %s\n", path.c_str());
		return 1;
	}

	int failures = 0;
	std::string line;
	while (std::getline(file, line)) {
		if (line.empty() || line[0] == '#')
			continue;

		std::istringstream iss(line);
		std::string fen;
		std::getline(iss, fen, ';');

		std::string field;
		while (std::getline(iss, field, ';')) {
			std::istringstream fs(field);
			char d;
			int depth;
			uint64_t expected;
			fs >> d >> depth >> expected;
			if (depth > max_depth)
				continue;

			Position pos;
			pos.set_fen(fen);
			const uint64_t nodes = perft(pos, depth);
			if (nodes != expected) {
				++failures;
				std::printf("FAIL %s depth %d: %llu, expected %llu\n", fen.c_str(), depth,
				            static_cast<unsigned long long>(nodes), static_cast<unsigned long long>(expected));
			} else if (verbose) {
				std::printf("ok   %s depth %d: %llu\n", fen.c_str(), depth, static_cast<unsigned long long>(nodes));
			}
		}
	}
	return failures;
}