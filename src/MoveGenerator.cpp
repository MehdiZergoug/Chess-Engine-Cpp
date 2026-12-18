#include "MoveGenerator.hpp"
#include <bit>
#include <cmath>
#include <cstdint>

#include "MoveGenerator.hpp"
#include <bit>
#include <cmath>
#include <cstdint>

void MoveGenerator::generateLegalMoves(Board& board, std::vector<Move>& outMoves) const {
    outMoves.clear();
    std::vector<Move> pseudoMoves;
    pseudoMoves.reserve(64);
    generatePseudoLegalMoves(board, pseudoMoves);

    Color currentSide = board.getSideToMove();
    for (const Move& move : pseudoMoves) {
        board.makeMove(move);
        if (!board.isInCheck(currentSide)) {
            outMoves.push_back(move);
        }
        board.unmakeMove();
    }
}

std::vector<Move> MoveGenerator::generateLegalMoves(Board& board) const {
    std::vector<Move> legalMoves;
    legalMoves.reserve(64);
    generateLegalMoves(board, legalMoves);
    return legalMoves;
}

void MoveGenerator::generatePseudoLegalMoves(const Board& board, std::vector<Move>& outMoves) const {
    outMoves.clear();
    generatePawnMoves(board, outMoves);
    generateKnightMoves(board, outMoves);
    generateBishopMoves(board, outMoves);
    generateRookMoves(board, outMoves);
    generateQueenMoves(board, outMoves);
    generateKingMoves(board, outMoves);
    generateCastlingMoves(board, outMoves);
}

std::vector<Move> MoveGenerator::generatePseudoLegalMoves(const Board& board) const {
    std::vector<Move> moves;
    moves.reserve(64);
    generatePseudoLegalMoves(board, moves);
    return moves;
}

void MoveGenerator::generateLegalCaptures(Board& board, std::vector<Move>& outMoves) const {
    outMoves.clear();
    std::vector<Move> pseudoMoves;
    pseudoMoves.reserve(64);
    generatePseudoLegalMoves(board, pseudoMoves);

    Color currentSide = board.getSideToMove();
    for (const Move& move : pseudoMoves) {
        bool isTactical = (move.flag == MoveFlag::capture)
                       || (move.flag == MoveFlag::en_passant)
                       || (move.flag == MoveFlag::promotion);
        if (!isTactical) {
            continue;
        }

        board.makeMove(move);
        if (!board.isInCheck(currentSide)) {
            outMoves.push_back(move);
        }
        board.unmakeMove();
    }
}

std::vector<Move> MoveGenerator::generateLegalCaptures(Board& board) const {
    std::vector<Move> captures;
    captures.reserve(32);
    generateLegalCaptures(board, captures);
    return captures;
}

void MoveGenerator::generatePawnMoves(const Board& board, std::vector<Move>& moves) const {
    bool isWhite = (board.getSideToMove() == Color::white);

    Piece pawnPiece = isWhite ? Piece::w_pawn : Piece::b_pawn;
    int forwardStep = isWhite ? 8 : -8;
    int startRank   = isWhite ? 1 : 6;
    int promoRank   = isWhite ? 7 : 0;
    int captureDirs[2] = { isWhite ? 7 : -9, isWhite ? 9 : -7 };

    BitBoard emptySquares = ~board.getAllPieces();
    BitBoard enemyPieces  = isWhite ? board.getBlackPieces() : board.getWhitePieces();
    Square epSquare       = board.getEnPassantSquare();

    auto addPromotions = [&](Square from, Square to, Piece captured) {
        Piece promoOptions[4] = {
            isWhite ? Piece::w_queen  : Piece::b_queen,
            isWhite ? Piece::w_rook   : Piece::b_rook,
            isWhite ? Piece::w_bishop : Piece::b_bishop,
            isWhite ? Piece::w_knight : Piece::b_knight
        };

        for (Piece promo : promoOptions) {
            moves.push_back(Move{ from, to, pawnPiece, captured, promo, MoveFlag::promotion });
        }
    };

    uint64_t pawns = board.getPieceBitboard(pawnPiece).to_ullong();
    while (pawns != 0) {
        int fromIdx  = std::countr_zero(pawns);
        Square from  = static_cast<Square>(fromIdx);
        int fromRank = fromIdx / 8;
        int fromFile = fromIdx % 8;

        int oneStepIdx = fromIdx + forwardStep;
        if (oneStepIdx >= 0 && oneStepIdx < 64 && emptySquares.test(oneStepIdx)) {
            Square to  = static_cast<Square>(oneStepIdx);
            int toRank = oneStepIdx / 8;

            if (toRank == promoRank) {
                addPromotions(from, to, Piece::empty_sqr);
            } else {
                moves.push_back(Move{ from, to, pawnPiece, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::quiet });

                if (fromRank == startRank) {
                    int twoStepsIdx = fromIdx + (2 * forwardStep);
                    if (emptySquares.test(twoStepsIdx)) {
                        Square doubleTo = static_cast<Square>(twoStepsIdx);
                        moves.push_back(Move{ from, doubleTo, pawnPiece, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::double_pawn_push });
                    }
                }
            }
        }

        for (int offset : captureDirs) {
            int targetIdx = fromIdx + offset;
            if (targetIdx < 0 || targetIdx >= 64) {
                continue;
            }

            int targetFile = targetIdx % 8;
            if (std::abs(targetFile - fromFile) != 1) {
                continue;
            }

            Square to      = static_cast<Square>(targetIdx);
            int targetRank = targetIdx / 8;

            if (enemyPieces.test(targetIdx)) {
                Piece captured = board.pieceAt(to);
                if (targetRank == promoRank) {
                    addPromotions(from, to, captured);
                } else {
                    moves.push_back(Move{ from, to, pawnPiece, captured, Piece::empty_sqr, MoveFlag::capture });
                }
            } else if (epSquare != Square::no_sqr && to == epSquare) {
                Piece capturedPawn = isWhite ? Piece::b_pawn : Piece::w_pawn;
                moves.push_back(Move{ from, to, pawnPiece, capturedPawn, Piece::empty_sqr, MoveFlag::en_passant });
            }
        }

        pawns &= (pawns - 1);
    }
}

void MoveGenerator::generateKnightMoves(const Board& board, std::vector<Move>& moves) const {
    constexpr int offsets[8] = { -17, -15, -10, -6, 6, 10, 15, 17 };

    bool isWhite      = (board.getSideToMove() == Color::white);
    Piece knightPiece = isWhite ? Piece::w_knight : Piece::b_knight;
    BitBoard allies   = isWhite ? board.getWhitePieces() : board.getBlackPieces();
    BitBoard enemies  = isWhite ? board.getBlackPieces() : board.getWhitePieces();

    uint64_t knights = board.getPieceBitboard(knightPiece).to_ullong();
    while (knights != 0) {
        int fromIdx  = std::countr_zero(knights);
        Square from  = static_cast<Square>(fromIdx);
        int fromFile = fromIdx % 8;

        for (int offset : offsets) {
            int targetIdx = fromIdx + offset;
            if (targetIdx < 0 || targetIdx >= 64) {
                continue;
            }

            int fileDiff = std::abs((targetIdx % 8) - fromFile);
            if (fileDiff == 0 || fileDiff > 2) {
                continue;
            }

            if (allies.test(targetIdx)) {
                continue;
            }

            Square to = static_cast<Square>(targetIdx);
            if (enemies.test(targetIdx)) {
                moves.push_back(Move{ from, to, knightPiece, board.pieceAt(to), Piece::empty_sqr, MoveFlag::capture });
            } else {
                moves.push_back(Move{ from, to, knightPiece, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::quiet });
            }
        }

        knights &= (knights - 1);
    }
}

void MoveGenerator::generateSlidingMoves(const Board& board, Piece piece, const int* directions, int dirCount, std::vector<Move>& moves) const {
    bool isWhite     = (board.getSideToMove() == Color::white);
    BitBoard allies  = isWhite ? board.getWhitePieces() : board.getBlackPieces();
    BitBoard enemies = isWhite ? board.getBlackPieces() : board.getWhitePieces();

    uint64_t pieces = board.getPieceBitboard(piece).to_ullong();
    while (pieces != 0) {
        int fromIdx = std::countr_zero(pieces);
        Square from = static_cast<Square>(fromIdx);

        for (int i = 0; i < dirCount; ++i) {
            int dir     = directions[i];
            int currIdx = fromIdx;

            while (true) {
                int prevFile = currIdx % 8;
                currIdx += dir;

                if (currIdx < 0 || currIdx >= 64) {
                    break;
                }

                int currFile = currIdx % 8;
                if (std::abs(currFile - prevFile) > 1) {
                    break;
                }

                if (allies.test(currIdx)) {
                    break;
                }

                Square to = static_cast<Square>(currIdx);
                if (enemies.test(currIdx)) {
                    moves.push_back(Move{ from, to, piece, board.pieceAt(to), Piece::empty_sqr, MoveFlag::capture });
                    break;
                }

                moves.push_back(Move{ from, to, piece, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::quiet });
            }
        }

        pieces &= (pieces - 1);
    }
}

void MoveGenerator::generateBishopMoves(const Board& board, std::vector<Move>& moves) const {
    constexpr int directions[4] = { -9, -7, 7, 9 };
    Piece piece = (board.getSideToMove() == Color::white) ? Piece::w_bishop : Piece::b_bishop;
    generateSlidingMoves(board, piece, directions, 4, moves);
}

void MoveGenerator::generateRookMoves(const Board& board, std::vector<Move>& moves) const {
    constexpr int directions[4] = { -8, -1, 1, 8 };
    Piece piece = (board.getSideToMove() == Color::white) ? Piece::w_rook : Piece::b_rook;
    generateSlidingMoves(board, piece, directions, 4, moves);
}

void MoveGenerator::generateQueenMoves(const Board& board, std::vector<Move>& moves) const {
    constexpr int directions[8] = { -9, -8, -7, -1, 1, 7, 8, 9 };
    Piece piece = (board.getSideToMove() == Color::white) ? Piece::w_queen : Piece::b_queen;
    generateSlidingMoves(board, piece, directions, 8, moves);
}

void MoveGenerator::generateKingMoves(const Board& board, std::vector<Move>& moves) const {
    constexpr int offsets[8] = { -9, -8, -7, -1, 1, 7, 8, 9 };

    bool isWhite     = (board.getSideToMove() == Color::white);
    Piece kingPiece  = isWhite ? Piece::w_king : Piece::b_king;
    BitBoard allies  = isWhite ? board.getWhitePieces() : board.getBlackPieces();
    BitBoard enemies = isWhite ? board.getBlackPieces() : board.getWhitePieces();

    uint64_t kingBB = board.getPieceBitboard(kingPiece).to_ullong();
    if (kingBB == 0) {
        return;
    }

    int fromIdx  = std::countr_zero(kingBB);
    Square from  = static_cast<Square>(fromIdx);
    int fromFile = fromIdx % 8;

    for (int offset : offsets) {
        int targetIdx = fromIdx + offset;
        if (targetIdx < 0 || targetIdx >= 64) {
            continue;
        }

        if (std::abs((targetIdx % 8) - fromFile) > 1) {
            continue;
        }

        if (allies.test(targetIdx)) {
            continue;
        }

        Square to = static_cast<Square>(targetIdx);
        if (enemies.test(targetIdx)) {
            moves.push_back(Move{ from, to, kingPiece, board.pieceAt(to), Piece::empty_sqr, MoveFlag::capture });
        } else {
            moves.push_back(Move{ from, to, kingPiece, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::quiet });
        }
    }
}

void MoveGenerator::generateCastlingMoves(const Board& board, std::vector<Move>& moves) const {
    Color side   = board.getSideToMove();
    BitBoard occ = board.getAllPieces();

    if (side == Color::white) {
        if (board.canCastle(CastlingRight::w_kingside)) {
            bool pathEmpty = !occ.test(Square::f1) && !occ.test(Square::g1);
            bool pathSafe  = !board.isSquareAttacked(Square::e1, Color::black) &&
                             !board.isSquareAttacked(Square::f1, Color::black) &&
                             !board.isSquareAttacked(Square::g1, Color::black);

            if (pathEmpty && pathSafe) {
                moves.push_back(Move{ Square::e1, Square::g1, Piece::w_king, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::king_castle });
            }
        }

        if (board.canCastle(CastlingRight::w_queenside)) {
            bool pathEmpty = !occ.test(Square::d1) && !occ.test(Square::c1) && !occ.test(Square::b1);
            bool pathSafe  = !board.isSquareAttacked(Square::e1, Color::black) &&
                             !board.isSquareAttacked(Square::d1, Color::black) &&
                             !board.isSquareAttacked(Square::c1, Color::black);

            if (pathEmpty && pathSafe) {
                moves.push_back(Move{ Square::e1, Square::c1, Piece::w_king, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::queen_castle });
            }
        }
    } else {
        if (board.canCastle(CastlingRight::b_kingside)) {
            bool pathEmpty = !occ.test(Square::f8) && !occ.test(Square::g8);
            bool pathSafe  = !board.isSquareAttacked(Square::e8, Color::white) &&
                             !board.isSquareAttacked(Square::f8, Color::white) &&
                             !board.isSquareAttacked(Square::g8, Color::white);

            if (pathEmpty && pathSafe) {
                moves.push_back(Move{ Square::e8, Square::g8, Piece::b_king, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::king_castle });
            }
        }

        if (board.canCastle(CastlingRight::b_queenside)) {
            bool pathEmpty = !occ.test(Square::d8) && !occ.test(Square::c8) && !occ.test(Square::b8);
            bool pathSafe  = !board.isSquareAttacked(Square::e8, Color::white) &&
                             !board.isSquareAttacked(Square::d8, Color::white) &&
                             !board.isSquareAttacked(Square::c8, Color::white);

            if (pathEmpty && pathSafe) {
                moves.push_back(Move{ Square::e8, Square::c8, Piece::b_king, Piece::empty_sqr, Piece::empty_sqr, MoveFlag::queen_castle });
            }
        }
    }
}