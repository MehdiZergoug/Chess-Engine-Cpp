#include "Engine.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <vector>

namespace {
    constexpr int INF = 1000000;
    constexpr int MATE_SCORE = 100000;
}

bool Engine::isTimeExpired() {
    if (m_timeUp.load(std::memory_order_relaxed)) {
        return true;
    }

    if ((++m_nodesVisited & 2047) == 0) {
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - m_startTime
        ).count();

        if (elapsed >= m_timeLimitMs) {
            m_timeUp.store(true, std::memory_order_relaxed);
            return true;
        }
    }
    return false;
}

void Engine::stopSearch() {
    m_timeUp.store(true, std::memory_order_relaxed);
}

Move Engine::findBestMove(Board& board, int timeLimitMs, int maxDepth) {
    std::vector<Move> moves = m_generator.generateLegalMoves(board);
    if (moves.empty()) {
        return Move{};
    }

    if (moves.size() == 1) {
        return moves[0];
    }

    m_startTime = std::chrono::steady_clock::now();
    m_timeLimitMs = std::clamp(timeLimitMs, 10, MAX_SEARCH_TIME_MS);
    m_timeUp.store(false, std::memory_order_relaxed);
    m_nodesVisited = 0;

    bool isMaxing = (board.getSideToMove() == Color::white);
    Move bestMoveOverall = moves[0];

    for (int currentDepth = 1; currentDepth <= maxDepth; ++currentDepth) {
        Move currentBestMove = moves[0];
        int currentBestScore = isMaxing ? -INF : INF;
        int alpha = -INF;
        int beta = INF;

        for (const Move& move : moves) {
            board.makeMove(move);
            int score = alphabeta(board, currentDepth - 1, alpha, beta, !isMaxing);
            board.unmakeMove();

            if (m_timeUp.load(std::memory_order_relaxed)) {
                break;
            }

            if (isMaxing) {
                if (score > currentBestScore) {
                    currentBestScore = score;
                    currentBestMove = move;
                }
                alpha = std::max(alpha, currentBestScore);
            } else {
                if (score < currentBestScore) {
                    currentBestScore = score;
                    currentBestMove = move;
                }
                beta = std::min(beta, currentBestScore);
            }
        }

        if (m_timeUp.load(std::memory_order_relaxed)) {
            break;
        }

        bestMoveOverall = currentBestMove;

        if (std::abs(currentBestScore) >= MATE_SCORE - 100) {
            break;
        }
    }

    return bestMoveOverall;
}

int Engine::alphabeta(Board& board, int depth, int alpha, int beta, bool isMaxing) {
    if (isTimeExpired()) {
        return 0;
    }

    std::vector<Move> moves = m_generator.generateLegalMoves(board);

    if (moves.empty()) {
        Color turn = board.getSideToMove();
        if (board.isInCheck(turn)) {
            return isMaxing ? (-MATE_SCORE - depth) : (MATE_SCORE + depth);
        }
        return 0;
    }

    if (depth <= 0) {
        return evaluatePosition(board);
    }

    if (isMaxing) {
        int value = -INF;
        for (const Move& move : moves) {
            board.makeMove(move);
            value = std::max(value, alphabeta(board, depth - 1, alpha, beta, false));
            board.unmakeMove();

            if (m_timeUp.load(std::memory_order_relaxed)) {
                return value;
            }
            if (value >= beta) {
                break;
            }
            alpha = std::max(alpha, value);
        }
        return value;
    } else {
        int value = INF;
        for (const Move& move : moves) {
            board.makeMove(move);
            value = std::min(value, alphabeta(board, depth - 1, alpha, beta, true));
            board.unmakeMove();

            if (m_timeUp.load(std::memory_order_relaxed)) {
                return value;
            }
            if (value <= alpha) {
                break;
            }
            beta = std::min(beta, value);
        }
        return value;
    }
}

int Engine::evaluatePosition(const Board& board) const {
    int score = 0;

    score += evaluateMaterial(board);
    score += evaluateCenterControl(board);
    score += evaluateKingSafety(board);

    return score;
}

int Engine::evaluateMaterial(const Board& board) const {
    int score = 0;

    score += static_cast<int>(board.getPieceBitboard(Piece::w_pawn).count())   * 100;
    score += static_cast<int>(board.getPieceBitboard(Piece::w_knight).count()) * 320;
    score += static_cast<int>(board.getPieceBitboard(Piece::w_bishop).count()) * 330;
    score += static_cast<int>(board.getPieceBitboard(Piece::w_rook).count())   * 500;
    score += static_cast<int>(board.getPieceBitboard(Piece::w_queen).count())  * 900;

    score -= static_cast<int>(board.getPieceBitboard(Piece::b_pawn).count())   * 100;
    score -= static_cast<int>(board.getPieceBitboard(Piece::b_knight).count()) * 320;
    score -= static_cast<int>(board.getPieceBitboard(Piece::b_bishop).count()) * 330;
    score -= static_cast<int>(board.getPieceBitboard(Piece::b_rook).count())   * 500;
    score -= static_cast<int>(board.getPieceBitboard(Piece::b_queen).count())  * 900;

    return score;
}

int Engine::evaluateCenterControl(const Board& board) const {
    constexpr std::array<Square, 4> coreCenter = {
        Square::d4, Square::e4, Square::d5, Square::e5
    };

    constexpr std::array<Square, 12> extendedCenter = {
        Square::c3, Square::d3, Square::e3, Square::f3,
        Square::c4,                         Square::f4,
        Square::c5,                         Square::f5,
        Square::c6, Square::d6, Square::e6, Square::f6
    };

    int score = 0;

    for (Square sq : coreCenter) {
        if (board.isSquareAttacked(sq, Color::white)) score += 15;
        if (board.isSquareAttacked(sq, Color::black)) score -= 15;
    }

    for (Square sq : extendedCenter) {
        if (board.isSquareAttacked(sq, Color::white)) score += 5;
        if (board.isSquareAttacked(sq, Color::black)) score -= 5;
    }

    return score;
}

int Engine::evaluateKingSafety(const Board& board) const {
    auto evalSide = [&](Color side) -> int {
        Piece kingPiece = (side == Color::white) ? Piece::w_king : Piece::b_king;
        Piece pawnPiece = (side == Color::white) ? Piece::w_pawn : Piece::b_pawn;

        BitBoard kingBB = board.getPieceBitboard(kingPiece);
        if (kingBB.none()) {
            return 0;
        }

        int kingIdx = std::countr_zero(kingBB.to_ullong());
        int kingFile = kingIdx % 8;
        int kingRank = kingIdx / 8;

        int safety = 0;

        if (kingFile <= 2 || kingFile >= 6) {
            safety += 25;
        } else if (kingFile == 3 || kingFile == 4) {
            safety -= 20;
        }

        BitBoard friendlyPieces = (side == Color::white) ? board.getWhitePieces() : board.getBlackPieces();
        BitBoard friendlyPawns = board.getPieceBitboard(pawnPiece);

        for (int dr = -1; dr <= 1; ++dr) {
            for (int df = -1; df <= 1; ++df) {
                if (dr == 0 && df == 0) {
                    continue;
                }

                int r = kingRank + dr;
                int f = kingFile + df;
                if (r < 0 || r >= 8 || f < 0 || f >= 8) {
                    continue;
                }

                int adjSq = r * 8 + f;
                if (friendlyPieces.test(adjSq)) {
                    safety += friendlyPawns.test(adjSq) ? 15 : 10;
                }
            }
        }

        return safety;
    };

    return evalSide(Color::white) - evalSide(Color::black);
}