#include "attacks.h"
#include "uci.h"

int main() {
	init_attacks();
	std::setvbuf(stdout, nullptr, _IONBF, 0);
	uci_loop();
	return 0;
}
