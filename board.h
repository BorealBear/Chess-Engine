#pragma once

#include <cstdint>
#include <vector>
#include "constants.h"
#include "move.h"

struct Board{
    //indices 1-6 for white, 9-14 for black
    uint64_t boardPieces[15];

    uint64_t colorOccupancies[2];
    uint64_t totalOccupancies;

    Color sideToMove;

    Board();
    int enPassant;
    int castleRights;
    int halfmoveCount;
    int fullmoveTotal;

    struct GameState{
        int enPassant;
        int castleRights;
        int halfmoveCount;
        Piece captured;
    };
    std::vector<GameState> gameHistory;

    void clearBoard();
    Piece getPiece(int n);
    void recomputeOccupancies();
    bool makeMove(Move move);
    void undoMove(Move move);

    bool isSquareAttacked(int sq,Color attackingColor);
    bool isKingInCheck(Color kingColor);
};