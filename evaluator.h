#pragma once

#include <string>
#include "board.h"

constexpr int SCORE_ZERO=0;
constexpr int SCORE_DRAW=0;
constexpr int SCORE_MATE=30000;
constexpr int SCORE_INFINITE=32000;


class Evaluator{
    public:
        virtual ~Evaluator() = default;
        virtual int evaluate(const Board& board) = 0;
};

//Handcrafted
class ClassicalEvaluator : public Evaluator{
    public:
        int evaluate(const Board& board) override;
};

//NNUE
class NnueEvaluator : public Evaluator{
    public:
        bool loadWeights(const std::string& weightsFile,std::string* error=nullptr);
        int evaluate(const Board& board) override;
};
