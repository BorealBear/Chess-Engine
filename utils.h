#pragma once

std::string boardToFEN(Board &board);
void loadFEN(Board &board,const std::string &fen);

inline UncoloredPiece getUncoloredPiece(Piece p){
    return static_cast<UncoloredPiece>(p%8);
}