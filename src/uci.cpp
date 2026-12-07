#include "uci.h"
#include "movegen.h"
#include "search.h"
#include <iostream>

static const char* START_FEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

Move parse_move(const Position& pos, const std::string& text) {
	MoveList moves;
	generate_moves(pos, moves);
	for (Move& move : moves)
		if (move.to_uci() == text)
			return move;
	return Move();
}

void handle_position(Position& pos, std::istringstream& iss) {
	std::string token;
	iss >> token;
	if (token == "startpos")
		pos.set_fen(START_FEN);
	else if (token == "fen") {
		std::string fen, field;
		for (int i = 0; i < 6 && iss >> field; ++i) {
			if (i > 0)
				fen += ' ';
			fen += field;
		}
		pos.set_fen(fen);
	}

	iss >> token;
	if (token == "moves")
		while (iss >> token) {
			Move m = parse_move(pos, token);
			if (m == Move())
				break;
			pos.make_move(m);
		}
}

void handle_go(Position& pos, std::istringstream& iss) {
	SearchLimits sl;
	std::string token;
	long long wtime = -1, btime = -1, winc = 0, binc = 0;
	int movestogo = 0, depth = 0;
	while (iss >> token) {
		if (token == "wtime") {
			iss >> wtime;
			sl.time[WHITE] = wtime;
		} else if (token == "btime") {
			iss >> btime;
			sl.time[BLACK] = btime;
		} else if (token == "winc") {
			iss >> winc;
			sl.inc[WHITE] = winc;
		} else if (token == "binc") {
			iss >> binc;
			sl.inc[BLACK] = binc;
		} else if (token == "movestogo") {
			iss >> movestogo;
			sl.movestogo = movestogo;
		} else if (token == "depth") {
			iss >> depth;
			sl.depth = depth;
		} else
			continue;
	}

	Move best = search(pos, sl);
	std::cout << "bestmove " << ((best == Move()) ? "0000" : best.to_uci()) << "\n";
}

void uci_loop() {
	std::string line;
	Position pos;
	pos.set_fen(START_FEN);
	while (std::getline(std::cin, line)) {
		std::string command;
		std::istringstream iss(line);
		iss >> command;
		if (command == "uci")
			std::cout << "id name Fleche 0.0" << "\n" << "id author Jérémy Flèche" << "nuciok" << "\n";
		else if (command == "isready")
			std::cout << "readyok\n";
		else if (command == "ucinewgame")
			pos.set_fen(START_FEN);
		else if (command == "position")
			handle_position(pos, iss);
		else if (command == "go")
			handle_go(pos, iss);
		else if (command == "quit")
			return;
		else
			continue;
	}
}