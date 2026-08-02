#pragma once

#include <iostream>
#include <utility>

enum UncoloredPiece {
    NO_PIECE=0,
    PAWN=1,
    KNIGHT,
    BISHOP,
    ROOK,
    QUEEN,
    KING,
};

//Piece representation
//Piece/8 => color
//Piece%8 => type
enum Piece {
    EMPTY=0,
    WPAWN=1,
    WKNIGHT,
    WBISHOP,
    WROOK,
    WQUEEN,
    WKING,
    BPAWN=9,
    BKNIGHT,
    BBISHOP,
    BROOK,
    BQUEEN,
    BKING
};

//Color
enum Color {
    WHITE=0,
    BLACK=1
};

inline Color flipColor(Color curColor){
    return (curColor==WHITE?BLACK:WHITE);
}

//Surprise!
//a1=0, b1=1, ..., h8=63
//Files 0-7 (a-h), ranks 0-7 (1-8)
constexpr int BOARD_SIZE=64;

inline int getFile(int n){
    return n%8;
}

inline int getRank(int n){
    return n/8;
}

//actually returns algebraic notation
inline std::string numberToAlgebraic(int n){
    std::string res="";
    res+=('a'+getFile(n));
    res+=('1'+getRank(n));
    return res;
}

//rank and file 0 indexed
inline int algebraicToNumber(int file,int rank){
    return file+rank*8;
}