#include "uci.h"
#include "../utils.h"
#include <iostream>
#include <sstream>
#include <thread>

UciEngine::UciEngine() : searchEngine(classicalEval) {
    loadFEN(board,"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
    loadEvalFile();
}

void UciEngine::loadEvalFile(){
    std::string error;
    if(nnueEval.loadWeights(evalFile,&error)){
	nnueStatus="NNUE loaded from "+evalFile;
    }else{
	nnueStatus="NNUE not loaded ("+error+")";
    }
    applyEvaluator();
}

void UciEngine::applyEvaluator(){
    if(useNnue && NNUE::isLoaded()){
        searchEngine.setEvaluator(nnueEval);
    }else{
	//Default
        searchEngine.setEvaluator(classicalEval);
    }
}

void UciEngine::handleSetOption(const std::string& input){
    int namePos=input.find("name ");
    if(namePos==std::string::npos)return;

    int valuePos=input.find(" value ");

    std::string name=input.substr(namePos+5,valuePos==std::string::npos?std::string::npos:valuePos-(namePos+5));
    std::string value=(valuePos==std::string::npos?"":input.substr(valuePos+7));

    if(name=="EvalFile"){
	evalFile=value;
	loadEvalFile();
	std::cout<<"info string "<<nnueStatus<<std::endl;
    }else if(name=="UseNNUE"){
	useNnue=(value=="true");
	applyEvaluator();
    }
}

std::string UciEngine::moveToString(const Move& move){
    if(move.getFrom()==move.getTo()){
        return "0000";
    }

    std::string str="";
    str+=numberToAlgebraic(move.getFrom());
    str+=numberToAlgebraic(move.getTo());

    int flag=move.getFlag();
    if(flag==PROMOTE_QUEEN || flag==PROMOTE_QUEEN_CAPTURE){
        str+="q";
    }else if(flag==PROMOTE_ROOK || flag==PROMOTE_ROOK_CAPTURE){
        str+="r";
    }else if(flag==PROMOTE_BISHOP || flag==PROMOTE_BISHOP_CAPTURE){
        str+="b";
    }else if(flag==PROMOTE_KNIGHT || flag==PROMOTE_KNIGHT_CAPTURE){
        str+="n";
    }
    return str;
}

Move UciEngine::parseMove(const std::string& moveStr){
    Move moves[MAX_MOVES];
    int count=generateLegalMoves(board,moves);

    //Check move validity
    for (int i=0;i<count;i++) {
        if(moveToString(moves[i])==moveStr){
            return moves[i];
        }
    }

    //RIP
    return Move();
}

void UciEngine::handlePosition(const std::string& input){
    std::istringstream iss(input);
    std::string curToken;
    iss>>curToken; //This should be the word "position"

    iss>>curToken;
    if (curToken=="startpos"){
        loadFEN(board,"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        iss>>curToken; //This should be the word "moves" if there are moves
    }else if(curToken=="fen"){
        std::string fen="";
        while(iss>>curToken && curToken!="moves"){
            if(!fen.empty()){
                fen+=" ";
            }
            fen+=curToken;
        }
        loadFEN(board,fen);
    }

    if(curToken=="moves"){
        std::string moveStr;
        while(iss>>moveStr){
            Move m=parseMove(moveStr);
            if(m.getFrom()!=m.getTo()){
                board.makeMove(m);
            }
        }
    }
}

void UciEngine::handleGo(const std::string& input){
    std::istringstream iss(input);
    std::string curToken;
    SearchParameters params;

    while(iss>>curToken){
        if(curToken=="depth")iss>>params.maxDepth;
        else if(curToken=="wtime")iss>>params.wtime;
        else if(curToken=="btime")iss>>params.btime;
        else if(curToken=="winc")iss>>params.winc;
        else if(curToken=="binc")iss>>params.binc;
        else if(curToken=="movetime")iss>>params.moveTimeMs;
        else if(curToken=="nodes")iss>>params.maxNodes;
        else if(curToken=="infinite")params.infinite=true;
    }

    std::thread searchThread([this, params](){
        SearchResult result = searchEngine.search(board, params);
        std::cout<<"bestmove "<<moveToString(result.bestMove)<<std::endl;
    });

    searchThread.detach();
}

void UciEngine::loop(){
    std::string line;

    while(std::getline(std::cin, line)){
        if (line.empty()) continue;

        if(line=="uci"){
            std::cout<<"id name AscendedBot 1.0"<<std::endl;
            std::cout<<"id author InfiniteAscent"<<std::endl;
	    std::cout<<"option name EvalFile type string default nnue-int8.bin"<<std::endl;
	    std::cout<<"option name UseNNUE type check default true"<<std::endl;
	    std::cout<<"uciok"<<std::endl;
        }else if(line.rfind("setoption",0)==0){
	    handleSetOption(line);
	}else if(line=="isready"){
            std::cout<<"readyok"<<std::endl;
        }else if (line=="ucinewgame"){
            searchEngine.stop();
            loadFEN(board,"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        }else if (line.rfind("position",0)==0){
            handlePosition(line);
        }else if(line.rfind("go",0)==0){
            handleGo(line);
        }else if(line=="stop"){
            searchEngine.stop();
        }else if(line=="quit"){
            searchEngine.stop();
            break;
	}
    }
}
