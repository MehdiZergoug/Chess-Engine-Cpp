#pragma once

#include <bitset>

using BitBoard = std::bitset<64>;

enum Color {
    white,
    black
};

enum Piece {
    w_pawn, w_knight, w_bishop, w_rook, w_queen, w_king,
    b_pawn, b_knight, b_bishop, b_rook, b_queen, b_king,
    empty_sqr
};

enum Square : int {
    a1, b1, c1, d1, e1, f1, g1, h1,
    a2, b2, c2, d2, e2, f2, g2, h2,
    a3, b3, c3, d3, e3, f3, g3, h3,
    a4, b4, c4, d4, e4, f4, g4, h4,
    a5, b5, c5, d5, e5, f5, g5, h5,
    a6, b6, c6, d6, e6, f6, g6, h6,
    a7, b7, c7, d7, e7, f7, g7, h7,
    a8, b8, c8, d8, e8, f8, g8, h8,
    no_sqr = -1
};

enum CastlingRight {
    w_kingside,
    w_queenside,
    b_kingside,
    b_queenside
};

enum MoveFlag {
    quiet,
    capture,
    double_pawn_push,
    king_castle,
    queen_castle,
    en_passant,
    promotion
};

struct Move {
    Square from{ Square::no_sqr };
    Square to{ Square::no_sqr };
    Piece movedPiece{ Piece::empty_sqr };
    Piece capturedPiece{ Piece::empty_sqr };
    Piece promotedPiece{ Piece::empty_sqr };
    MoveFlag flag{ MoveFlag::quiet };
};

struct UndoState {
    Move move;
    std::bitset<4> previousCastlingPermissions;
    Square previousEnPassantSquare{ Square::no_sqr };
    int previousHalfMoveClock{ 0 };
};