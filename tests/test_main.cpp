#include "attacks.h"
#include "test.h"

#include <cstdio>

// Runs one suite of CHECKs, then prints its status line and its failures.
static void run_suite(const char* name, void (*suite)()) {
	const int checks_before = test_checks;
	const int failures_before = test_failures;
	test_message_count = 0;

	suite();

	const int checks = test_checks - checks_before;
	const int failures = test_failures - failures_before;

	if (failures == 0) {
		std::printf("  %s✓%s %-12s (%d checks)\n", GREEN, RESET, name, checks);
	} else {
		std::printf("  %s✗%s %-12s (%d checks), %s%d failure%s%s\n", RED, RESET, name, checks, RED, failures,
		            failures > 1 ? "s" : "", RESET);
		for (int i = 0; i < test_message_count; ++i)
			std::printf("      %s%s%s\n", RED, test_messages[i], RESET);
	}
}

int main() {
	std::printf("\n");

	init_attacks();
	run_suite("test_position", test_position);
	run_suite("test_attacks", test_attacks);
	run_suite("test_movegen", test_movegen);
	run_suite("test_makemove", test_makemove);
	run_suite("test_perft", test_perft);
	run_suite("test_zobrist", test_zobrist);
	run_suite("test_uci", test_uci);
	run_suite("test_eval", test_eval);
	run_suite("test_search", test_search);

	std::printf("\n");
	if (test_failures == 0) {
		std::printf("  %s%sAll tests passed: %d checks.%s\n\n", BOLD, GREEN, test_checks, RESET);
	} else {
		std::printf("  %s%s%d failure%s out of %d checks.%s\n\n", BOLD, RED, test_failures,
		            test_failures > 1 ? "s" : "", test_checks, RESET);
	}
	return test_failures != 0;
}