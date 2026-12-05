#pragma once

#include "Board.hpp"
#include "MoveGenerator.hpp"
#include "Types.hpp"

class Engine {
private:
    MoveGenerator moveGenerator;

public:
    Engine() = default;

    Move findBestMove(Board& board, int depth);
};