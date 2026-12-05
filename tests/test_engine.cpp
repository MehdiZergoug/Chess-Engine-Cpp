#include <gtest/gtest.h>
#include "Engine.hpp"

TEST(EngineTest, PlaceholderCompiles) {
    Board board;
    Engine engine;
    Move bestMove = engine.findBestMove(board, 1);
    EXPECT_EQ(bestMove.from, Square::no_sqr);
}