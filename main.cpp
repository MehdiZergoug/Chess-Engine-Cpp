#include <array>
#include <bit>
#include <bitset>
#include <cstdint>
#include <iostream>
#include <vector>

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

    BitBoard getPieceBitboard(Piece p) const {
        return pieceBitboards[p];
    }

    Color getSideToMove() const {
        return sideToMove;
    }

    Square getEnPassantSquare() const {
        return enPassantSquare;
    }

    bool canCastle(CastlingRight right) const {
        return castlingPermissions.test(right);
    }

    Piece pieceAt(Square sq) const {
        if (sq == Square::no_sqr || pieceBitboards[Piece::empty_sqr].test(sq)) {
            return Piece::empty_sqr;
        }

        for (int p = Piece::w_pawn; p <= Piece::b_king; ++p) {
            if (pieceBitboards[p].test(sq)) {
                return static_cast<Piece>(p);
            }
        }

        return Piece::empty_sqr;
    }

    bool isSquareAttacked(Square sq, Color bySide) const {
        if (sq == Square::no_sqr) {
            return false;
        }

        const int target = static_cast<int>(sq);
        const int targetRank = target / 8;
        const int targetFile = target % 8;
        const BitBoard occupied = getAllPieces();

        BitBoard pawns;
        BitBoard knights;
        BitBoard bishops;
        BitBoard rooks;
        BitBoard queens;
        BitBoard king;

        if (bySide == Color::white) {
            pawns   = pieceBitboards[Piece::w_pawn];
            knights = pieceBitboards[Piece::w_knight];
            bishops = pieceBitboards[Piece::w_bishop];
            rooks   = pieceBitboards[Piece::w_rook];
            queens  = pieceBitboards[Piece::w_queen];
            king    = pieceBitboards[Piece::w_king];
        } else {
            pawns   = pieceBitboards[Piece::b_pawn];
            knights = pieceBitboards[Piece::b_knight];
            bishops = pieceBitboards[Piece::b_bishop];
            rooks   = pieceBitboards[Piece::b_rook];
            queens  = pieceBitboards[Piece::b_queen];
            king    = pieceBitboards[Piece::b_king];
        }

        if (bySide == Color::white) {
            if (targetRank > 0 && targetFile > 0 && pawns.test(target - 9)) {
                return true;
            }
            if (targetRank > 0 && targetFile < 7 && pawns.test(target - 7)) {
                return true;
            }
        } else {
            if (targetRank < 7 && targetFile > 0 && pawns.test(target + 7)) {
                return true;
            }
            if (targetRank < 7 && targetFile < 7 && pawns.test(target + 9)) {
                return true;
            }
        }

        const int knightOffsets[8][2] = {
            { -2, -1 }, { -2,  1 }, { -1, -2 }, { -1,  2 },
            {  1, -2 }, {  1,  2 }, {  2, -1 }, {  2,  1 }
        };

        for (int i = 0; i < 8; ++i) {
            int r = targetRank + knightOffsets[i][0];
            int f = targetFile + knightOffsets[i][1];

            if (r >= 0 && r < 8 && f >= 0 && f < 8) {
                int currSq = r * 8 + f;
                if (knights.test(currSq)) {
                    return true;
                }
            }
        }

        const int kingOffsets[8][2] = {
            { -1, -1 }, { -1,  0 }, { -1,  1 },
            {  0, -1 },             {  0,  1 },
            {  1, -1 }, {  1,  0 }, {  1,  1 }
        };

        for (int i = 0; i < 8; ++i) {
            int r = targetRank + kingOffsets[i][0];
            int f = targetFile + kingOffsets[i][1];

            if (r >= 0 && r < 8 && f >= 0 && f < 8) {
                int currSq = r * 8 + f;
                if (king.test(currSq)) {
                    return true;
                }
            }
        }

        const BitBoard orthoSliders = rooks | queens;
        const int orthoDirs[4][2] = {
            {  1,  0 },
            { -1,  0 },
            {  0,  1 },
            {  0, -1 }
        };

        for (int i = 0; i < 4; ++i) {
            int r = targetRank + orthoDirs[i][0];
            int f = targetFile + orthoDirs[i][1];

            while (r >= 0 && r < 8 && f >= 0 && f < 8) {
                int currSq = r * 8 + f;

                if (occupied.test(currSq)) {
                    if (orthoSliders.test(currSq)) {
                        return true;
                    }
                    break;
                }

                r += orthoDirs[i][0];
                f += orthoDirs[i][1];
            }
        }

        const BitBoard diagSliders = bishops | queens;
        const int diagDirs[4][2] = {
            {  1,  1 },
            {  1, -1 },
            { -1,  1 },
            { -1, -1 }
        };

        for (int i = 0; i < 4; ++i) {
            int r = targetRank + diagDirs[i][0];
            int f = targetFile + diagDirs[i][1];

            while (r >= 0 && r < 8 && f >= 0 && f < 8) {
                int currSq = r * 8 + f;

                if (occupied.test(currSq)) {
                    if (diagSliders.test(currSq)) {
                        return true;
                    }
                    break;
                }

                r += diagDirs[i][0];
                f += diagDirs[i][1];
            }
        }

        return false;
    }

    bool isInCheck(Color side) const {
        Piece kingPiece = (side == Color::white) ? Piece::w_king : Piece::b_king;
        uint64_t kingBB = pieceBitboards[kingPiece].to_ullong();

        if (kingBB == 0) {
            return false;
        }

        Square kingSq = static_cast<Square>(std::countr_zero(kingBB));
        Color enemySide = (side == Color::white) ? Color::black : Color::white;

        return isSquareAttacked(kingSq, enemySide);
    }

    void makeMove(const Move& move) {
        UndoState undo;
        undo.move = move;
        undo.previousCastlingPermissions = castlingPermissions;
        undo.previousEnPassantSquare = enPassantSquare;
        undo.previousHalfMoveClock = halfMoveClock;
        history.push_back(undo);

        enPassantSquare = Square::no_sqr;

        switch (move.flag) {
            case MoveFlag::quiet:
                pieceBitboards[move.movedPiece].flip(move.from);
                pieceBitboards[move.movedPiece].flip(move.to);
                pieceBitboards[Piece::empty_sqr].flip(move.from);
                pieceBitboards[Piece::empty_sqr].flip(move.to);
                break;

            case MoveFlag::capture:
                pieceBitboards[move.movedPiece].flip(move.from);
                pieceBitboards[move.movedPiece].flip(move.to);
                pieceBitboards[move.capturedPiece].flip(move.to);
                pieceBitboards[Piece::empty_sqr].flip(move.from);
                break;

            case MoveFlag::double_pawn_push:
                pieceBitboards[move.movedPiece].flip(move.from);
                pieceBitboards[move.movedPiece].flip(move.to);
                pieceBitboards[Piece::empty_sqr].flip(move.from);
                pieceBitboards[Piece::empty_sqr].flip(move.to);
                enPassantSquare = static_cast<Square>(static_cast<int>(move.to) +
                    (sideToMove == Color::white ? -8 : 8));
                break;

            case MoveFlag::en_passant: {
                pieceBitboards[move.movedPiece].flip(move.from);
                pieceBitboards[move.movedPiece].flip(move.to);

                Square capturedSq = static_cast<Square>(static_cast<int>(move.to) +
                    (sideToMove == Color::white ? -8 : 8));
                Piece capturedPawn = (sideToMove == Color::white) ? Piece::b_pawn : Piece::w_pawn;

                pieceBitboards[capturedPawn].flip(capturedSq);
                pieceBitboards[Piece::empty_sqr].flip(move.from);
                pieceBitboards[Piece::empty_sqr].flip(move.to);
                pieceBitboards[Piece::empty_sqr].flip(capturedSq);
                break;
            }

            case MoveFlag::king_castle:
                pieceBitboards[move.movedPiece].flip(move.from);
                pieceBitboards[move.movedPiece].flip(move.to);
                pieceBitboards[Piece::empty_sqr].flip(move.from);
                pieceBitboards[Piece::empty_sqr].flip(move.to);

                if (sideToMove == Color::white) {
                    pieceBitboards[Piece::w_rook].flip(Square::h1);
                    pieceBitboards[Piece::w_rook].flip(Square::f1);
                    pieceBitboards[Piece::empty_sqr].flip(Square::h1);
                    pieceBitboards[Piece::empty_sqr].flip(Square::f1);
                } else {
                    pieceBitboards[Piece::b_rook].flip(Square::h8);
                    pieceBitboards[Piece::b_rook].flip(Square::f8);
                    pieceBitboards[Piece::empty_sqr].flip(Square::h8);
                    pieceBitboards[Piece::empty_sqr].flip(Square::f8);
                }
                break;

            case MoveFlag::queen_castle:
                pieceBitboards[move.movedPiece].flip(move.from);
                pieceBitboards[move.movedPiece].flip(move.to);
                pieceBitboards[Piece::empty_sqr].flip(move.from);
                pieceBitboards[Piece::empty_sqr].flip(move.to);

                if (sideToMove == Color::white) {
                    pieceBitboards[Piece::w_rook].flip(Square::a1);
                    pieceBitboards[Piece::w_rook].flip(Square::d1);
                    pieceBitboards[Piece::empty_sqr].flip(Square::a1);
                    pieceBitboards[Piece::empty_sqr].flip(Square::d1);
                } else {
                    pieceBitboards[Piece::b_rook].flip(Square::a8);
                    pieceBitboards[Piece::b_rook].flip(Square::d8);
                    pieceBitboards[Piece::empty_sqr].flip(Square::a8);
                    pieceBitboards[Piece::empty_sqr].flip(Square::d8);
                }
                break;

            case MoveFlag::promotion:
                pieceBitboards[move.movedPiece].flip(move.from);
                pieceBitboards[Piece::empty_sqr].flip(move.from);

                if (move.capturedPiece != Piece::empty_sqr) {
                    pieceBitboards[move.capturedPiece].flip(move.to);
                } else {
                    pieceBitboards[Piece::empty_sqr].flip(move.to);
                }

                pieceBitboards[move.promotedPiece].flip(move.to);
                break;
        }

        castlingPermissions &= std::bitset<4>(getCastlingMask(move.from) & getCastlingMask(move.to));

        if (move.movedPiece == Piece::w_pawn || move.movedPiece == Piece::b_pawn ||
            move.capturedPiece != Piece::empty_sqr) {
            halfMoveClock = 0;
        } else {
            halfMoveClock++;
        }

        if (sideToMove == Color::black) {
            fullMoveNumber++;
        }

        sideToMove = (sideToMove == Color::white) ? Color::black : Color::white;
    }

    void unmakeMove() {
        if (history.empty()) {
            return;
        }

        const UndoState undo = history.back();
        history.pop_back();
        const Move& move = undo.move;

        sideToMove = (sideToMove == Color::white) ? Color::black : Color::white;

        if (sideToMove == Color::black) {
            fullMoveNumber--;
        }

        castlingPermissions = undo.previousCastlingPermissions;
        enPassantSquare     = undo.previousEnPassantSquare;
        halfMoveClock       = undo.previousHalfMoveClock;

        switch (move.flag) {
            case MoveFlag::quiet:
            case MoveFlag::double_pawn_push:
                pieceBitboards[move.movedPiece].reset(move.to);
                pieceBitboards[move.movedPiece].set(move.from);
                pieceBitboards[Piece::empty_sqr].set(move.to);
                pieceBitboards[Piece::empty_sqr].reset(move.from);
                break;

            case MoveFlag::capture:
                pieceBitboards[move.movedPiece].reset(move.to);
                pieceBitboards[move.movedPiece].set(move.from);
                pieceBitboards[move.capturedPiece].set(move.to);
                pieceBitboards[Piece::empty_sqr].reset(move.from);
                break;

            case MoveFlag::en_passant: {
                pieceBitboards[move.movedPiece].reset(move.to);
                pieceBitboards[move.movedPiece].set(move.from);

                Square capturedSq = static_cast<Square>(static_cast<int>(move.to) +
                    (sideToMove == Color::white ? -8 : 8));
                Piece capturedPawn = (sideToMove == Color::white) ? Piece::b_pawn : Piece::w_pawn;

                pieceBitboards[capturedPawn].set(capturedSq);
                pieceBitboards[Piece::empty_sqr].set(move.to);
                pieceBitboards[Piece::empty_sqr].reset(move.from);
                pieceBitboards[Piece::empty_sqr].reset(capturedSq);
                break;
            }

            case MoveFlag::king_castle:
                pieceBitboards[move.movedPiece].reset(move.to);
                pieceBitboards[move.movedPiece].set(move.from);
                pieceBitboards[Piece::empty_sqr].set(move.to);
                pieceBitboards[Piece::empty_sqr].reset(move.from);

                if (sideToMove == Color::white) {
                    pieceBitboards[Piece::w_rook].reset(Square::f1);
                    pieceBitboards[Piece::w_rook].set(Square::h1);
                    pieceBitboards[Piece::empty_sqr].set(Square::f1);
                    pieceBitboards[Piece::empty_sqr].reset(Square::h1);
                } else {
                    pieceBitboards[Piece::b_rook].reset(Square::f8);
                    pieceBitboards[Piece::b_rook].set(Square::h8);
                    pieceBitboards[Piece::empty_sqr].set(Square::f8);
                    pieceBitboards[Piece::empty_sqr].reset(Square::h8);
                }
                break;

            case MoveFlag::queen_castle:
                pieceBitboards[move.movedPiece].reset(move.to);
                pieceBitboards[move.movedPiece].set(move.from);
                pieceBitboards[Piece::empty_sqr].set(move.to);
                pieceBitboards[Piece::empty_sqr].reset(move.from);

                if (sideToMove == Color::white) {
                    pieceBitboards[Piece::w_rook].reset(Square::d1);
                    pieceBitboards[Piece::w_rook].set(Square::a1);
                    pieceBitboards[Piece::empty_sqr].set(Square::d1);
                    pieceBitboards[Piece::empty_sqr].reset(Square::a1);
                } else {
                    pieceBitboards[Piece::b_rook].reset(Square::d8);
                    pieceBitboards[Piece::b_rook].set(Square::a8);
                    pieceBitboards[Piece::empty_sqr].set(Square::d8);
                    pieceBitboards[Piece::empty_sqr].reset(Square::a8);
                }
                break;

            case MoveFlag::promotion:
                pieceBitboards[move.promotedPiece].reset(move.to);
                pieceBitboards[move.movedPiece].set(move.from);
                pieceBitboards[Piece::empty_sqr].reset(move.from);

                if (move.capturedPiece != Piece::empty_sqr) {
                    pieceBitboards[move.capturedPiece].set(move.to);
                } else {
                    pieceBitboards[Piece::empty_sqr].set(move.to);
                }
                break;
        }
    }

    bool isMoveValid(const Move& move) const {
        (void)move;
        return true;
    }

    void print() const {
        constexpr std::array<char, 13> pieceSymbols = {
            'P', 'N', 'B', 'R', 'Q', 'K',
            'p', 'n', 'b', 'r', 'q', 'k',
            '.'
        };

        std::cout << "\n  +-----------------+\n";

        for (int rank = 7; rank >= 0; --rank) {
            std::cout << (rank + 1) << " | ";

            for (int file = 0; file < 8; ++file) {
                Square sq = static_cast<Square>(rank * 8 + file);
                Piece p = pieceAt(sq);
                std::cout << pieceSymbols[p] << ' ';
            }

            std::cout << "|\n";
        }

        std::cout << "  +-----------------+\n";
        std::cout << "    a b c d e f g h\n\n";

        std::cout << "Trait      : " << (sideToMove == Color::white ? "Blancs" : "Noirs") << '\n';
        std::cout << "Roques     : ";
        std::cout << (canCastle(CastlingRight::w_kingside) ? 'K' : '-');
        std::cout << (canCastle(CastlingRight::w_queenside) ? 'Q' : '-');
        std::cout << (canCastle(CastlingRight::b_kingside) ? 'k' : '-');
        std::cout << (canCastle(CastlingRight::b_queenside) ? 'q' : '-') << '\n';

        std::cout << "En passant : ";
        if (enPassantSquare == Square::no_sqr) {
            std::cout << "aucune\n";
        } else {
            std::cout << static_cast<int>(enPassantSquare) << '\n';
        }

        std::cout << "Demi-coups : " << halfMoveClock << " | Tour : " << fullMoveNumber << "\n\n";
    }
};

int main() {
    Board board;
    return 0;
}