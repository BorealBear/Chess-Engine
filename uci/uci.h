#pragma once

#include <string>
#include "../board.h"
#include "../evaluator.h"
#include "../search.h"

class UciEngine {
    public:
        UciEngine();
        void loop();

    private:
        Board board;
        SearchEngine searchEngine;
        ClassicalEvaluator classicalEval;

        void handlePosition(const std::string& input);
        void handleGo(const std::string& input);

        Move parseMove(const std::string& moveStr);
        std::string moveToString(const Move& move);
};