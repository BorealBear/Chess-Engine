#pragma once

#include <vector>
#include <atomic>
#include <chrono>
#include "board.h"
#include "movegen.h"
#include "evaluator.h"
#include "utils.h"
#include "transpositionTable.h"

//Search parameters
struct SearchParameters{
    int maxDepth=64;
    uint64_t maxNodes=0; //0 is flag for unlimited
    int moveTimeMs=0; //0 is flag for auto
    
    //used for time management (ms)
    int wtime=0; //white left
    int btime=0; //black left
    int winc=0; //white increment
    int binc=0; //black increment
    
    bool infinite=false; //search until stopped
};

//The result of a search
struct SearchResult{
    Move bestMove;
    int score=0; //centipawns
    int depth=0;
    uint64_t nodesSearched=0;
    std::vector<Move> principleVariation; //"best" sequence
};

class SearchEngine{
    public:
        SearchEngine(Evaluator& eval);
        TranspositionTable tt;

	void setEvaluator(Evaluator& eval);

        //Entry
        SearchResult search(Board& board, const SearchParameters& params);

        //Stops searching
        void stop();

    private:
        Evaluator* evaluator;
        std::atomic<bool> stopFlag{false};
        uint64_t nodes = 0;
        
        //For timing
        std::chrono::time_point<std::chrono::high_resolution_clock> startTime;
        int timeLimit=0; //in ms

        //Search to depth
        int negamax(Board& board,int depth,int alpha,int beta,int ply);
        //Resolve checks/captures
        int quiescence(Board& board,int alpha,int beta,int ply);
        
        bool shouldStop();
};
