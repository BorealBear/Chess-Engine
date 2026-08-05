#include "zobrist.h"
#include <random>

namespace Zobrist{
    uint64_t pieceKeys[16][64];
    uint64_t sideToMoveKey;
    uint64_t castlingKeys[16];
    uint64_t enPassantKeys[64];

    void init(){
        //Fixed seed for now
        std::mt19937_64 rng(0); 
        std::uniform_int_distribution<uint64_t> dist;

        for(int p=0;p<16;p++){
            for(int sq=0;sq<64;sq++){
                pieceKeys[p][sq]=dist(rng);
            }
        }

        sideToMoveKey=dist(rng);

        for(int i=0;i<16;i++){
            castlingKeys[i]=dist(rng);
        }

        for (int sq=0;sq<64;sq++){
            enPassantKeys[sq]=dist(rng);
        }
    }
}