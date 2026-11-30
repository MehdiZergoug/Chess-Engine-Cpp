#include <bitset>
#include <array>

using BitBoard = std::bitset<64>;

enum Color {
    white, black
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
    a8, b8, c8, d8, e8, f8, g8, h8
};

class Board {
private:
    std::array<BitBoard, 13> pieceBitboards;
public:
    Board() {
        pieceBitboards[Piece::w_pawn]      = BitBoard{ 0x000000000000FF00ULL };
        pieceBitboards[Piece::w_knight]    = BitBoard{ (1ULL << Square::b1) | (1ULL << Square::g1) };
        pieceBitboards[Piece::w_bishop]    = BitBoard{ (1ULL << Square::c1) | (1ULL << Square::f1) };
        pieceBitboards[Piece::w_rook]      = BitBoard{ (1ULL << Square::a1) | (1ULL << Square::h1) };
        pieceBitboards[Piece::w_queen]     = BitBoard{ (1ULL << Square::d1) };
        pieceBitboards[Piece::w_king]      = BitBoard{ (1ULL << Square::e1) };

        pieceBitboards[Piece::b_pawn]      = BitBoard{ 0x00FF000000000000ULL };
        pieceBitboards[Piece::b_knight]    = BitBoard{ (1ULL << Square::b8) | (1ULL << Square::g8) };
        pieceBitboards[Piece::b_bishop]    = BitBoard{ (1ULL << Square::c8) | (1ULL << Square::f8) };
        pieceBitboards[Piece::b_rook]      = BitBoard{ (1ULL << Square::a8) | (1ULL << Square::h8) };
        pieceBitboards[Piece::b_queen]     = BitBoard{ (1ULL << Square::d8) };
        pieceBitboards[Piece::b_king]      = BitBoard{ (1ULL << Square::e8) };

        pieceBitboards[Piece::empty_sqr]   = BitBoard{ 0x0000FFFFFFFF0000ULL };
    }
    

    BitBoard getWhitePieces() const {
        return BitBoard{
            pieceBitboards[Piece::w_pawn]   |
            pieceBitboards[Piece::w_knight] |
            pieceBitboards[Piece::w_bishop] |
            pieceBitboards[Piece::w_rook]   |
            pieceBitboards[Piece::w_queen]  |
            pieceBitboards[Piece::w_king]
        };
    }

    BitBoard getBlackPieces() const {
        return BitBoard{
            pieceBitboards[Piece::b_pawn]   |
            pieceBitboards[Piece::b_knight] |
            pieceBitboards[Piece::b_bishop] |
            pieceBitboards[Piece::b_rook]   |
            pieceBitboards[Piece::b_queen]  |
            pieceBitboards[Piece::b_king]
        };
    }

    BitBoard getAllPieces() const {
        return BitBoard{ ~pieceBitboards[Piece::empty_sqr] };
    }

    BitBoard getEmptySquares() const {
        return pieceBitboards[Piece::empty_sqr];
    }
};

int main() {
    return 0;
}