#include <iostream>
#include <string>
#include "zobrist.h"
#include "uci/uci.h"

int main(int argc, char* argv[]) {
    Zobrist::init(); //IMPORTANT: generate the keys

    //Enter UCI loop
    UciEngine engine;
    engine.loop();

    return 0;
}