#pragma once

#include <array>
#include <bitset>
#include <cstdint>
#include <string>
#include <vector>
#include "Types.hpp"

class Board {
private:
    std::array<BitBoard, 13> pieceBitboards;

    Color sideToMove{ Color::white };
    std::bitset<4> castlingPermissions{ 0b1111 };
    Square enPassantSquare{ Square::no_sqr };
    int halfMoveClock{ 0 };
    int fullMoveNumber{ 1 };

    static constexpr uint8_t getCastlingMask(int sq) {
        switch (sq) {
            case Square::e1: return 0b1100;
            case Square::h1: return 0b1110;
            case Square::a1: return 0b1101;
            case Square::e8: return 0b0011;
            case Square::h8: return 0b1011;
            case Square::a8: return 0b0111;
            default:         return 0b1111;
        }
    }

    std::vector<UndoState> history;

public:
    Board();

    bool loadFromFEN(const std::string& fen);

    BitBoard getWhitePieces() const;
    BitBoard getBlackPieces() const;
    BitBoard getAllPieces() const;
    BitBoard getEmptySquares() const;
    BitBoard getPieceBitboard(Piece p) const;

    Color getSideToMove() const;
    Square getEnPassantSquare() const;
    bool canCastle(CastlingRight right) const;

    Piece pieceAt(Square sq) const;
    bool isSquareAttacked(Square sq, Color bySide) const;
    bool isInCheck(Color side) const;

    void makeMove(const Move& move);
    void unmakeMove();
    void makeNullMove();
    void unmakeNullMove();
    bool isMoveValid(const Move& move) const;

    void print() const;
};