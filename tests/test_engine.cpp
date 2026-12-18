#include <chrono>
#include <gtest/gtest.h>
#include "Engine.hpp"
#include "MoveGenerator.hpp"

TEST(EngineTest, ReturnsValidLegalMoveFromInitialPosition) {
    Board board;
    Engine engine;
    MoveGenerator generator;

    Move bestMove = engine.findBestMove(board, 250);
    std::vector<Move> legalMoves = generator.generateLegalMoves(board);

    EXPECT_NE(bestMove.from, Square::no_sqr);
    EXPECT_NE(bestMove.to, Square::no_sqr);

    bool isLegal = false;
    for (const Move& move : legalMoves) {
        if (move.from == bestMove.from &&
            move.to == bestMove.to &&
            move.promotedPiece == bestMove.promotedPiece) {
            isLegal = true;
            break;
        }
    }
    EXPECT_TRUE(isLegal);
}

TEST(EngineTest, FindsCheckmateInOne) {
    Board board;
    Engine engine;

    board.makeMove(Move{ Square::f2, Square::f3, Piece::w_pawn, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::quiet });
    board.makeMove(Move{ Square::e7, Square::e5, Piece::b_pawn, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::double_pawn_push });
    board.makeMove(Move{ Square::g2, Square::g4, Piece::w_pawn, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::double_pawn_push });

    Move bestMove = engine.findBestMove(board, 500);
    EXPECT_EQ(bestMove.from, Square::d8);
    EXPECT_EQ(bestMove.to, Square::h4);

    board.makeMove(bestMove);
    EXPECT_TRUE(board.isInCheck(Color::white));
}

TEST(EngineTest, ReturnsEmptyMoveWhenNoLegalMoves) {
    Board board;
    Engine engine;

    board.makeMove(Move{ Square::f2, Square::f3, Piece::w_pawn, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::quiet });
    board.makeMove(Move{ Square::e7, Square::e5, Piece::b_pawn, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::double_pawn_push });
    board.makeMove(Move{ Square::g2, Square::g4, Piece::w_pawn, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::double_pawn_push });
    board.makeMove(Move{ Square::d8, Square::h4, Piece::b_queen, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::quiet });

    Move bestMove = engine.findBestMove(board, 250);
    EXPECT_EQ(bestMove.from, Square::no_sqr);
    EXPECT_EQ(bestMove.to, Square::no_sqr);
}

TEST(EngineTest, RespectsFourSecondTimeCap) {
    Board board;
    Engine engine;

    auto start = std::chrono::steady_clock::now();
    Move bestMove = engine.findBestMove(board, 10000);
    auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - start
    ).count();

    EXPECT_NE(bestMove.from, Square::no_sqr);
    EXPECT_LE(elapsedMs, 4500);
}

TEST(EngineTest, RecordsSearchStatsAndTranspositionHits) {
    Board board;
    Engine engine;
    engine.setLogLevel(LogLevel::Off);

    Move bestMove = engine.findBestMove(board, 400);
    const SearchStats& stats = engine.getLastSearchStats();

    EXPECT_GE(stats.depthCompleted, 1);
    EXPECT_GT(stats.nodesVisited, 0u);
    EXPECT_GT(stats.ttHits, 0u);
    EXPECT_EQ(stats.bestMove.from, bestMove.from);
    EXPECT_EQ(stats.bestMove.to, bestMove.to);
}

TEST(EngineTest, HistoryRecordingKeepsSearchValid) {
    Board board;
    Engine engine;
    engine.setLogLevel(LogLevel::Off);
    engine.clearHistory();
    engine.recordPosition(board);

    board.makeMove(Move{ Square::g1, Square::f3, Piece::w_knight, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::quiet });
    engine.recordPosition(board);
    board.makeMove(Move{ Square::g8, Square::f6, Piece::b_knight, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::quiet });
    engine.recordPosition(board);

    Move bestMove = engine.findBestMove(board, 300);
    EXPECT_NE(bestMove.from, Square::no_sqr);
    EXPECT_NE(bestMove.to, Square::no_sqr);
}