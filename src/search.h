#pragma once

#include "move.h"
#include "position.h"
#include "uci.h"

Move search(Position& pos, const SearchLimits& limits);