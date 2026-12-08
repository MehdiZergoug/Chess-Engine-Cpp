#include <gtest/gtest.h>
#include <algorithm>
#include <cstdint>
#include <vector>
#include "Board.hpp"
#include "MoveGenerator.hpp"

namespace {

uint64_t countNodesPerft(Board& board, const MoveGenerator& generator, int depth) {
    if (depth == 0) {
        return 1ULL;
    }

    std::vector<Move> moves = generator.generateLegalMoves(board);
    if (depth == 1) {
        return static_cast<uint64_t>(moves.size());
    }

    uint64_t totalNodes = 0;
    for (const Move& move : moves) {
        board.makeMove(move);
        totalNodes += countNodesPerft(board, generator, depth - 1);
        board.unmakeMove();
    }

    return totalNodes;
}

bool containsMoveFrom(const std::vector<Move>& moves, Square from) {
    return std::any_of(moves.begin(), moves.end(), [from](const Move& m) {
        return m.from == from;
    });
}

} // namespace

TEST(MoveGeneratorTest, InitialPositionHas20LegalMoves) {
    Board board;
    MoveGenerator generator;

    std::vector<Move> legalMoves = generator.generateLegalMoves(board);
    EXPECT_EQ(legalMoves.size(), 20);
}

TEST(MoveGeneratorTest, PerftInitialPositionDepth1To3) {
    Board board;
    MoveGenerator generator;

    EXPECT_EQ(countNodesPerft(board, generator, 1), 20ULL);
    EXPECT_EQ(countNodesPerft(board, generator, 2), 400ULL);
    EXPECT_EQ(countNodesPerft(board, generator, 3), 8902ULL);
}

TEST(MoveGeneratorTest, PinnedPieceCannotMoveExposingKing) {
    Board board;
    MoveGenerator generator;

    board.makeMove(Move{ Square::e2, Square::e4, Piece::w_pawn, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::double_pawn_push });
    board.makeMove(Move{ Square::d7, Square::d5, Piece::b_pawn, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::double_pawn_push });

    board.makeMove(Move{ Square::e4, Square::d5, Piece::w_pawn, Piece::b_pawn, Piece::empty_sqr, MoveFlag::capture });
    board.makeMove(Move{ Square::d8, Square::d5, Piece::b_queen, Piece::w_pawn, Piece::empty_sqr, MoveFlag::capture });

    board.makeMove(Move{ Square::f1, Square::e2, Piece::w_bishop, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::quiet });
    board.makeMove(Move{ Square::d5, Square::e6, Piece::b_queen, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::quiet });

    auto pseudoMoves = generator.generatePseudoLegalMoves(board);
    auto legalMoves  = generator.generateLegalMoves(board);

    EXPECT_TRUE(containsMoveFrom(pseudoMoves, Square::e2));
    EXPECT_FALSE(containsMoveFrom(legalMoves, Square::e2));
}

TEST(MoveGeneratorTest, EnPassantMoveGeneratedAfterDoublePush) {
    Board board;
    MoveGenerator generator;

    board.makeMove(Move{ Square::e2, Square::e4, Piece::w_pawn, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::double_pawn_push });
    board.makeMove(Move{ Square::a7, Square::a6, Piece::b_pawn, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::quiet });
    board.makeMove(Move{ Square::e4, Square::e5, Piece::w_pawn, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::quiet });
    board.makeMove(Move{ Square::d7, Square::d5, Piece::b_pawn, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::double_pawn_push });

    auto legalMoves = generator.generateLegalMoves(board);

    bool hasEnPassant = std::any_of(legalMoves.begin(), legalMoves.end(), [](const Move& m) {
        return m.from == Square::e5 && m.to == Square::d6 && m.flag == MoveFlag::en_passant;
    });

    EXPECT_TRUE(hasEnPassant);
}

TEST(MoveGeneratorTest, KingsideCastlingGeneratedWhenPathClear) {
    Board board;
    MoveGenerator generator;

    board.makeMove(Move{ Square::e2, Square::e4, Piece::w_pawn, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::double_pawn_push });
    board.makeMove(Move{ Square::e7, Square::e5, Piece::b_pawn, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::double_pawn_push });
    board.makeMove(Move{ Square::g1, Square::f3, Piece::w_knight, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::quiet });
    board.makeMove(Move{ Square::b8, Square::c6, Piece::b_knight, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::quiet });
    board.makeMove(Move{ Square::f1, Square::c4, Piece::w_bishop, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::quiet });
    board.makeMove(Move{ Square::g8, Square::f6, Piece::b_knight, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::quiet });

    auto legalMoves = generator.generateLegalMoves(board);

    bool hasKingsideCastle = std::any_of(legalMoves.begin(), legalMoves.end(), [](const Move& m) {
        return m.from == Square::e1 && m.to == Square::g1 && m.flag == MoveFlag::king_castle;
    });

    EXPECT_TRUE(hasKingsideCastle);
}

TEST(MoveGeneratorTest, GenerateLegalCapturesFiltersQuietMoves) {
    Board board;
    MoveGenerator generator;

    EXPECT_TRUE(generator.generateLegalCaptures(board).empty());

    board.makeMove(Move{ Square::e2, Square::e4, Piece::w_pawn, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::double_pawn_push });
    board.makeMove(Move{ Square::d7, Square::d5, Piece::b_pawn, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::double_pawn_push });

    auto captures = generator.generateLegalCaptures(board);
    ASSERT_EQ(captures.size(), 1);
    EXPECT_EQ(captures[0].from, Square::e4);
    EXPECT_EQ(captures[0].to, Square::d5);
    EXPECT_EQ(captures[0].flag, MoveFlag::capture);
}