#include "perft.h"
#include "position.h"
#include "attacks.h"
#include "test.h"

void test_perft() {
	init_attacks();

	const char* env = std::getenv("PERFT_DEPTH");
	const int depth = env ? std::atoi(env) : 3;
	CHECK(perft_suite("tests/perft.epd", depth, false) == 0);
}