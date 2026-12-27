#include "search.h"
#include <algorithm>
#include <iostream>

// Most Valuable Victim - Least Valuable Attacker table
static const int MVV_LVA[7][7] = {
    // Attacker: NONE, PAWN, KNIGHT, BISHOP, ROOK, QUEEN, KING
    {      0,     0,      0,      0,     0,     0,     0 }, // Victim: NONE
    {      0,   105,    104,    103,   102,   101,   100 }, // Victim: PAWN
    {      0,   205,    204,    203,   202,   201,   200 }, // Victim: KNIGHT
    {      0,   305,    304,    303,   302,   301,   300 }, // Victim: BISHOP
    {      0,   405,    404,    403,   402,   401,   400 }, // Victim: ROOK
    {      0,   505,    504,    503,   502,   501,   500 }, // Victim: QUEEN
    {      0,   605,    604,    603,   602,   601,   600 }  // Victim: KING
};


//Adjust mate scores
static int scoreToTT(int score, int ply){
    if(score>SCORE_MATE-1000){
        return score+ply;
    }
    if(score<-SCORE_MATE+1000){
        return score-ply;
    }
    return score;
}

static int scoreFromTT(int score, int ply){
    if(score>SCORE_MATE-1000){
        return score-ply;
    }
    if(score<-SCORE_MATE+1000){
        return score+ply;
    }
    return score;
}

static int scoreMove(const Move& move, const Board& board, const Move& ttMove){
    if (move==ttMove){ //score transposition table move highest
        return 2000000;
    }

    if(move.isCapture()){
        Piece attackerPiece=board.getPiece(move.getFrom());
        Piece victimPiece=board.getPiece(move.getTo());

        UncoloredPiece attacker=getUncoloredPiece(attackerPiece);
        UncoloredPiece victim=getUncoloredPiece(victimPiece);

        if(move.getFlag()==EN_PASSANT){
            victim=PAWN;
        }

        return MVV_LVA[victim][attacker]+10000;
    }
    return 0;
}

//Finds the best move from index "start" and beyond (inclusive)
//aka incremental selection sort
//Moves the next move to position i
static void pickNextMove(int start,Move* moves,int* scores,int count) {
    int bestIdx=start;
    for(int i=start+1;i<count;i++) {
        if(scores[i]>scores[bestIdx]) {
            bestIdx=i;
        }
    }
    //Swap to front
    std::swap(moves[start],moves[bestIdx]);
    std::swap(scores[start],scores[bestIdx]);
}

//SearchEngine starts here
SearchEngine::SearchEngine(Evaluator& eval) : evaluator(&eval) {}

void SearchEngine::setEvaluator(Evaluator &eval){
    evaluator=&eval;
}

void SearchEngine::stop(){
    stopFlag=true;
}

bool SearchEngine::shouldStop(){
    if(stopFlag){ //Requested to stop
        return true;
    }

    //Time management (if time limit given)
    //Checks timing every 2048 nodes
    if(timeLimit>0 && (nodes&2047)==0){
        auto curTime=std::chrono::high_resolution_clock::now();
        auto elapsedTime=std::chrono::duration_cast<std::chrono::milliseconds>(curTime-startTime).count();
        if(elapsedTime>=timeLimit){
            stopFlag=true;
            return true;
        }
    }
    return false;
}

int SearchEngine::quiescence(Board& board, int alpha, int beta, int ply){
    nodes++;
    if(shouldStop()){
        return 0;
    }

    //Using zobrist hashing
    if (board.isRepetition()){
        return SCORE_DRAW;
    }

    bool inCheck = board.isKingInCheck(board.sideToMove);
    if(!inCheck){
        int curEval=evaluator->evaluate(board);
        //Opponent can do better
        if(curEval>=beta){
            return beta;
        }
        //We are doing better
        if(alpha<curEval){
            alpha=curEval;
        }
    }

    Move moves[MAX_MOVES];
    int count=generateLegalMoves(board,moves);

    //Add ply to -SCORE_MATE so it can actually find a mate instead of shuffling
    if(count==0)return inCheck?(-SCORE_MATE+ply):SCORE_DRAW;

    //Score all moves
    int scores[MAX_MOVES];
    for(int i=0;i<count;i++){
        scores[i]=scoreMove(moves[i], board, Move());
    }

    for(int i=0;i<count;i++){
        pickNextMove(i,moves,scores,count); //Move the next move to position i

        //Quiescence doesn't check this
        if(!inCheck && !moves[i].isCapture()){
            continue;
        }

        board.makeMove(moves[i]);

        //Flip alpha/beta for opponent
        int score=-quiescence(board,-beta,-alpha,ply+1);

        board.undoMove(moves[i]);

        //Opponent would've done better
        if(score>=beta){
            return beta;
        }

        //WE ARE DOING BETTER
        if(score>alpha){
            alpha=score;
        }
    }
    return alpha;
}

int SearchEngine::negamax(Board& board, int depth, int alpha, int beta, int ply) {
    if(shouldStop()){
        return 0;
    }

    if(ply>0 && board.isRepetition()){
        return SCORE_DRAW; //Using zobrist hashing, score as a draw
    }

    if(depth<=0){
        //Resolve checks/captures
        return quiescence(board,alpha,beta,ply);
    }

    //Transposition table
    int originalAlpha=alpha;
    uint64_t key=board.getKey();
    TTEntry ttEntry;
    //Makes sure entry in transposition table actually matches position
    bool ttHit=tt.probe(key,ttEntry);

    if(ttHit && ttEntry.depth>=depth && ply>1){
        int ttScore=scoreFromTT(ttEntry.score, ply);
        if(ttEntry.flag==EXACT){
            return ttScore;
        }else if(ttEntry.flag==BETA_LOWER && ttScore>=beta){
            return ttScore;
        }else if(ttEntry.flag==ALPHA_UPPER && ttScore<=alpha){
            return ttScore;
        }
    }

    nodes++;
    Move moves[MAX_MOVES];
    int count=generateLegalMoves(board,moves);

    //Check for checkmate or stalemate
    if(count==0){
        if(board.isKingInCheck(board.sideToMove)){
            //Prefer mating faster (also current player lost)
            return (-SCORE_MATE+ply);
        }
        return SCORE_DRAW;
    }

    Move ttMove=ttHit?ttEntry.bestMove:Move();

    //Score all moves
    int scores[MAX_MOVES];
    for(int i=0;i<count;i++){
        scores[i]=scoreMove(moves[i], board, ttMove);
    }

    Move bestMoveInNode=Move();
    int bestScore = -SCORE_INFINITE;

    for(int i=0;i<count;i++){
        pickNextMove(i,moves,scores,count); //Move the next move to position i

        board.makeMove(moves[i]);

        //Flip alpha/beta for opponent
        int score=-negamax(board,depth-1,-beta,-alpha,ply+1);

        board.undoMove(moves[i]);

        if(shouldStop()){
            return 0;
        }

        if (score>bestScore) {
            bestScore=score;
        }

        //WE ARE DOING BETTER
        if(score>alpha){
            alpha=score;
            bestMoveInNode = moves[i]; // Valid best move found

            // Opponent would've done better (Cutoff)
            if (score >= beta) {
                break; 
            }
        }
    }

    TTFlag flag;
    if(bestScore<=originalAlpha){
        flag=ALPHA_UPPER;
    }else if(bestScore>=beta){
        flag=BETA_LOWER;
    }else{
        flag=EXACT;
    }

    if(!shouldStop()){
        tt.store(key, depth, scoreToTT(bestScore, ply), flag, bestMoveInNode);
    }

    return bestScore;
}

SearchResult SearchEngine::search(Board& board,const SearchParameters& params){
    //For time/move management
    stopFlag=false;
    nodes=0;
    startTime=std::chrono::high_resolution_clock::now();

    if(params.moveTimeMs>0){
        timeLimit=params.moveTimeMs;
    }else if(board.sideToMove==WHITE && params.wtime>0){
        //Use 1/25 of remaining time + increment
        timeLimit=(params.wtime/25)+params.winc;
	timeLimit=std::max(1,std::min(timeLimit,params.wtime-50));
    }else if (board.sideToMove==BLACK && params.btime>0){
        //Use 1/25 of remaining time + increment
        timeLimit=(params.btime/25)+params.binc;
	timeLimit=std::max(1,std::min(timeLimit,params.btime-50));
    }else{
        timeLimit=0;
    }

    SearchResult result;
    Move moves[MAX_MOVES];
    int count=generateLegalMoves(board,moves);

    if(count==0)return result;

    result.bestMove=moves[0]; //Just in case we'll just return (semi) random

    for(int curDepth=1;curDepth<=params.maxDepth;curDepth++){
        int bestScoreCurDepth=-SCORE_INFINITE;
        Move bestMoveCurDepth=moves[0];


        int alpha=-SCORE_INFINITE;
        int beta=SCORE_INFINITE;


        TTEntry rootTTEntry;
        Move ttMove;
        if(tt.probe(board.getKey(), rootTTEntry)){
            ttMove = rootTTEntry.bestMove;
        }else if(curDepth > 1){
            ttMove = result.bestMove;
        }

        //Score all moves
        int scores[MAX_MOVES];
        for(int i=0;i<count;i++){
            scores[i]=scoreMove(moves[i],board,ttMove);
        }

        for (int i=0;i<count;i++){
            pickNextMove(i,moves,scores,count); //Move the next move to position i

            board.makeMove(moves[i]);
            int score=-negamax(board,curDepth-1,-beta,-alpha,1);
            board.undoMove(moves[i]);

            if(stopFlag){
                break;
            }

            if(i==0 || score>bestScoreCurDepth){
                bestScoreCurDepth=score;
                bestMoveCurDepth=moves[i];
            }

            if(score>alpha){
                alpha=score;
            }
        }

        if(shouldStop()){
            break;
        }

        result.bestMove=bestMoveCurDepth;
        result.score=bestScoreCurDepth;
        result.depth=curDepth;
        result.nodesSearched=nodes;

        if(!shouldStop()){
            TTFlag rootFlag;
            if(bestScoreCurDepth<=-SCORE_INFINITE){
                rootFlag=ALPHA_UPPER;
            }else if (bestScoreCurDepth>=beta){
                rootFlag=BETA_LOWER;
            }else{
                rootFlag=EXACT;
            }
            tt.store(board.getKey(), curDepth, scoreToTT(bestScoreCurDepth, 0), rootFlag, bestMoveCurDepth);
        }

        auto curTime=std::chrono::high_resolution_clock::now();
        auto elapsedMs=std::chrono::duration_cast<std::chrono::milliseconds>(curTime-startTime).count();
        //Nodes per second
        uint64_t nps=(elapsedMs>0)?(nodes*1000/elapsedMs):0;

        std::cout << "info depth " << curDepth
                  << " score cp "  << result.score
                  << " nodes "     << nodes
                  << " nps "       << nps
                  << " time "      << elapsedMs
                  << std::endl;

        if(params.maxNodes>0 && nodes>=params.maxNodes){
            break;
        }
    }

    return result;
}
