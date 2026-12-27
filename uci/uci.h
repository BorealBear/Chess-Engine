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
	
	NnueEvaluator nnueEval;
	std::string evalFile="nnue-int8.bin";
	bool useNnue=true;
	std::string nnueStatus;

        void handlePosition(const std::string& input);
        void handleGo(const std::string& input);

	void handleSetOption(const std::string& input);
	void loadEvalFile();
	void applyEvaluator();

        Move parseMove(const std::string& moveStr);
        std::string moveToString(const Move& move);
};
