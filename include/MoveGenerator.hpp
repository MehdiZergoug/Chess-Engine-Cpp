#pragma once

#include <vector>
#include "Board.hpp"
#include "Types.hpp"

class MoveGenerator {
public:
    MoveGenerator() = default;

    std::vector<Move> generateLegalMoves(Board& board) const;
};