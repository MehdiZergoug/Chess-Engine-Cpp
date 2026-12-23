#include "Board.hpp"
#include <bit>
#include <iostream>
#include <sstream>

Board::Board() {
    pieceBitboards[Piece::w_pawn]    = BitBoard{ 0x000000000000FF00ULL };
    pieceBitboards[Piece::w_knight]  = BitBoard{ (1ULL << Square::b1) | (1ULL << Square::g1) };
    pieceBitboards[Piece::w_bishop]  = BitBoard{ (1ULL << Square::c1) | (1ULL << Square::f1) };
    pieceBitboards[Piece::w_rook]    = BitBoard{ (1ULL << Square::a1) | (1ULL << Square::h1) };
    pieceBitboards[Piece::w_queen]   = BitBoard{ (1ULL << Square::d1) };
    pieceBitboards[Piece::w_king]    = BitBoard{ (1ULL << Square::e1) };

    pieceBitboards[Piece::b_pawn]    = BitBoard{ 0x00FF000000000000ULL };
    pieceBitboards[Piece::b_knight]  = BitBoard{ (1ULL << Square::b8) | (1ULL << Square::g8) };
    pieceBitboards[Piece::b_bishop]  = BitBoard{ (1ULL << Square::c8) | (1ULL << Square::f8) };
    pieceBitboards[Piece::b_rook]    = BitBoard{ (1ULL << Square::a8) | (1ULL << Square::h8) };
    pieceBitboards[Piece::b_queen]   = BitBoard{ (1ULL << Square::d8) };
    pieceBitboards[Piece::b_king]    = BitBoard{ (1ULL << Square::e8) };

    pieceBitboards[Piece::empty_sqr] = BitBoard{ 0x0000FFFFFFFF0000ULL };
}

bool Board::loadFromFEN(const std::string& fen) {
    std::istringstream iss(fen);
    std::string placement, activeColor, castling, enPassant;

    if (!(iss >> placement >> activeColor >> castling >> enPassant)) {
        return false;
    }

    std::array<BitBoard, 13> newBitboards{};
    int rank = 7;
    int file = 0;

    for (char c : placement) {
        if (c == '/') {
            if (file != 8 || rank == 0) {
                return false;
            }
            --rank;
            file = 0;
            continue;
        }

        if (c >= '1' && c <= '8') {
            file += (c - '0');
            if (file > 8) {
                return false;
            }
            continue;
        }

        if (file >= 8) {
            return false;
        }

        Piece piece = Piece::empty_sqr;
        switch (c) {
            case 'P': piece = Piece::w_pawn;   break;
            case 'N': piece = Piece::w_knight; break;
            case 'B': piece = Piece::w_bishop; break;
            case 'R': piece = Piece::w_rook;   break;
            case 'Q': piece = Piece::w_queen;  break;
            case 'K': piece = Piece::w_king;   break;
            case 'p': piece = Piece::b_pawn;   break;
            case 'n': piece = Piece::b_knight; break;
            case 'b': piece = Piece::b_bishop; break;
            case 'r': piece = Piece::b_rook;   break;
            case 'q': piece = Piece::b_queen;  break;
            case 'k': piece = Piece::b_king;   break;
            default:  return false;
        }

        newBitboards[piece].set(rank * 8 + file);
        ++file;
    }

    if (rank != 0 || file != 8) {
        return false;
    }

    Color newSide = Color::white;
    if (activeColor == "w") {
        newSide = Color::white;
    } else if (activeColor == "b") {
        newSide = Color::black;
    } else {
        return false;
    }

    std::bitset<4> newCastling{ 0 };
    if (castling != "-") {
        for (char c : castling) {
            switch (c) {
                case 'K': newCastling.set(CastlingRight::w_kingside);  break;
                case 'Q': newCastling.set(CastlingRight::w_queenside); break;
                case 'k': newCastling.set(CastlingRight::b_kingside);  break;
                case 'q': newCastling.set(CastlingRight::b_queenside); break;
                default:  return false;
            }
        }
    }

    Square newEnPassant = Square::no_sqr;
    if (enPassant != "-") {
        if (enPassant.size() != 2 ||
            enPassant[0] < 'a' || enPassant[0] > 'h' ||
            enPassant[1] < '1' || enPassant[1] > '8') {
            return false;
        }
        int epFile = enPassant[0] - 'a';
        int epRank = enPassant[1] - '1';
        newEnPassant = static_cast<Square>(epRank * 8 + epFile);
    }

    int newHalfMove = 0;
    int newFullMove = 1;
    if (iss >> newHalfMove) {
        if (newHalfMove < 0) {
            return false;
        }
        if (iss >> newFullMove && newFullMove < 1) {
            return false;
        }
    }

    BitBoard occupied{};
    for (int p = Piece::w_pawn; p <= Piece::b_king; ++p) {
        occupied |= newBitboards[p];
    }
    newBitboards[Piece::empty_sqr] = ~occupied;

    pieceBitboards      = newBitboards;
    sideToMove          = newSide;
    castlingPermissions = newCastling;
    enPassantSquare     = newEnPassant;
    halfMoveClock       = newHalfMove;
    fullMoveNumber      = newFullMove;
    history.clear();

    return true;
}

BitBoard Board::getWhitePieces() const {
    return BitBoard{
        pieceBitboards[Piece::w_pawn]   |
        pieceBitboards[Piece::w_knight] |
        pieceBitboards[Piece::w_bishop] |
        pieceBitboards[Piece::w_rook]   |
        pieceBitboards[Piece::w_queen]  |
        pieceBitboards[Piece::w_king]
    };
}

BitBoard Board::getBlackPieces() const {
    return BitBoard{
        pieceBitboards[Piece::b_pawn]   |
        pieceBitboards[Piece::b_knight] |
        pieceBitboards[Piece::b_bishop] |
        pieceBitboards[Piece::b_rook]   |
        pieceBitboards[Piece::b_queen]  |
        pieceBitboards[Piece::b_king]
    };
}

BitBoard Board::getAllPieces() const {
    return BitBoard{ ~pieceBitboards[Piece::empty_sqr] };
}

BitBoard Board::getEmptySquares() const {
    return pieceBitboards[Piece::empty_sqr];
}

BitBoard Board::getPieceBitboard(Piece p) const {
    return pieceBitboards[p];
}

Color Board::getSideToMove() const {
    return sideToMove;
}

Square Board::getEnPassantSquare() const {
    return enPassantSquare;
}

bool Board::canCastle(CastlingRight right) const {
    return castlingPermissions.test(right);
}

Piece Board::pieceAt(Square sq) const {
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

bool Board::isSquareAttacked(Square sq, Color bySide) const {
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

bool Board::isInCheck(Color side) const {
    Piece kingPiece = (side == Color::white) ? Piece::w_king : Piece::b_king;
    uint64_t kingBB = pieceBitboards[kingPiece].to_ullong();

    if (kingBB == 0) {
        return false;
    }

    Square kingSq = static_cast<Square>(std::countr_zero(kingBB));
    Color enemySide = (side == Color::white) ? Color::black : Color::white;

    return isSquareAttacked(kingSq, enemySide);
}

void Board::makeMove(const Move& move) {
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

    //update castling permissions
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

void Board::unmakeMove() {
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

void Board::makeNullMove() {
    UndoState undo{};
    undo.previousCastlingPermissions = castlingPermissions;
    undo.previousEnPassantSquare = enPassantSquare;
    undo.previousHalfMoveClock = halfMoveClock;
    history.push_back(undo);

    enPassantSquare = Square::no_sqr;
    sideToMove = (sideToMove == Color::white) ? Color::black : Color::white;
}

void Board::unmakeNullMove() {
    if (history.empty()) {
        return;
    }

    const UndoState undo = history.back();
    history.pop_back();

    sideToMove = (sideToMove == Color::white) ? Color::black : Color::white;
    castlingPermissions = undo.previousCastlingPermissions;
    enPassantSquare = undo.previousEnPassantSquare;
    halfMoveClock = undo.previousHalfMoveClock;
}

bool Board::isMoveValid(const Move& move) const {
    (void)move;
    return true;
}

void Board::print() const {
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