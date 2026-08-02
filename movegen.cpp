#include "movegen.h"
#include <cmath>

inline bool outOfBounds(int file, int rank) {
    return file<0 || file>7 || rank<0 || rank>7;
}

static void generatePseudoLegalMoves(Board& board, Move(&moves)[MAX_MOVES], int& count) {
    Color cur=board.sideToMove;
    Color opp=flipColor(cur);
    uint64_t curOccupancy=board.colorOccupancies[cur];
    uint64_t oppOccupancy=board.colorOccupancies[opp];

    Piece r=(cur==WHITE)?WROOK:BROOK;
    Piece b=(cur==WHITE)?WBISHOP:BBISHOP;
    Piece q=(cur==WHITE)?WQUEEN:BQUEEN;
    Piece n=(cur==WHITE)?WKNIGHT:BKNIGHT;
    Piece p=(cur==WHITE)?WPAWN:BPAWN;
    Piece k=(cur==WHITE)?WKING:BKING;

    //Directions (rook then bishop)
    int fDirs[]={0,0,1,-1,1,1,-1,-1};
    int rDirs[]={1,-1,0,0,1,-1,1,-1};

    for(int type=WPAWN;type<=BKING;type++){
        Piece currentPiece=static_cast<Piece>(type);

        //Piece color
        if((cur==WHITE && (type<WPAWN || type>WKING)) || 
           (cur==BLACK && (type<BPAWN || type>BKING)))continue;

        if(currentPiece!=r && currentPiece!=b && currentPiece!=q)continue; //not sliding piece

        uint64_t sliders=board.boardPieces[currentPiece];
        while(sliders){
            int from=__builtin_ctzll(sliders);

            //Array inds
            int startDir=(currentPiece==b)?4:0;
            int endDir=(currentPiece==r)?4:8;

            for(int d=startDir;d<endDir;d++){
                int curFile=getFile(from)+fDirs[d];
                int curRank=getRank(from)+rDirs[d];

                while(!outOfBounds(curFile,curRank)){
                    int to=algebraicToNumber(curFile, curRank);
                    uint64_t toMask=(1ULL<<to);

                    if (curOccupancy&toMask)break; //Friendly piece

                    if (oppOccupancy&toMask){
                        moves[count++]=Move(from,to,CAPTURE);
                        break; //Can't move further
                    }

                    //No blocks so quiet move/keep going
                    moves[count++]=Move(from,to,QUIET);
                    curFile+=fDirs[d];
                    curRank+=rDirs[d];
                }
            }
            sliders&=~(1ULL<<from);
        }
    }

    //Knight time
    uint64_t knights=board.boardPieces[n];
    int knightOffsets[]={-17,-15,-10,-6,6,10,15,17};
    while(knights){
        int from=__builtin_ctzll(knights);
        for (int offset:knightOffsets){
            int to=from+offset;

            //In case of wrap around (ex: knight on a file)
            if(to>=0 && to<64 && std::abs(getFile(to)-getFile(from))<=2){
                if(!(curOccupancy&(1ULL<<to))){
                    int flag=(oppOccupancy&(1ULL<<to))?CAPTURE:QUIET;
                    moves[count++]=Move(from,to,flag);
                }
            }
        }
        knights&=~(1ULL<<from);
    }

    //Kings/castling
    uint64_t kingBB=board.boardPieces[k];
    int kingOffsets[]={-9,-8,-7,-1,1,7,8,9};
    if(kingBB){ //there should always be a king but who knows
        int from=__builtin_ctzll(kingBB);

        //Regular king moves
        for(int offset:kingOffsets){
            int to=from+offset;
            //In case of wrap around
            if(to>=0 && to<64 && std::abs(getFile(to)-getFile(from))<=1){
                if(!(curOccupancy&(1ULL<<to))){
                    int flag=(oppOccupancy&(1ULL<<to))?CAPTURE:QUIET;
                    moves[count++]=Move(from,to,flag);
                }
            }
        }

        //Castling :(
        if(!board.isSquareAttacked(from,opp)){
            if(cur==WHITE){
                //White kingside
                if((board.castleRights&1) && !(board.totalOccupancies&((1ULL<<5)|(1ULL<<6)))){
                    if(!board.isSquareAttacked(5,opp) && !board.isSquareAttacked(6,opp)){
                        moves[count++]=Move(4,6,CASTLE_KING);
                    }
                }
                //White queenside
                if((board.castleRights&2) && !(board.totalOccupancies&((1ULL<<1)|(1ULL<<2)|(1ULL<<3)))){
                    if(!board.isSquareAttacked(3,opp) && !board.isSquareAttacked(2,opp)){
                        moves[count++]=Move(4,2,CASTLE_QUEEN);
                    }
                }
            }else{
                //Black kingside
                if((board.castleRights&4) && !(board.totalOccupancies&((1ULL<<61)|(1ULL<<62)))){
                    if(!board.isSquareAttacked(61,opp) && !board.isSquareAttacked(62,opp)) {
                        moves[count++]=Move(60,62,CASTLE_KING);
                    }
                }
                //Black queenside
                if ((board.castleRights&8) && !(board.totalOccupancies&((1ULL<<57)|(1ULL<<58)|(1ULL<<59)))) {
                    if (!board.isSquareAttacked(59,opp) && !board.isSquareAttacked(58,opp)) {
                        moves[count++]=Move(60,58,CASTLE_QUEEN);
                    }
                }
            }
        }
    }

    //Pawn moves
    uint64_t pawns = board.boardPieces[p];
    int pushDir=(cur==WHITE)?8:-8;
    int startRank=(cur==WHITE)?1:6;
    int promoRank=(cur==WHITE)?7:0;

    while(pawns){
        int from=__builtin_ctzll(pawns);
        int to=from+pushDir;

        if(!(board.totalOccupancies&(1ULL<<to))){
            if(getRank(to)==promoRank){
                moves[count++]=Move(from,to,PROMOTE_QUEEN);
                moves[count++]=Move(from,to,PROMOTE_ROOK);
                moves[count++]=Move(from,to,PROMOTE_BISHOP);
                moves[count++]=Move(from,to,PROMOTE_KNIGHT);
            }else{
                moves[count++]=Move(from,to,QUIET);

                //Do the double pawn push (note we already checked right in front)
                if(getRank(from)==startRank){
                    int doubleTo=from+(2*pushDir);
                    if(!(board.totalOccupancies&(1ULL<<doubleTo))){
                        moves[count++]=Move(from,doubleTo,DOUBLE_PAWN_PUSH);
                    }
                }
            }
        }

        //For captures
        int attackOffsets[]={(cur==WHITE)?7:-9,(cur==WHITE)?9:-7};
        for (int offset:attackOffsets){
            int atkTo=from+offset;
            //For wrap around (again)
            if(atkTo>=0 && atkTo<64 && std::abs(getFile(atkTo)-getFile(from))==1){
                if(oppOccupancy&(1ULL<<atkTo)){
                    if(getRank(atkTo)==promoRank){
                        moves[count++]=Move(from,atkTo,PROMOTE_QUEEN_CAPTURE);
                        moves[count++]=Move(from,atkTo,PROMOTE_ROOK_CAPTURE);
                        moves[count++]=Move(from,atkTo,PROMOTE_BISHOP_CAPTURE);
                        moves[count++]=Move(from,atkTo,PROMOTE_KNIGHT_CAPTURE);
                    }else{
                        moves[count++]=Move(from,atkTo,CAPTURE);
                    }
                }else if (atkTo==board.enPassant){
                    //En passant is forced (joke)
                    moves[count++]=Move(from,atkTo,EN_PASSANT);
                }
            }
        }
        pawns&=~(1ULL<<from);
    }
}

int generateLegalMoves(Board& board, Move(&moveArray)[MAX_MOVES]) {
    Move pseudoMoves[MAX_MOVES];
    int pseudoCount = 0;
    int legalCount = 0;

    generatePseudoLegalMoves(board, pseudoMoves, pseudoCount);

    Color movingSide = board.sideToMove;

    for (int i = 0; i < pseudoCount; i++) {
        Move m = pseudoMoves[i];
        
        board.makeMove(m);

        //We already check in castling if the king is attacked
        if (!board.isKingInCheck(movingSide)) {
            moveArray[legalCount++] = m;
        }

        board.undoMove(m);
    }

    return legalCount;
}