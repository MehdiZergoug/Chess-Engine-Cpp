#include <gtest/gtest.h>
#include <sstream>
#include <string>
#include "Board.hpp"
#include "UciClient.hpp"

TEST(UciTest, RespondsToUciAndIsReady) {
    std::istringstream input("uci\nisready\nquit\n");
    std::ostringstream output;

    UciClient uci(input, output);
    uci.run();

    std::string out = output.str();
    EXPECT_NE(out.find("id name ChessEngine"), std::string::npos);
    EXPECT_NE(out.find("uciok"), std::string::npos);
    EXPECT_NE(out.find("readyok"), std::string::npos);
}

TEST(UciTest, LoadsValidFenAndRejectsInvalidFen) {
    Board board;

    EXPECT_TRUE(board.loadFromFEN("rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1"));
    EXPECT_EQ(board.getSideToMove(), Color::black);
    EXPECT_EQ(board.pieceAt(Square::e4), Piece::w_pawn);
    EXPECT_EQ(board.pieceAt(Square::e2), Piece::empty_sqr);
    EXPECT_EQ(board.getEnPassantSquare(), Square::e3);

    EXPECT_FALSE(board.loadFromFEN("invalid_fen_string"));
    EXPECT_EQ(board.pieceAt(Square::e4), Piece::w_pawn);
}

TEST(UciTest, PlaysBestMoveFromStartposWithMoves) {
    std::istringstream input(
        "ucinewgame\n"
        "position startpos moves e2e4 e7e5\n"
        "go movetime 150\n"
        "quit\n"
    );
    std::ostringstream output;

    UciClient uci(input, output);
    uci.run();

    std::string out = output.str();
    EXPECT_NE(out.find("bestmove "), std::string::npos);
    EXPECT_EQ(out.find("bestmove 0000"), std::string::npos);
}

TEST(UciTest, FindsCheckmateInOneViaFen) {
    std::istringstream input(
        "ucinewgame\n"
        "position fen rnbqkbnr/pppp1ppp/8/4p3/6P1/5P2/PPPPP2P/RNBQKBNR b KQkq - 0 2\n"
        "go depth 2\n"
        "quit\n"
    );
    std::ostringstream output;

    UciClient uci(input, output);
    uci.run();

    EXPECT_NE(output.str().find("bestmove d8h4"), std::string::npos);
}