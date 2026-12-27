#include "evaluator.h"
#include <algorithm>

// ---------------------------------------------------------------------------
// Helpers for Piece extraction based on constants.h
// Piece / 8 -> Color (WHITE = 0, BLACK = 1)
// Piece % 8 -> UncoloredPiece (NO_PIECE=0, PAWN=1, KNIGHT=2, BISHOP=3, ROOK=4, QUEEN=5, KING=6)
// ---------------------------------------------------------------------------
inline Color getPieceColor(Piece p) {
    return static_cast<Color>(p / 8);
}

inline UncoloredPiece getUncoloredPiece(Piece p) {
    return static_cast<UncoloredPiece>(p % 8);
}

// Piece material values indexed by UncoloredPiece
static constexpr int PIECE_VALUES[7] = {
    0,      // NO_PIECE
    100,    // PAWN
    320,    // KNIGHT
    330,    // BISHOP
    500,    // ROOK
    900,    // QUEEN
    20000   // KING
};

// ---------------------------------------------------------------------------
// Piece-Square Tables (White perspective, A1 = index 0)
// ---------------------------------------------------------------------------
static const int PAWN_TABLE[64] = {
     0,  0,  0,  0,  0,  0,  0,  0,
    50, 50, 50, 50, 50, 50, 50, 50,
    10, 10, 20, 30, 30, 20, 10, 10,
     5,  5, 10, 25, 25, 10,  5,  5,
     0,  0,  0, 20, 20,  0,  0,  0,
     5, -5,-10,  0,  0,-10, -5,  5,
     5, 10, 10,-20,-20, 10, 10,  5,
     0,  0,  0,  0,  0,  0,  0,  0
};

static const int KNIGHT_TABLE[64] = {
   -50,-40,-30,-30,-30,-30,-40,-50,
   -40,-20,  0,  0,  0,  0,-20,-40,
   -30,  0, 10, 15, 15, 10,  0,-30,
   -30,  5, 15, 20, 20, 15,  5,-30,
   -30,  0, 15, 20, 20, 15,  0,-30,
   -30,  5, 10, 15, 15, 10,  5,-30,
   -40,-20,  0,  5,  5,  0,-20,-40,
   -50,-40,-30,-30,-30,-30,-40,-50
};

static const int BISHOP_TABLE[64] = {
   -20,-10,-10,-10,-10,-10,-10,-20,
   -10,  0,  0,  0,  0,  0,  0,-10,
   -10,  0,  5, 10, 10,  5,  0,-10,
   -10,  5,  5, 10, 10,  5,  5,-10,
   -10,  0, 10, 10, 10, 10,  0,-10,
   -10, 10, 10, 10, 10, 10, 10,-10,
   -10,  5,  0,  0,  0,  0,  5,-10,
   -20,-10,-10,-10,-10,-10,-10,-20
};

static const int KING_TABLE[64] = {
   -30,-40,-40,-50,-50,-40,-40,-30,
   -30,-40,-40,-50,-50,-40,-40,-30,
   -30,-40,-40,-50,-50,-40,-40,-30,
   -30,-40,-40,-50,-50,-40,-40,-30,
   -20,-30,-30,-40,-40,-30,-30,-20,
   -10,-20,-20,-20,-20,-20,-20,-10,
    20, 20,  0,  0,  0,  0, 20, 20,
    20, 30, 10,  0,  0, 10, 30, 20
};

inline int flipSquare(int sq) {
    return sq ^ 56; // Vertical flip
}

static int getPieceSquareBonus(UncoloredPiece piece, int sq, Color color) {
    int targetSq = (color == WHITE) ? sq : flipSquare(sq);

    switch (piece) {
        case PAWN:   return PAWN_TABLE[targetSq];
        case KNIGHT: return KNIGHT_TABLE[targetSq];
        case BISHOP: return BISHOP_TABLE[targetSq];
        case KING:   return KING_TABLE[targetSq];
        default:     return 0;
    }
}

//Handcrafted (aka gpt generated here whoops)
int ClassicalEvaluator::evaluate(const Board& board) {
    int whiteScore = 0;
    int blackScore = 0;

    for (int sq = 0; sq < BOARD_SIZE; ++sq) {
        Piece piece = board.getPiece(sq);
        
        // Use EMPTY instead of NO_PIECE_FULL
        if (piece == EMPTY) continue;

        UncoloredPiece uncolored = getUncoloredPiece(piece);
        Color color = getPieceColor(piece);

        int score = PIECE_VALUES[uncolored] + getPieceSquareBonus(uncolored, sq, color);

        if (color == WHITE) {
            whiteScore += score;
        } else {
            blackScore += score;
        }
    }

    int eval = whiteScore - blackScore;
    return (board.sideToMove == WHITE) ? eval : -eval;
}

//NNUE for future
bool NnueEvaluator::loadWeights(const std::string& weightsFile,std::string* error){
    return NNUE::loadWeights(weightsFile,error);
}

int NnueEvaluator::evaluate(const Board& board){
    return board.nnueStack.evaluate(board);
}
