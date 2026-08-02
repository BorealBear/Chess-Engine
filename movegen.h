#pragma once

#include "board.h"
#include "move.h"

//The max num of legal moves in any pos is 218
constexpr int MAX_MOVES=256;

//Takes a Board reference, an array reference, and returns the total legal move count (and populates the array ofc)
int generateLegalMoves(Board& board, Move(&moveArray)[MAX_MOVES]);
