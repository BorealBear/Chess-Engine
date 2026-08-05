#pragma once
#include <cstdint>

namespace Zobrist{
    extern uint64_t pieceKeys[16][64]; //Uhh this is a bit troll bc my enum skips some numbers so some are NOT used
    extern uint64_t sideToMoveKey;
    extern uint64_t castlingKeys[16];   //Castling rights (4 bits -> 16 nums)
    extern uint64_t enPassantKeys[64]; //64 squares (most unused for simplicity)

    //Setup
    void init();
}