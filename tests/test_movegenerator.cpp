#include <gtest/gtest.h>
#include "MoveGenerator.hpp"

TEST(MoveGeneratorTest, PlaceholderCompiles) {
    Board board;
    MoveGenerator generator;
    auto moves = generator.generateLegalMoves(board);
    EXPECT_TRUE(moves.empty());
}