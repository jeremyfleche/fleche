#include "attacks.h"
#include "perft.h"
#include "position.h"

int main() {
	init_attacks();
	Position pos;
	std::string fen = "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq -";
	pos.set_fen(fen);
	uint64_t nodes = perft(pos, 0);
	printf("nodes : %ld\n", nodes);
	return 0;
}
