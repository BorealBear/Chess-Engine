#include "board.h"

Board::Board(){
    clearBoard();
}

void Board::clearBoard(){
    for(int i=0;i<15;i++){
        boardPieces[i]=0ULL;
    }
    colorOccupancies[WHITE]=0ULL;
    colorOccupancies[BLACK]=0ULL;
    totalOccupancies=0ULL;
    sideToMove=WHITE;
    enPassant=-1;
    castleRights=0xF;
    halfmoveCount=0;
    fullmoveTotal=1;
    gameHistory.clear();
}

Piece Board::getPiece(int n){
    if((totalOccupancies>>n)&1){
        int begin=WPAWN;
        if((colorOccupancies[BLACK]>>n)&1){
            begin=BPAWN;
        }
        for(int i=begin;i<begin+6;i++){
            if((boardPieces[i]>>n)&1){
                return static_cast<Piece>(i);
            }
        }
    }
    return EMPTY;
}

void Board::recomputeOccupancies(){
    colorOccupancies[WHITE]=0ULL;
    colorOccupancies[BLACK]=0ULL;
    totalOccupancies=0ULL;
    for(int i=WPAWN;i<=WKING;i++){
        colorOccupancies[WHITE]|=boardPieces[i];
    }
    for(int i=BPAWN;i<=BKING;i++){
        colorOccupancies[BLACK]|=boardPieces[i];
    }
    totalOccupancies=colorOccupancies[WHITE]|colorOccupancies[BLACK];
}


//Doesn't check pins/attacks/anything like that
bool Board::makeMove(Move move){
    int from=move.getFrom();
    int to=move.getTo();
    Piece pieceFrom=getPiece(from);
    Piece pieceCaptured=getPiece(to);
    //logging
    GameState state;
    state.enPassant=enPassant;
    state.castleRights=castleRights;
    state.halfmoveCount=halfmoveCount;
    state.captured=pieceCaptured;
    gameHistory.push_back(state);

    if(move.isCapture()){
        if(move.getFlag()==EN_PASSANT){

            //check this
            int epFinalSq=(sideToMove==WHITE)?(to-8):(to+8);
            Piece epCapturedPawn=(sideToMove==WHITE)?BPAWN:WPAWN;
            boardPieces[epCapturedPawn]&=(~(1ULL<<epFinalSq));
        }else{
            boardPieces[pieceCaptured]&=(~(1ULL<<to));
        }
        //capture occured
        halfmoveCount=0;
    }else{
        halfmoveCount++;
    }

    boardPieces[pieceFrom]&=(~(1ULL<<from));
    if(move.isPromotion()){
        UncoloredPiece newPiece=move.getPromotedPiece();
        Piece newColoredPiece=static_cast<Piece>((8*sideToMove)+newPiece);
        boardPieces[newColoredPiece]|=(1ULL<<to);
    }else{
        boardPieces[pieceFrom]|=(1ULL<<to);
    }
    if(pieceFrom==WPAWN || pieceFrom==BPAWN){
        halfmoveCount=0;
        if(move.getFlag()!=DOUBLE_PAWN_PUSH){
            enPassant=-1;
        }else{
            if(sideToMove==WHITE){
                enPassant=from+8;
            }else{
                enPassant=from-8;
            }
        }
    }else{
        enPassant=-1;
    }

    if(move.isCastle()){
        if(move.getFlag()==CASTLE_KING){
            if(sideToMove==WHITE){
                boardPieces[WROOK]&=~(1ULL<<7);
                boardPieces[WROOK]|=(1ULL<<5);
            }else{
                boardPieces[BROOK]&=~(1ULL<<63);
                boardPieces[BROOK]|=(1ULL<<61);
            }
        }else{
            if(sideToMove==WHITE){
                boardPieces[WROOK]&=~(1ULL<<0);
                boardPieces[WROOK]|=(1ULL<<3);
            }else{
                boardPieces[BROOK]&=~(1ULL<<56);
                boardPieces[BROOK]|=(1ULL<<59);
            }
        }
    }

    if(pieceFrom==WKING){
        castleRights&=(~0x3);
    }else if(pieceFrom==BKING){
        castleRights&=(~0xC);
    }else if(pieceFrom==WROOK){
        if(from==0){
            castleRights&=(~0x2);
        }else if(from==7){
            castleRights&=(~0x1);
        }
    }else if(pieceFrom==BROOK){
        if(from==56){
            castleRights&=(~0x8);
        }else if(from==63){
            castleRights&=(~0x4);
        }
    }
    if(to==0){
        castleRights&=(~0x2);
    }else if(to==7){
        castleRights&=(~0x1);
    }else if(to==56){
        castleRights&=(~0x8);
    }else if(to==63){
        castleRights&=(~0x4);
    }
    recomputeOccupancies();

    //Update game timing
    if(sideToMove==BLACK){
        fullmoveTotal++;
    }
    sideToMove=flipColor(sideToMove);
    return true;
}

void Board::undoMove(Move move) {
    //Undo game timing
    sideToMove=flipColor(sideToMove);
    if (sideToMove==BLACK) {
        fullmoveTotal--;
    }

    //Get last state and restore it
    if(gameHistory.empty())return;
    GameState state=gameHistory.back();
    gameHistory.pop_back();
    enPassant=state.enPassant;
    castleRights=state.castleRights;
    halfmoveCount=state.halfmoveCount;


    int from=move.getFrom();
    int to=move.getTo();
    int flag=move.getFlag();

    Piece pieceOnToSquare=getPiece(to);

    //Undo the piece move
    if (move.isPromotion()) {
        //Put the pawn back if promotion
        boardPieces[pieceOnToSquare]&=~(1ULL<<to);
        Piece originalPawn=(sideToMove==WHITE)?WPAWN:BPAWN;
        boardPieces[originalPawn]|=(1ULL<<from);
    } else {
        //Just move it back
        boardPieces[pieceOnToSquare]&=~(1ULL<<to);
        boardPieces[pieceOnToSquare]|=(1ULL<<from);
    }

    //Add back piece if capture
    if (move.isCapture()) {
        if (flag==EN_PASSANT) {
            //Funny move
            int epCapturedSq=(sideToMove==WHITE)?(to-8):(to+8);
            Piece epPawn=(sideToMove==WHITE)?BPAWN:WPAWN;
            boardPieces[epPawn]|=(1ULL<<epCapturedSq);
        } else {
            //Standard piece
            boardPieces[state.captured]|=(1ULL<<to);
        }
    }

    //Undo castle
    if (move.isCastle()) {
        if (flag==CASTLE_KING) {
            if (sideToMove==WHITE) {
                boardPieces[WROOK]&=~(1ULL<<5); //f1
                boardPieces[WROOK]|=(1ULL<<7);  //h1
            } else {
                boardPieces[BROOK]&=~(1ULL<<61); //f8
                boardPieces[BROOK]|=(1ULL<<63);  //h8
            }
        } else { // CASTLE_QUEEN
            if (sideToMove==WHITE) {
                boardPieces[WROOK]&=~(1ULL<<3); //d1
                boardPieces[WROOK]|=(1ULL<<0);  //a1
            } else {
                boardPieces[BROOK]&=~(1ULL<<59); //d8
                boardPieces[BROOK]|=(1ULL<<56);  //a8
            }
        }
    }

    recomputeOccupancies();
}

bool Board::isSquareAttacked(int sq,Color attackingColor){
    int file=getFile(sq);
    int rank=getRank(sq);

    //Pawns
    Piece attackingPawn=(attackingColor==WHITE)?WPAWN:BPAWN;
    int pawnDir=(attackingColor==WHITE)?-1:1; // Reverse direction
    for(int fileOffset : {-1,1}){
        int pFile=file+fileOffset;
        int pRank=rank+pawnDir;
        if(pFile>=0 && pFile<8 && pRank>=0 && pRank<8){
            int pSq=algebraicToNumber(pFile,pRank);
            if((boardPieces[attackingPawn]>>pSq)&1)return true;
        }
    }

    //Knights
    Piece attackingKnight=(attackingColor==WHITE)?WKNIGHT:BKNIGHT;
    int knightOffsets[]={-17,-15,-10,-6,6,10,15,17};
    for(int offset : knightOffsets){
        int nSq=sq+offset;
        if(nSq>=0 && nSq<64 && std::abs(getFile(nSq)-file)<=2){
            if((boardPieces[attackingKnight]>>nSq)&1)return true;
        }
    }

    //King(s)
    Piece attackingKing=(attackingColor==WHITE)?WKING:BKING;
    int kingOffsets[]={-9,-8,-7,-1,1,7,8,9};
    for(int offset : kingOffsets){
        int kSq=sq+offset;
        if(kSq>=0 && kSq<64 && std::abs(getFile(kSq)-file)<=1){
            if((boardPieces[attackingKing]>>kSq)&1)return true;
        }
    }

    //Sliding pieces
    Piece attackingRook=(attackingColor==WHITE)?WROOK:BROOK;
    Piece attackingBishop=(attackingColor==WHITE)?WBISHOP:BBISHOP;
    Piece attackingQueen=(attackingColor==WHITE)?WQUEEN:BQUEEN;

    int fDirs[]={0,0,1,-1,1,1,-1,-1};
    int rDirs[]={1,-1,0,0,1,-1,1,-1};

    for(int d=0;d<8;d++){
        int cFile=file+fDirs[d];
        int cRank=rank+rDirs[d];

        while(cFile>=0 && cFile<8 && cRank>=0 && cRank<8) {
            int targetSq=algebraicToNumber(cFile,cRank);
            Piece pieceOnSq=getPiece(targetSq);

            if(pieceOnSq!=EMPTY){
                if(d<4){ //Rook/queen
                    if (pieceOnSq==attackingRook || pieceOnSq==attackingQueen)return true;
                }else{ //Bishop/queen
                    if(pieceOnSq==attackingBishop || pieceOnSq==attackingQueen)return true;
                }
                break; //RIP there is something in the way
            }

            cFile+=fDirs[d];
            cRank+=rDirs[d];
        }
    }

    return false;
}

bool Board::isKingInCheck(Color kingColor){
    Piece king=(kingColor==WHITE)?WKING:BKING;
    uint64_t kingBB=boardPieces[king];
    if(!kingBB)return false; //no king (somehow)

    int kingSquare=__builtin_ctzll(kingBB);
    return isSquareAttacked(kingSquare,flipColor(kingColor));
}