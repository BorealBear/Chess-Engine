#include <iostream>
#include <sstream>
#include <cctype>
#include <chrono>
#include "board.h"
#include "movegen.h"

//rn2kb1r/2q2ppp/p3p3/1p6/3Nb3/P3B3/1PP1B1PP/R2Q1RK1 w kq - 0 13
//r1bqkbnr/pppp1ppp/2n5/8/3NP3/8/PPP2PPP/RNBQKB1R b KQkq - 0 4
//8/8/rnbqkbnr/pppppppp/PPPPPPPP/RNBQKBNR/8/8 w - - 20 23

std::string boardToFEN(Board &board){
    std::string piecesStr;
    for(int i=7;i>=0;i--){ //rank
        int consecutiveBlank=0;
        for(int j=0;j<8;j++){ //file
            switch (board.getPiece(algebraicToNumber(j,i))){
                case EMPTY:
                    consecutiveBlank++;
                    break;
                case WPAWN:
                    if(consecutiveBlank>0){
                        piecesStr+=std::to_string(consecutiveBlank);
                        consecutiveBlank=0;
                    }
                    piecesStr+="P";
                    break;
                case BPAWN:
                    if(consecutiveBlank>0){
                        piecesStr+=std::to_string(consecutiveBlank);
                        consecutiveBlank=0;
                    }
                    piecesStr+="p";
                    break;
                case WKNIGHT:
                    if(consecutiveBlank>0){
                        piecesStr+=std::to_string(consecutiveBlank);
                        consecutiveBlank=0;
                    }
                    piecesStr+="N";
                    break;
                case BKNIGHT:
                    if(consecutiveBlank>0){
                        piecesStr+=std::to_string(consecutiveBlank);
                        consecutiveBlank=0;
                    }
                    piecesStr+="n";
                    break;
                case WBISHOP:
                    if(consecutiveBlank>0){
                        piecesStr+=std::to_string(consecutiveBlank);
                        consecutiveBlank=0;
                    }
                    piecesStr+="B";
                    break;
                case BBISHOP:
                    if(consecutiveBlank>0){
                        piecesStr+=std::to_string(consecutiveBlank);
                        consecutiveBlank=0;
                    }
                    piecesStr+="b";
                    break;
                case WROOK:
                    if(consecutiveBlank>0){
                        piecesStr+=std::to_string(consecutiveBlank);
                        consecutiveBlank=0;
                    }
                    piecesStr+="R";
                    break;
                case BROOK:
                    if(consecutiveBlank>0){
                        piecesStr+=std::to_string(consecutiveBlank);
                        consecutiveBlank=0;
                    }
                    piecesStr+="r";
                    break;
                case WQUEEN:
                    if(consecutiveBlank>0){
                        piecesStr+=std::to_string(consecutiveBlank);
                        consecutiveBlank=0;
                    }
                    piecesStr+="Q";
                    break;
                case BQUEEN:
                    if(consecutiveBlank>0){
                        piecesStr+=std::to_string(consecutiveBlank);
                        consecutiveBlank=0;
                    }
                    piecesStr+="q";
                    break;
                case WKING:
                    if(consecutiveBlank>0){
                        piecesStr+=std::to_string(consecutiveBlank);
                        consecutiveBlank=0;
                    }
                    piecesStr+="K";
                    break;
                case BKING:
                    if(consecutiveBlank>0){
                        piecesStr+=std::to_string(consecutiveBlank);
                        consecutiveBlank=0;
                    }
                    piecesStr+="k";
                    break;
                default: break;
            }
        }
        if(consecutiveBlank>0){
            piecesStr+=std::to_string(consecutiveBlank);
        }
        if(i!=0){
            piecesStr+="/";
        }
    }
    
    std::string curSideStr=(board.sideToMove==WHITE?"w":"b");
    std::string castleRightsStr="";
    if(board.castleRights==0){
        castleRightsStr="-";
    }else{
        if(board.castleRights&1){
            castleRightsStr+="K";
        }
        if(board.castleRights&2){
            castleRightsStr+="Q";
        }
        if(board.castleRights&4){
            castleRightsStr+="k";
        }
        if(board.castleRights&8){
            castleRightsStr+="q";
        }
    }
    std::string epStr=(board.enPassant==-1?"-":numberToAlgebraic(board.enPassant));
    std::string halfmoveCountStr=std::to_string(board.halfmoveCount);
    std::string fullmoveTotalStr=std::to_string(board.fullmoveTotal);
    std::string res=piecesStr+" "+curSideStr+" "+castleRightsStr+" "+epStr+" "+halfmoveCountStr+" "+fullmoveTotalStr;
    return res;
}

void loadFEN(Board &board,const std::string &fen){
    board.clearBoard();

    std::istringstream ss(fen);
    std::string piecesStr,curSideStr,castleRightsStr,epStr,halfmoveCountStr,fullmoveTotalStr;
    ss>>piecesStr>>curSideStr>>castleRightsStr>>epStr>>halfmoveCountStr>>fullmoveTotalStr;

    //pieces
    int curRank=7; //zero indexed
    int curFile=0;
    for(int i=0;i<piecesStr.size();i++){
        if(piecesStr[i]=='/'){
            curRank--;
            curFile=0;
        }else{
            if(std::isdigit(piecesStr[i])){
                curFile+=(piecesStr[i]-'0');
            }else{
                Piece curPiece=EMPTY;
                switch(piecesStr[i]){
                    case 'P': curPiece=WPAWN; break;
                    case 'N': curPiece=WKNIGHT; break;
                    case 'B': curPiece=WBISHOP; break;
                    case 'R': curPiece=WROOK; break;
                    case 'Q': curPiece=WQUEEN; break;
                    case 'K': curPiece=WKING; break;
                    case 'p': curPiece=BPAWN; break;
                    case 'n': curPiece=BKNIGHT; break;
                    case 'b': curPiece=BBISHOP; break;
                    case 'r': curPiece=BROOK; break;
                    case 'q': curPiece=BQUEEN; break;
                    case 'k': curPiece=BKING; break;
                    default: break;
                }
                if(curPiece!=EMPTY){
                    board.boardPieces[curPiece]|=(1ULL<<algebraicToNumber(curFile,curRank));
                }
                curFile++;
            }
        }
    }

    board.sideToMove=(curSideStr=="w"?WHITE:BLACK);

    //Castling rights
    int castleRights=0;
    for(int i=0;i<castleRightsStr.size();i++){
        if(castleRightsStr[i]=='K'){
            castleRights|=1;
        }else if(castleRightsStr[i]=='Q'){
            castleRights|=2;
        }else if(castleRightsStr[i]=='k'){
            castleRights|=4;
        }else if(castleRightsStr[i]=='q'){
            castleRights|=8;
        }
    }
    board.castleRights=castleRights;

    //En passant
    if(epStr=="-"){
        board.enPassant=-1;
    }else{
        board.enPassant=algebraicToNumber(epStr[0]-'a',epStr[1]-'1');
    }

    //Halfmove/fullmove counts
    board.halfmoveCount=std::stoi(halfmoveCountStr);
    board.fullmoveTotal=std::stoi(fullmoveTotalStr);

    board.recomputeOccupancies();
}