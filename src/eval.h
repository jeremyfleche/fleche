#pragma once

#include "position.h"
#include <array>

inline constexpr std::array<int, 6> PIECE_VALUE = {100, 320, 330, 500, 900, 0};
constexpr int INF = 32000;
constexpr int MATE = 30000;

int evaluate(const Position& pos);