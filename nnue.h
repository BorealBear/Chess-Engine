#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct Board;

// Integer HalfKP NNUE: 40960 -> 256 (x2 perspectives) -> 32 -> 32 -> 1
// Quantized from train.py's float net by export_int.py (no weight is clipped):
// int16 feature transformer with int32 accumulators, int8 per-neuron-scaled hidden
// layers, uint8 (0..255) activations. Output is the side-to-move logit -> centipawns.
namespace NNUE {

constexpr int FEATURE_SIZE = 40960; // 64 king squares * 10 piece types * 64 squares
constexpr int L1_SIZE = 256;
constexpr int L2_SIZE = 32;
constexpr int L3_SIZE = 32;

// Loads a file written by NNUE-TRAINER/export_int.py. Returns false (and
// leaves any previously loaded net in place) if the file is missing or malformed.
bool loadWeights(const std::string& path, std::string* error = nullptr);
bool isLoaded();

// A piece that left or entered a square during one move.
struct DirtyPiece {
    int piece; // Piece enum from constants.h
    int sq;
};

struct StackEntry {
    alignas(64) int32_t acc[2][L1_SIZE]; // [perspective][neuron], before ClippedReLU
    bool computed[2];
    bool kingMoved[2];                  // that side's king moved: its perspective needs a refresh
    int numRemoved, numAdded;
    DirtyPiece removed[3], added[3];
};

// One entry per ply: makeMove pushes the move's changes, undoMove pops.
// Accumulators are only computed when a position is evaluated (lazily), since
// move generation makes and unmakes every pseudo-legal move.
class AccumulatorStack {
    public:
        AccumulatorStack();
        void reset();                 // root position changed (loadFEN / clearBoard)
        StackEntry& push();           // caller fills the dirty pieces
        void pop();

        // Side-to-move eval in centipawns.
        int evaluate(const Board& board);
        // Same, from a full recompute (ignores the stack); for testing.
        int evaluateFromScratch(const Board& board) const;

    private:
        std::vector<StackEntry> entries;
        int top = 0;

        void update(const Board& board, int perspective);
};

} // namespace NNUE
