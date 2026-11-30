#pragma once
#include "position.h"

uint64_t perft(Position& pos, int depth);
int perft_suite(const std::string& path, int max_depth, bool verbose);