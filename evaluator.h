#pragma once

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
        bool loadWeights(const std::string& weightsFile);
        int evaluate(const Board& board) override;
};