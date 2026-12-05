#include <gtest/gtest.h>
#include "Board.hpp"

TEST(BoardTest, InitialPositionIsValid) {
    Board board;

    EXPECT_EQ(board.getSideToMove(), Color::white);
    EXPECT_EQ(board.pieceAt(Square::e1), Piece::w_king);
    EXPECT_EQ(board.pieceAt(Square::d8), Piece::b_queen);
    EXPECT_EQ(board.pieceAt(Square::e4), Piece::empty_sqr);
    EXPECT_EQ(board.pieceAt(Square::no_sqr), Piece::empty_sqr);

    EXPECT_TRUE(board.canCastle(CastlingRight::w_kingside));
    EXPECT_TRUE(board.canCastle(CastlingRight::w_queenside));
    EXPECT_TRUE(board.canCastle(CastlingRight::b_kingside));
    EXPECT_TRUE(board.canCastle(CastlingRight::b_queenside));

    EXPECT_EQ(board.getEnPassantSquare(), Square::no_sqr);
    EXPECT_FALSE(board.isInCheck(Color::white));
    EXPECT_FALSE(board.isInCheck(Color::black));
}

TEST(BoardTest, MakeAndUnmakeMoveRestoresExactState) {
    Board board;

    Move e4{ Square::e2, Square::e4, Piece::w_pawn, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::double_pawn_push };
    board.makeMove(e4);

    EXPECT_EQ(board.getSideToMove(), Color::black);
    EXPECT_EQ(board.pieceAt(Square::e4), Piece::w_pawn);
    EXPECT_EQ(board.pieceAt(Square::e2), Piece::empty_sqr);
    EXPECT_EQ(board.getEnPassantSquare(), Square::e3);

    board.unmakeMove();

    EXPECT_EQ(board.getSideToMove(), Color::white);
    EXPECT_EQ(board.pieceAt(Square::e2), Piece::w_pawn);
    EXPECT_EQ(board.pieceAt(Square::e4), Piece::empty_sqr);
    EXPECT_EQ(board.getEnPassantSquare(), Square::no_sqr);
}

TEST(BoardTest, KingsideCastleUpdatesPiecesAndRemovesRights) {
    Board board;

    board.makeMove({ Square::e2, Square::e4, Piece::w_pawn,   Piece::empty_sqr, Piece::empty_sqr, MoveFlag::double_pawn_push });
    board.makeMove({ Square::e7, Square::e5, Piece::b_pawn,   Piece::empty_sqr, Piece::empty_sqr, MoveFlag::double_pawn_push });
    board.makeMove({ Square::g1, Square::f3, Piece::w_knight, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::quiet });
    board.makeMove({ Square::b8, Square::c6, Piece::b_knight, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::quiet });
    board.makeMove({ Square::f1, Square::c4, Piece::w_bishop, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::quiet });
    board.makeMove({ Square::f8, Square::c5, Piece::b_bishop, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::quiet });

    // O-O
    board.makeMove({ Square::e1, Square::g1, Piece::w_king, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::king_castle });

    EXPECT_EQ(board.pieceAt(Square::g1), Piece::w_king);
    EXPECT_EQ(board.pieceAt(Square::f1), Piece::w_rook);
    EXPECT_EQ(board.pieceAt(Square::e1), Piece::empty_sqr);
    EXPECT_EQ(board.pieceAt(Square::h1), Piece::empty_sqr);

    EXPECT_FALSE(board.canCastle(CastlingRight::w_kingside));
    EXPECT_FALSE(board.canCastle(CastlingRight::w_queenside));
    EXPECT_TRUE(board.canCastle(CastlingRight::b_kingside));
    EXPECT_TRUE(board.canCastle(CastlingRight::b_queenside));

    // reverse 7 demi-coups
    for (int i = 0; i < 7; ++i) {
        board.unmakeMove();
    }

    EXPECT_EQ(board.pieceAt(Square::e1), Piece::w_king);
    EXPECT_EQ(board.pieceAt(Square::h1), Piece::w_rook);
    EXPECT_TRUE(board.canCastle(CastlingRight::w_kingside));
    EXPECT_TRUE(board.canCastle(CastlingRight::w_queenside));
    EXPECT_EQ(board.getSideToMove(), Color::white);
}

TEST(BoardTest, ScholarsMateDetectsCheck) {
    Board board;

    board.makeMove({ Square::e2, Square::e4, Piece::w_pawn,   Piece::empty_sqr, Piece::empty_sqr, MoveFlag::double_pawn_push });
    board.makeMove({ Square::e7, Square::e5, Piece::b_pawn,   Piece::empty_sqr, Piece::empty_sqr, MoveFlag::double_pawn_push });
    board.makeMove({ Square::f1, Square::c4, Piece::w_bishop, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::quiet });
    board.makeMove({ Square::b8, Square::c6, Piece::b_knight, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::quiet });
    board.makeMove({ Square::d1, Square::h5, Piece::w_queen,  Piece::empty_sqr, Piece::empty_sqr, MoveFlag::quiet });
    board.makeMove({ Square::g8, Square::f6, Piece::b_knight, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::quiet });
    board.makeMove({ Square::h5, Square::f7, Piece::w_queen,  Piece::b_pawn,    Piece::empty_sqr, MoveFlag::capture });

    EXPECT_TRUE(board.isInCheck(Color::black));
    EXPECT_FALSE(board.isInCheck(Color::white));
}