#include "attacks.h"
#include "perft.h"
#include <cstdlib>

int main(int argc, char* argv[]) {
	const int depth = (argc > 1) ? std::atoi(argv[1]) : 5;
	init_attacks();
	return perft_suite("tests/perft.epd", depth, true) == 0 ? 0 : 1;
}