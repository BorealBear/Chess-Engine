#pragma once

#include <cstdint>
#include <vector>
#include "constants.h"
#include "move.h"
#include "nnue.h"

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
    uint64_t key;

    uint64_t keyHistory[1024]; 
    int gamePly=0;
    //Pawn move, castle, capture
    int lastIrreversiblePly=0;

    struct GameState{
        int enPassant;
        int castleRights;
        int halfmoveCount;
        Piece captured;
        uint64_t key;
        int lastIrreversiblePly;
    };
    std::vector<GameState> gameHistory;
    mutable NNUE::AccumulatorStack nnueStack;

    void clearBoard();
    uint64_t getKey() const;
    Piece getPiece(int n) const;
    void recomputeOccupancies();
    bool makeMove(Move move);
    void undoMove(Move move);

    bool isSquareAttacked(int sq,Color attackingColor);
    bool isKingInCheck(Color kingColor);

    void generateZobristKey();

    bool isRepetition() const;
};
