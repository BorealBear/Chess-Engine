#include <cstdint>
#include <vector>
#include "move.h"

//Flag for what is being stored
enum TTFlag : uint8_t {
    EXACT,       //Exact eval
    ALPHA_UPPER, //Upper bound
    BETA_LOWER   //Lower bound
};

struct TTEntry{
    uint64_t key=0ULL; //Zobrist key
    int score=0;
    int depth=-1;
    TTFlag flag=EXACT; //Flag
    Move bestMove;       //Best move
};

class TranspositionTable{
    private:
        std::vector<TTEntry> table;
        size_t numEntries;

    public:
        TranspositionTable(size_t sizeInMB = 64){
            //Compute capacity (ok)
            numEntries=(sizeInMB*1024*1024)/sizeof(TTEntry);
            table.resize(numEntries);
            clear();
        }

        void clear(){
            std::fill(table.begin(), table.end(), TTEntry());
        }

        //Stores entry
        //Prefer deeper search depth
        void store(uint64_t key, int depth, int score, TTFlag flag, Move bestMove){
            size_t index=key % numEntries;

            //Replace if empty, or current search depth is >=
            if(table[index].key==0ULL || depth>=table[index].depth){
                table[index].key=key;
                table[index].depth=depth;
                table[index].score=score;
                table[index].flag=flag;
                table[index].bestMove=bestMove;
            }
        }

        //Probes the table with given Zobrist key
        bool probe(uint64_t key, TTEntry& entry) const{
            size_t index=key%numEntries;
            
            //Check if actually is same position
            if(table[index].key==key){
                entry=table[index];
                return true;
            }
            return false;
        }
};