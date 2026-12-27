#include "nnue.h"
#include "board.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iostream>

#if defined(__AVX512VNNI__) && defined(__AVX512BW__)
#include <immintrin.h>
#define NNUE_USE_VNNI 1
#endif

namespace NNUE {

namespace {

constexpr char MAGIC[8] = {'N', 'N', 'U', 'E', 'I', '8', '1', '6'};
constexpr uint32_t FORMAT_VERSION = 1;

struct Network {
    std::vector<int16_t> ftWeights;                     // [FEATURE_SIZE][L1_SIZE], scale 255 * 2^ftShift
    alignas(64) int16_t ftBiases[L1_SIZE];
    int ftShift = 0;
    alignas(64) int8_t l1Weights[L2_SIZE][2 * L1_SIZE]; // [out][in], per-row scale s_o = 127/max|row|
    int32_t l1Biases[L2_SIZE];                          // round(b * 255 * s_o)
    float l1Dequant[L2_SIZE];                           // 1 / s_o: (sum + bias) * this = activation in 0..255 units
    alignas(64) int8_t l2Weights[L3_SIZE][L2_SIZE];
    int32_t l2Biases[L3_SIZE];
    float l2Dequant[L3_SIZE];
    alignas(64) int8_t outWeights[L3_SIZE];
    int32_t outBias;
    float outDequant;                                   // 1 / (255 * s): (sum + bias) * this = logit
};

Network net;
bool loaded = false;

// Converts the output logit back to centipawns: label = 1/(1+10^(-cp/400)).
const float LOGIT_TO_CP = 400.0f / std::log(10.0f);
constexpr int EVAL_LIMIT = 10000; // stay well clear of mate scores

inline int pieceColor(int piece) { return piece / 8; }
inline int pieceType(int piece) { return piece % 8; } // 1=P .. 6=K

// Same indexing as util.halfkp_batch_indices: black's view flips ranks (sq ^ 56),
// own pieces are 0-4 (P N B R Q), opponent's 5-9.
inline int featureIndex(int perspective, int kingSq, int piece, int sq) {
    int idx = (pieceType(piece) - 1) + (pieceColor(piece) == perspective ? 0 : 5);
    if (perspective == BLACK) {
        kingSq ^= 56;
        sq ^= 56;
    }
    return kingSq * 640 + idx * 64 + sq;
}

inline void addFeature(int32_t* acc, int f) {
    const int16_t* w = &net.ftWeights[static_cast<size_t>(f) * L1_SIZE];
    for (int i = 0; i < L1_SIZE; i++) acc[i] += w[i];
}

inline void subFeature(int32_t* acc, int f) {
    const int16_t* w = &net.ftWeights[static_cast<size_t>(f) * L1_SIZE];
    for (int i = 0; i < L1_SIZE; i++) acc[i] -= w[i];
}

inline int kingSquare(const Board& board, int color) {
    uint64_t bb = board.boardPieces[color == WHITE ? WKING : BKING];
    return bb ? __builtin_ctzll(bb) : 0;
}

void refresh(const Board& board, int perspective, int32_t* acc) {
    for (int i = 0; i < L1_SIZE; i++) acc[i] = net.ftBiases[i];
    int ksq = kingSquare(board, perspective);
    for (int piece : {WPAWN, WKNIGHT, WBISHOP, WROOK, WQUEEN, BPAWN, BKNIGHT, BBISHOP, BROOK, BQUEEN}) {
        uint64_t bb = board.boardPieces[piece];
        while (bb) {
            int sq = __builtin_ctzll(bb);
            bb &= bb - 1;
            addFeature(acc, featureIndex(perspective, ksq, piece, sq));
        }
    }
}

// Dot product of 512 uint8 activations with one int8 weight row.
inline int32_t dot512(const uint8_t* x, const int8_t* w) {
#ifdef NNUE_USE_VNNI
    __m512i s = _mm512_setzero_si512();
    for (int c = 0; c < 2 * L1_SIZE; c += 64) {
        __m512i a = _mm512_load_si512(reinterpret_cast<const void*>(x + c));
        __m512i b = _mm512_load_si512(reinterpret_cast<const void*>(w + c));
        s = _mm512_dpbusd_epi32(s, a, b); // 64 u8*s8 products, summed in groups of 4 into 16 int32s
    }
    return _mm512_reduce_add_epi32(s);
#else
    int32_t s = 0;
    for (int i = 0; i < 2 * L1_SIZE; i++) s += static_cast<int32_t>(x[i]) * w[i];
    return s;
#endif
}

inline uint8_t toActivation(int32_t sumWithBias, float dequant) {
    long v = std::lrintf(static_cast<float>(sumWithBias) * dequant);
    return static_cast<uint8_t>(std::clamp(v, 0L, 255L));
}

int forward(const int32_t* stmAcc, const int32_t* nstmAcc) {
    alignas(64) uint8_t x[2 * L1_SIZE];
    const int shift = net.ftShift;
    const int32_t half = shift > 0 ? (1 << (shift - 1)) : 0;
    for (int i = 0; i < L1_SIZE; i++) {
        x[i] = static_cast<uint8_t>(std::clamp((stmAcc[i] + half) >> shift, 0, 255));
        x[L1_SIZE + i] = static_cast<uint8_t>(std::clamp((nstmAcc[i] + half) >> shift, 0, 255));
    }
    alignas(64) uint8_t h1[L2_SIZE];
    for (int o = 0; o < L2_SIZE; o++) {
        h1[o] = toActivation(dot512(x, net.l1Weights[o]) + net.l1Biases[o], net.l1Dequant[o]);
    }
    alignas(64) uint8_t h2[L3_SIZE];
    for (int o = 0; o < L3_SIZE; o++) {
        int32_t s = 0;
        for (int i = 0; i < L2_SIZE; i++) s += static_cast<int32_t>(h1[i]) * net.l2Weights[o][i];
        h2[o] = toActivation(s + net.l2Biases[o], net.l2Dequant[o]);
    }
    int32_t s = 0;
    for (int i = 0; i < L3_SIZE; i++) s += static_cast<int32_t>(h2[i]) * net.outWeights[i];
    float logit = static_cast<float>(s + net.outBias) * net.outDequant;

    float cp = logit * LOGIT_TO_CP;
    return std::clamp(static_cast<int>(std::lround(cp)), -EVAL_LIMIT, EVAL_LIMIT);
}

template <typename T>
bool readArray(std::ifstream& f, T* dst, size_t count) {
    f.read(reinterpret_cast<char*>(dst), static_cast<std::streamsize>(count * sizeof(T)));
    return static_cast<bool>(f);
}

} // namespace

bool loadWeights(const std::string& path, std::string* error) {
    auto fail = [&](const std::string& msg) {
        if (error) *error = msg;
        return false;
    };
    std::ifstream f(path, std::ios::binary);
    if (!f) return fail("cannot open " + path);

    char magic[8];
    uint32_t header[6]; // version, features, l1, l2, l3, ftShift
    if (!readArray(f, magic, 8) || std::memcmp(magic, MAGIC, 8) != 0)
        return fail(path + " is not an integer NNUE file (export it with export_int.py)");
    if (!readArray(f, header, 6)) return fail("truncated header");
    if (header[0] != FORMAT_VERSION) return fail("unsupported format version " + std::to_string(header[0]));
    if (header[1] != FEATURE_SIZE || header[2] != L1_SIZE || header[3] != L2_SIZE || header[4] != L3_SIZE)
        return fail("network shape in file does not match this engine build");
    if (header[5] > 16) return fail("bad feature-transformer shift");

    Network n;
    n.ftShift = static_cast<int>(header[5]);
    n.ftWeights.resize(static_cast<size_t>(FEATURE_SIZE) * L1_SIZE);
    bool ok = readArray(f, n.ftWeights.data(), n.ftWeights.size())
           && readArray(f, n.ftBiases, L1_SIZE)
           && readArray(f, &n.l1Weights[0][0], L2_SIZE * 2 * L1_SIZE)
           && readArray(f, n.l1Biases, L2_SIZE)
           && readArray(f, n.l1Dequant, L2_SIZE)
           && readArray(f, &n.l2Weights[0][0], L3_SIZE * L2_SIZE)
           && readArray(f, n.l2Biases, L3_SIZE)
           && readArray(f, n.l2Dequant, L3_SIZE)
           && readArray(f, n.outWeights, L3_SIZE)
           && readArray(f, &n.outBias, 1)
           && readArray(f, &n.outDequant, 1);
    if (!ok) return fail("truncated weights");
    if (f.peek() != std::ifstream::traits_type::eof()) return fail("trailing data after weights");

    net = std::move(n);
    loaded = true;
    return true;
}

bool isLoaded() { return loaded; }

AccumulatorStack::AccumulatorStack() : entries(1100) { reset(); }

void AccumulatorStack::reset() {
    top = 0;
    entries[0].computed[WHITE] = entries[0].computed[BLACK] = false;
    entries[0].kingMoved[WHITE] = entries[0].kingMoved[BLACK] = false;
    entries[0].numRemoved = entries[0].numAdded = 0;
}

StackEntry& AccumulatorStack::push() {
    if (++top >= static_cast<int>(entries.size())) entries.resize(entries.size() * 2);
    StackEntry& e = entries[top];
    e.computed[WHITE] = e.computed[BLACK] = false;
    e.kingMoved[WHITE] = e.kingMoved[BLACK] = false;
    e.numRemoved = e.numAdded = 0;
    return e;
}

void AccumulatorStack::pop() {
    if (top > 0) top--;
}

// Brings entries[top].acc[perspective] up to date: walk back to the last computed
// entry and replay the dirty pieces forward, or refresh if that side's king moved.
void AccumulatorStack::update(const Board& board, int perspective) {
    if (entries[top].computed[perspective]) return;

    int j = top;
    while (j > 0 && !entries[j].computed[perspective] && !entries[j].kingMoved[perspective]) j--;

    if (!entries[j].computed[perspective]) {
        refresh(board, perspective, entries[top].acc[perspective]);
        entries[top].computed[perspective] = true;
        return;
    }

    int ksq = kingSquare(board, perspective); // unchanged since entry j
    for (int k = j + 1; k <= top; k++) {
        StackEntry& e = entries[k];
        int32_t* acc = e.acc[perspective];
        std::memcpy(acc, entries[k - 1].acc[perspective], sizeof(int32_t) * L1_SIZE);
        for (int r = 0; r < e.numRemoved; r++) {
            if (pieceType(e.removed[r].piece) != KING)
                subFeature(acc, featureIndex(perspective, ksq, e.removed[r].piece, e.removed[r].sq));
        }
        for (int a = 0; a < e.numAdded; a++) {
            if (pieceType(e.added[a].piece) != KING)
                addFeature(acc, featureIndex(perspective, ksq, e.added[a].piece, e.added[a].sq));
        }
        e.computed[perspective] = true;
    }
}

int AccumulatorStack::evaluate(const Board& board) {
    update(board, WHITE);
    update(board, BLACK);
    int stm = board.sideToMove;
    int eval = forward(entries[top].acc[stm], entries[top].acc[stm ^ 1]);

#ifdef NNUE_CHECK
    // Integer accumulators: incremental and refreshed must agree exactly.
    int fresh = evaluateFromScratch(board);
    if (fresh != eval) {
        std::cerr << "NNUE_CHECK: incremental " << eval << " != refresh " << fresh << std::endl;
        std::abort();
    }
#endif
    return eval;
}

int AccumulatorStack::evaluateFromScratch(const Board& board) const {
    alignas(64) int32_t acc[2][L1_SIZE];
    refresh(board, WHITE, acc[WHITE]);
    refresh(board, BLACK, acc[BLACK]);
    int stm = board.sideToMove;
    return forward(acc[stm], acc[stm ^ 1]);
}

} // namespace NNUE
