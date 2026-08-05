#pragma once

#include "constants.h"

//leftmost bit (four bits) is 1 for promote
enum Flag {
    QUIET=0,
    DOUBLE_PAWN_PUSH,
    CASTLE_KING,
    CASTLE_QUEEN,
    CAPTURE,
    EN_PASSANT,
    PROMOTE_KNIGHT=8,
    PROMOTE_BISHOP,
    PROMOTE_ROOK,
    PROMOTE_QUEEN,
    PROMOTE_KNIGHT_CAPTURE,
    PROMOTE_BISHOP_CAPTURE,
    PROMOTE_ROOK_CAPTURE,
    PROMOTE_QUEEN_CAPTURE
};

struct Move {
    uint16_t value;

    Move() : value(0){}

    Move(int n) : value(n){}

    //flag+from+to
    Move(int fromSquare,int toSquare,int flag){
        value=(flag<<12)|(fromSquare<<6)|(toSquare);
    }

    int getFrom() const{
        return ((value>>6)&(0x3F));
    }

    int getTo() const{
        return (value&(0x3F));
    }

    int getFlag() const{
        return ((value>>12)&(0xF));
    }

    bool isQuiet() const{
        return getFlag()==0;
    }
    
    bool isCastle() const{
        return (getFlag()==CASTLE_KING || getFlag()==CASTLE_QUEEN);
    }

    bool isCapture() const{
        return (getFlag()&(0x7))>=4;
    }

    bool isPromotion() const{
        return ((getFlag()>>3)&1);
    }

    //Returns empty if not promotion
    UncoloredPiece getPromotedPiece() const{
        if(!isPromotion()){
            return NO_PIECE;
        }
        return static_cast<UncoloredPiece>((getFlag()&(0x3))+2);
    }

    bool operator==(const Move& other) const{
        return value==other.value;
    }

    bool operator!=(const Move& other) const{
        return !(value==other.value);
    }
};