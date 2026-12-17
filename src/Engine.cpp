#include "Engine.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {
    constexpr int INF = 1000000;
    constexpr int MATE_SCORE = 100000;
    constexpr int MATE_THRESHOLD = MATE_SCORE - 1000;
    constexpr int MAX_QUIESCENCE_DEPTH = 6;
    constexpr int MAX_GAME_PHASE = 24;
    constexpr uint64_t TIME_CHECK_INTERVAL = 2048;

    constexpr int PAWN_VALUE   = 100;
    constexpr int KNIGHT_VALUE = 320;
    constexpr int BISHOP_VALUE = 330;
    constexpr int ROOK_VALUE   = 500;
    constexpr int QUEEN_VALUE  = 900;
    constexpr int KING_VALUE   = 20000;

    constexpr int DOUBLED_PAWN_PENALTY   = 15;
    constexpr int ISOLATED_PAWN_PENALTY  = 15;
    constexpr int BISHOP_PAIR_BONUS      = 35;
    constexpr int ROOK_OPEN_FILE_BONUS   = 20;
    constexpr int ROOK_SEMI_OPEN_BONUS   = 10;
    constexpr int CORE_CENTER_BONUS      = 14;
    constexpr int EXTENDED_CENTER_BONUS  = 4;

    constexpr std::array<int, 13> PIECE_VALUES = {
        PAWN_VALUE, KNIGHT_VALUE, BISHOP_VALUE, ROOK_VALUE, QUEEN_VALUE, KING_VALUE,
        PAWN_VALUE, KNIGHT_VALUE, BISHOP_VALUE, ROOK_VALUE, QUEEN_VALUE, KING_VALUE,
        0
    };

    // Tables orientees du point de vue des Blancs (index 0 = a1, index 63 = h8)
    constexpr std::array<int, 64> PAWN_PST = {
         0,   0,   0,   0,   0,   0,   0,   0,
         5,  10,  10, -20, -20,  10,  10,   5,
         5,  -5, -10,   0,   0, -10,  -5,   5,
         0,   0,   0,  22,  22,   0,   0,   0,
         5,   5,  10,  27,  27,  10,   5,   5,
        12,  12,  22,  32,  32,  22,  12,  12,
        50,  50,  50,  50,  50,  50,  50,  50,
         0,   0,   0,   0,   0,   0,   0,   0
    };

    constexpr std::array<int, 64> KNIGHT_PST = {
        -50, -40, -30, -30, -30, -30, -40, -50,
        -40, -20,   0,   5,   5,   0, -20, -40,
        -30,   5,  12,  16,  16,  12,   5, -30,
        -30,   0,  16,  22,  22,  16,   0, -30,
        -30,   5,  16,  22,  22,  16,   5, -30,
        -30,   0,  12,  16,  16,  12,   0, -30,
        -40, -20,   0,   0,   0,   0, -20, -40,
        -50, -40, -30, -30, -30, -30, -40, -50
    };

    constexpr std::array<int, 64> BISHOP_PST = {
        -20, -10, -10, -10, -10, -10, -10, -20,
        -10,   6,   0,   0,   0,   0,   6, -10,
        -10,  10,  10,  12,  12,  10,  10, -10,
        -10,   0,  12,  14,  14,  12,   0, -10,
        -10,   6,   6,  14,  14,   6,   6, -10,
        -10,   0,   6,  10,  10,   6,   0, -10,
        -10,   0,   0,   0,   0,   0,   0, -10,
        -20, -10, -10, -10, -10, -10, -10, -20
    };

    constexpr std::array<int, 64> ROOK_PST = {
         0,   0,   2,   6,   6,   2,   0,   0,
        -5,   0,   0,   0,   0,   0,   0,  -5,
        -5,   0,   0,   0,   0,   0,   0,  -5,
        -5,   0,   0,   0,   0,   0,   0,  -5,
        -5,   0,   0,   0,   0,   0,   0,  -5,
        -5,   0,   0,   0,   0,   0,   0,  -5,
         5,  12,  12,  12,  12,  12,  12,   5,
         0,   0,   0,   0,   0,   0,   0,   0
    };

    constexpr std::array<int, 64> QUEEN_PST = {
        -20, -10, -10,  -5,  -5, -10, -10, -20,
        -10,   0,   5,   0,   0,   0,   0, -10,
        -10,   5,   6,   6,   6,   6,   0, -10,
          0,   0,   6,   6,   6,   6,   0,  -5,
         -5,   0,   6,   6,   6,   6,   0,  -5,
        -10,   0,   6,   6,   6,   6,   0, -10,
        -10,   0,   0,   0,   0,   0,   0, -10,
        -20, -10, -10,  -5,  -5, -10, -10, -20
    };

    constexpr std::array<int, 64> KING_MIDGAME_PST = {
         20,  30,  10,   0,   0,  10,  30,  20,
         20,  20,   0,   0,   0,   0,  20,  20,
        -10, -20, -20, -20, -20, -20, -20, -10,
        -20, -30, -30, -40, -40, -30, -30, -20,
        -30, -40, -40, -50, -50, -40, -40, -30,
        -30, -40, -40, -50, -50, -40, -40, -30,
        -30, -40, -40, -50, -50, -40, -40, -30,
        -30, -40, -40, -50, -50, -40, -40, -30
    };

    constexpr std::array<int, 64> KING_ENDGAME_PST = {
        -50, -30, -30, -30, -30, -30, -30, -50,
        -30, -30,   0,   0,   0,   0, -30, -30,
        -30, -10,  20,  30,  30,  20, -10, -30,
        -30, -10,  30,  40,  40,  30, -10, -30,
        -30, -10,  30,  40,  40,  30, -10, -30,
        -30, -10,  20,  30,  30,  20, -10, -30,
        -30, -20, -10,   0,   0, -10, -20, -30,
        -50, -40, -30, -20, -20, -30, -40, -50
    };

    constexpr std::array<uint64_t, 8> FILE_MASKS = {
        0x0101010101010101ULL,
        0x0202020202020202ULL,
        0x0404040404040404ULL,
        0x0808080808080808ULL,
        0x1010101010101010ULL,
        0x2020202020202020ULL,
        0x4040404040404040ULL,
        0x8080808080808080ULL
    };

    constexpr std::array<uint64_t, 8> ADJACENT_FILE_MASKS = {
        FILE_MASKS[1],
        FILE_MASKS[0] | FILE_MASKS[2],
        FILE_MASKS[1] | FILE_MASKS[3],
        FILE_MASKS[2] | FILE_MASKS[4],
        FILE_MASKS[3] | FILE_MASKS[5],
        FILE_MASKS[4] | FILE_MASKS[6],
        FILE_MASKS[5] | FILE_MASKS[7],
        FILE_MASKS[6]
    };

    int mirrorSquare(int sq) {
        return sq ^ 56;
    }

    bool sameMove(const Move& a, const Move& b) {
        return a.from == b.from && a.to == b.to && a.promotedPiece == b.promotedPiece;
    }

    std::string squareToString(Square sq) {
        if (sq == Square::no_sqr) {
            return "--";
        }
        int index = static_cast<int>(sq);
        char file = static_cast<char>('a' + (index % 8));
        char rank = static_cast<char>('1' + (index / 8));
        return std::string{ file, rank };
    }

    std::string formatMove(const Move& move) {
        return squareToString(move.from) + squareToString(move.to);
    }

    std::string formatScore(int score) {
        if (std::abs(score) >= MATE_THRESHOLD) {
            int pliesToMate = std::max(1, MATE_SCORE - std::abs(score));
            int movesToMate = (pliesToMate + 1) / 2;
            return (score > 0 ? "+M" : "-M") + std::to_string(movesToMate);
        }

        std::ostringstream oss;
        oss << std::showpos << std::fixed << std::setprecision(2) << (score / 100.0);
        return oss.str();
    }

    // Calcule la phase de jeu entre 0 (finale) et 24 (ouverture complete)
    int computeGamePhase(const Board& board) {
        int phase = 0;
        phase += static_cast<int>(board.getPieceBitboard(Piece::w_knight).count());
        phase += static_cast<int>(board.getPieceBitboard(Piece::b_knight).count());
        phase += static_cast<int>(board.getPieceBitboard(Piece::w_bishop).count());
        phase += static_cast<int>(board.getPieceBitboard(Piece::b_bishop).count());
        phase += static_cast<int>(board.getPieceBitboard(Piece::w_rook).count()) * 2;
        phase += static_cast<int>(board.getPieceBitboard(Piece::b_rook).count()) * 2;
        phase += static_cast<int>(board.getPieceBitboard(Piece::w_queen).count()) * 4;
        phase += static_cast<int>(board.getPieceBitboard(Piece::b_queen).count()) * 4;
        return std::min(MAX_GAME_PHASE, phase);
    }

    int evaluateKingSafetyForSide(const Board& board, Color side) {
        Piece kingPiece = (side == Color::white) ? Piece::w_king : Piece::b_king;
        Piece friendlyPawn = (side == Color::white) ? Piece::w_pawn : Piece::b_pawn;
        Piece enemyPawn = (side == Color::white) ? Piece::b_pawn : Piece::w_pawn;
        Color enemySide = (side == Color::white) ? Color::black : Color::white;

        BitBoard kingBB = board.getPieceBitboard(kingPiece);
        if (kingBB.none()) {
            return 0;
        }

        int kingIdx = std::countr_zero(kingBB.to_ullong());
        int kingFile = kingIdx % 8;
        int kingRank = kingIdx / 8;
        int homeRank = (side == Color::white) ? 0 : 7;
        int forward = (side == Color::white) ? 1 : -1;

        int safety = 0;

        if (kingRank == homeRank && (kingFile <= 2 || kingFile >= 6)) {
            safety += 25;
        } else if (kingFile == 3 || kingFile == 4) {
            safety -= 25;
        }

        uint64_t friendlyPawns = board.getPieceBitboard(friendlyPawn).to_ullong();
        uint64_t enemyPawns = board.getPieceBitboard(enemyPawn).to_ullong();
        BitBoard allies = (side == Color::white) ? board.getWhitePieces() : board.getBlackPieces();

        for (int df = -1; df <= 1; ++df) {
            int file = kingFile + df;
            if (file < 0 || file >= 8) {
                continue;
            }

            bool hasFriendlyPawn = (friendlyPawns & FILE_MASKS[file]) != 0;
            bool hasEnemyPawn = (enemyPawns & FILE_MASKS[file]) != 0;
            if (!hasFriendlyPawn) {
                safety -= hasEnemyPawn ? 12 : 22;
            }

            int shieldRank = kingRank + forward;
            if (shieldRank >= 0 && shieldRank < 8) {
                int shieldSq = shieldRank * 8 + file;
                if ((friendlyPawns & (1ULL << shieldSq)) != 0) {
                    safety += 14;
                }
            }
        }

        for (int dr = -1; dr <= 1; ++dr) {
            for (int df = -1; df <= 1; ++df) {
                if (dr == 0 && df == 0) {
                    continue;
                }

                int rank = kingRank + dr;
                int file = kingFile + df;
                if (rank < 0 || rank >= 8 || file < 0 || file >= 8) {
                    continue;
                }

                int adjSq = rank * 8 + file;
                if (allies.test(adjSq)) {
                    safety += 8;
                }
                if (board.isSquareAttacked(static_cast<Square>(adjSq), enemySide)) {
                    safety -= 12;
                }
            }
        }

        return safety;
    }
}

int64_t Engine::elapsedMilliseconds() const {
    auto now = std::chrono::steady_clock::now();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now - m_startTime).count();
}

bool Engine::isTimeExpired() {
    if (m_timeUp.load(std::memory_order_relaxed)) {
        return true;
    }

    ++m_nodesVisited;
    if (m_nodesVisited % TIME_CHECK_INTERVAL == 0 && elapsedMilliseconds() >= m_timeLimitMs) {
        m_timeUp.store(true, std::memory_order_relaxed);
        return true;
    }

    return false;
}

void Engine::stopSearch() {
    m_timeUp.store(true, std::memory_order_relaxed);
}

void Engine::storeKillerMove(const Move& move, int ply) {
    if (move.capturedPiece != Piece::empty_sqr || ply >= MAX_PLY) {
        return;
    }
    if (!sameMove(move, m_killerMoves[ply][0])) {
        m_killerMoves[ply][1] = m_killerMoves[ply][0];
        m_killerMoves[ply][0] = move;
    }
}

int Engine::scoreMove(const Move& move, int ply, const Move& pvMove) const {
    if (pvMove.from != Square::no_sqr && sameMove(move, pvMove)) {
        return 100000;
    }

    int score = 0;

    if (move.flag == MoveFlag::promotion) {
        score += 20000 + PIECE_VALUES[static_cast<int>(move.promotedPiece)];
    }

    if (move.capturedPiece != Piece::empty_sqr || move.flag == MoveFlag::en_passant) {
        int victimValue = (move.flag == MoveFlag::en_passant)
            ? PAWN_VALUE
            : PIECE_VALUES[static_cast<int>(move.capturedPiece)];
        int attackerValue = PIECE_VALUES[static_cast<int>(move.movedPiece)];
        score += 10000 + (victimValue * 10 - attackerValue);
        return score;
    }

    if (ply < MAX_PLY) {
        if (sameMove(move, m_killerMoves[ply][0])) {
            score += 9000;
        } else if (sameMove(move, m_killerMoves[ply][1])) {
            score += 8000;
        }
    }

    if (move.flag == MoveFlag::king_castle || move.flag == MoveFlag::queen_castle) {
        score += 500;
    }

    return score;
}

void Engine::sortMoves(std::vector<Move>& moves, int ply, const Move& pvMove) const {
    std::sort(moves.begin(), moves.end(), [this, ply, &pvMove](const Move& a, const Move& b) {
        return scoreMove(a, ply, pvMove) > scoreMove(b, ply, pvMove);
    });
}

void Engine::updateStats(int depth, int score, const Move& bestMove) {
    int64_t elapsed = elapsedMilliseconds();
    uint64_t nps = (elapsed > 0)
        ? (m_nodesVisited * 1000 / static_cast<uint64_t>(elapsed))
        : m_nodesVisited;

    m_lastStats = SearchStats{
        depth,
        score,
        m_nodesVisited,
        m_qNodesVisited,
        m_cutoffs,
        elapsed,
        nps,
        bestMove
    };
}

void Engine::logIteration(int depth, int score, const Move& bestMove) const {
    if (m_logLevel != LogLevel::Detailed) {
        return;
    }

    int64_t elapsed = elapsedMilliseconds();
    uint64_t nps = (elapsed > 0)
        ? (m_nodesVisited * 1000 / static_cast<uint64_t>(elapsed))
        : m_nodesVisited;
    uint64_t cutoffPct = (m_nodesVisited > 0) ? (m_cutoffs * 100 / m_nodesVisited) : 0;

    std::cout << "[Engine] depth=" << depth
              << " | move=" << formatMove(bestMove)
              << " | score=" << formatScore(score)
              << " | nodes=" << m_nodesVisited << " (q=" << m_qNodesVisited << ")"
              << " | cutoffs=" << m_cutoffs << " (" << cutoffPct << "%)"
              << " | time=" << elapsed << "ms"
              << " | nps=" << nps << '\n';
}

void Engine::logSummary() const {
    if (m_logLevel == LogLevel::Off) {
        return;
    }

    uint64_t cutoffPct = (m_lastStats.nodesVisited > 0)
        ? (m_lastStats.cutoffs * 100 / m_lastStats.nodesVisited)
        : 0;

    std::cout << "[Engine] => " << formatMove(m_lastStats.bestMove)
              << " | depth=" << m_lastStats.depthCompleted
              << " | score=" << formatScore(m_lastStats.bestScore)
              << " | nodes=" << m_lastStats.nodesVisited
              << " (q=" << m_lastStats.qNodesVisited << ")"
              << " | cutoffs=" << cutoffPct << "%"
              << " | time=" << m_lastStats.elapsedMs << "ms"
              << " | nps=" << m_lastStats.nps << "\n\n";
}

Move Engine::findBestMove(Board& board, int timeLimitMs, int maxDepth) {
    m_lastStats = SearchStats{};

    std::vector<Move> moves = m_generator.generateLegalMoves(board);
    if (moves.empty()) {
        return Move{};
    }

    if (moves.size() == 1) {
        m_lastStats.depthCompleted = 1;
        m_lastStats.nodesVisited = 1;
        m_lastStats.bestMove = moves[0];
        if (m_logLevel != LogLevel::Off) {
            std::cout << "[Engine] Coup force : " << formatMove(moves[0]) << "\n\n";
        }
        return moves[0];
    }

    m_startTime = std::chrono::steady_clock::now();
    m_timeLimitMs = std::clamp(timeLimitMs, 10, MAX_SEARCH_TIME_MS);
    m_timeUp.store(false, std::memory_order_relaxed);
    m_nodesVisited = 0;
    m_qNodesVisited = 0;
    m_cutoffs = 0;
    m_killerMoves = {};

    bool isMaxing = (board.getSideToMove() == Color::white);
    Move bestMove = moves[0];
    int bestScore = 0;
    int completedDepth = 0;

    for (int depth = 1; depth <= maxDepth; ++depth) {
        sortMoves(moves, 0, bestMove);

        Move iterationBestMove = moves[0];
        int iterationBestScore = isMaxing ? -INF : INF;
        int alpha = -INF;
        int beta = INF;

        for (const Move& move : moves) {
            board.makeMove(move);
            int score = alphabeta(board, depth - 1, 1, alpha, beta, !isMaxing);
            board.unmakeMove();

            if (m_timeUp.load(std::memory_order_relaxed)) {
                break;
            }

            if (isMaxing) {
                if (score > iterationBestScore) {
                    iterationBestScore = score;
                    iterationBestMove = move;
                }
                alpha = std::max(alpha, iterationBestScore);
            } else {
                if (score < iterationBestScore) {
                    iterationBestScore = score;
                    iterationBestMove = move;
                }
                beta = std::min(beta, iterationBestScore);
            }
        }

        if (m_timeUp.load(std::memory_order_relaxed)) {
            break;
        }

        bestMove = iterationBestMove;
        bestScore = iterationBestScore;
        completedDepth = depth;
        logIteration(depth, bestScore, bestMove);

        if (std::abs(bestScore) >= MATE_THRESHOLD) {
            break;
        }
    }

    updateStats(completedDepth, bestScore, bestMove);
    logSummary();

    return bestMove;
}

int Engine::alphabeta(Board& board, int depth, int ply, int alpha, int beta, bool isMaxing) {
    if (isTimeExpired()) {
        return 0;
    }

    std::vector<Move> moves = m_generator.generateLegalMoves(board);
    if (moves.empty()) {
        Color turn = board.getSideToMove();
        if (board.isInCheck(turn)) {
            return isMaxing ? (-MATE_SCORE + ply) : (MATE_SCORE - ply);
        }
        return 0;
    }

    if (depth <= 0) {
        return quiescence(board, alpha, beta, isMaxing, 0);
    }

    Move noMove{};
    sortMoves(moves, ply, noMove);

    if (isMaxing) {
        int bestValue = -INF;
        for (const Move& move : moves) {
            board.makeMove(move);
            bestValue = std::max(bestValue, alphabeta(board, depth - 1, ply + 1, alpha, beta, false));
            board.unmakeMove();

            if (m_timeUp.load(std::memory_order_relaxed)) {
                return bestValue;
            }
            if (bestValue >= beta) {
                ++m_cutoffs;
                storeKillerMove(move, ply);
                break;
            }
            alpha = std::max(alpha, bestValue);
        }
        return bestValue;
    }

    int bestValue = INF;
    for (const Move& move : moves) {
        board.makeMove(move);
        bestValue = std::min(bestValue, alphabeta(board, depth - 1, ply + 1, alpha, beta, true));
        board.unmakeMove();

        if (m_timeUp.load(std::memory_order_relaxed)) {
            return bestValue;
        }
        if (bestValue <= alpha) {
            ++m_cutoffs;
            storeKillerMove(move, ply);
            break;
        }
        beta = std::min(beta, bestValue);
    }
    return bestValue;
}

int Engine::quiescence(Board& board, int alpha, int beta, bool isMaxing, int qDepth) {
    if (isTimeExpired()) {
        return 0;
    }

    ++m_qNodesVisited;

    int standPat = evaluatePosition(board);
    if (qDepth >= MAX_QUIESCENCE_DEPTH) {
        return standPat;
    }

    if (isMaxing) {
        if (standPat >= beta) {
            ++m_cutoffs;
            return beta;
        }
        alpha = std::max(alpha, standPat);
    } else {
        if (standPat <= alpha) {
            ++m_cutoffs;
            return alpha;
        }
        beta = std::min(beta, standPat);
    }

    std::vector<Move> captures = m_generator.generateLegalCaptures(board);
    if (captures.empty()) {
        return standPat;
    }

    Move noMove{};
    sortMoves(captures, MAX_PLY, noMove);

    if (isMaxing) {
        int bestValue = standPat;
        for (const Move& move : captures) {
            board.makeMove(move);
            bestValue = std::max(bestValue, quiescence(board, alpha, beta, false, qDepth + 1));
            board.unmakeMove();

            if (m_timeUp.load(std::memory_order_relaxed)) {
                return bestValue;
            }
            if (bestValue >= beta) {
                ++m_cutoffs;
                break;
            }
            alpha = std::max(alpha, bestValue);
        }
        return bestValue;
    }

    int bestValue = standPat;
    for (const Move& move : captures) {
        board.makeMove(move);
        bestValue = std::min(bestValue, quiescence(board, alpha, beta, true, qDepth + 1));
        board.unmakeMove();

        if (m_timeUp.load(std::memory_order_relaxed)) {
            return bestValue;
        }
        if (bestValue <= alpha) {
            ++m_cutoffs;
            break;
        }
        beta = std::min(beta, bestValue);
    }
    return bestValue;
}

int Engine::evaluatePosition(const Board& board) const {
    int phase = computeGamePhase(board);

    return evaluateMaterialAndPST(board, phase)
         + evaluatePawnStructure(board)
         + evaluatePieceBonuses(board)
         + evaluateCenterControl(board)
         + evaluateKingSafety(board, phase);
}

int Engine::evaluateMaterialAndPST(const Board& board, int phase) const {
    int score = 0;

    auto evalPieceType = [&](Piece piece, int baseValue, const std::array<int, 64>& table, bool isWhite) {
        uint64_t bb = board.getPieceBitboard(piece).to_ullong();
        int subtotal = 0;
        while (bb != 0) {
            int sq = std::countr_zero(bb);
            int pstIdx = isWhite ? sq : mirrorSquare(sq);
            subtotal += baseValue + table[pstIdx];
            bb &= (bb - 1);
        }
        score += isWhite ? subtotal : -subtotal;
    };

    evalPieceType(Piece::w_pawn,   PAWN_VALUE,   PAWN_PST,   true);
    evalPieceType(Piece::w_knight, KNIGHT_VALUE, KNIGHT_PST, true);
    evalPieceType(Piece::w_bishop, BISHOP_VALUE, BISHOP_PST, true);
    evalPieceType(Piece::w_rook,   ROOK_VALUE,   ROOK_PST,   true);
    evalPieceType(Piece::w_queen,  QUEEN_VALUE,  QUEEN_PST,  true);

    evalPieceType(Piece::b_pawn,   PAWN_VALUE,   PAWN_PST,   false);
    evalPieceType(Piece::b_knight, KNIGHT_VALUE, KNIGHT_PST, false);
    evalPieceType(Piece::b_bishop, BISHOP_VALUE, BISHOP_PST, false);
    evalPieceType(Piece::b_rook,   ROOK_VALUE,   ROOK_PST,   false);
    evalPieceType(Piece::b_queen,  QUEEN_VALUE,  QUEEN_PST,  false);

    BitBoard wKingBB = board.getPieceBitboard(Piece::w_king);
    if (wKingBB.any()) {
        int sq = std::countr_zero(wKingBB.to_ullong());
        score += (KING_MIDGAME_PST[sq] * phase + KING_ENDGAME_PST[sq] * (MAX_GAME_PHASE - phase)) / MAX_GAME_PHASE;
    }

    BitBoard bKingBB = board.getPieceBitboard(Piece::b_king);
    if (bKingBB.any()) {
        int sq = mirrorSquare(std::countr_zero(bKingBB.to_ullong()));
        score -= (KING_MIDGAME_PST[sq] * phase + KING_ENDGAME_PST[sq] * (MAX_GAME_PHASE - phase)) / MAX_GAME_PHASE;
    }

    return score;
}

int Engine::evaluatePawnStructure(const Board& board) const {
    constexpr std::array<int, 8> PASSED_PAWN_BONUS = { 0, 10, 15, 25, 45, 75, 115, 0 };

    uint64_t wPawns = board.getPieceBitboard(Piece::w_pawn).to_ullong();
    uint64_t bPawns = board.getPieceBitboard(Piece::b_pawn).to_ullong();

    int score = 0;

    for (int file = 0; file < 8; ++file) {
        int wCount = std::popcount(wPawns & FILE_MASKS[file]);
        if (wCount > 1) {
            score -= (wCount - 1) * DOUBLED_PAWN_PENALTY;
        }

        int bCount = std::popcount(bPawns & FILE_MASKS[file]);
        if (bCount > 1) {
            score += (bCount - 1) * DOUBLED_PAWN_PENALTY;
        }
    }

    uint64_t wIter = wPawns;
    while (wIter != 0) {
        int sq = std::countr_zero(wIter);
        int file = sq % 8;
        int rank = sq / 8;

        if ((wPawns & ADJACENT_FILE_MASKS[file]) == 0) {
            score -= ISOLATED_PAWN_PENALTY;
        }

        uint64_t frontMask = (rank < 7) ? (~0ULL << ((rank + 1) * 8)) : 0ULL;
        uint64_t blockerSpan = (FILE_MASKS[file] | ADJACENT_FILE_MASKS[file]) & frontMask;
        if ((bPawns & blockerSpan) == 0) {
            score += PASSED_PAWN_BONUS[rank];
        }

        wIter &= (wIter - 1);
    }

    uint64_t bIter = bPawns;
    while (bIter != 0) {
        int sq = std::countr_zero(bIter);
        int file = sq % 8;
        int rank = sq / 8;

        if ((bPawns & ADJACENT_FILE_MASKS[file]) == 0) {
            score += ISOLATED_PAWN_PENALTY;
        }

        uint64_t frontMask = (rank > 0) ? ((1ULL << (rank * 8)) - 1ULL) : 0ULL;
        uint64_t blockerSpan = (FILE_MASKS[file] | ADJACENT_FILE_MASKS[file]) & frontMask;
        if ((wPawns & blockerSpan) == 0) {
            score -= PASSED_PAWN_BONUS[7 - rank];
        }

        bIter &= (bIter - 1);
    }

    return score;
}

int Engine::evaluatePieceBonuses(const Board& board) const {
    int score = 0;

    if (board.getPieceBitboard(Piece::w_bishop).count() >= 2) {
        score += BISHOP_PAIR_BONUS;
    }
    if (board.getPieceBitboard(Piece::b_bishop).count() >= 2) {
        score -= BISHOP_PAIR_BONUS;
    }

    uint64_t wPawns = board.getPieceBitboard(Piece::w_pawn).to_ullong();
    uint64_t bPawns = board.getPieceBitboard(Piece::b_pawn).to_ullong();

    uint64_t wRooks = board.getPieceBitboard(Piece::w_rook).to_ullong();
    while (wRooks != 0) {
        int file = std::countr_zero(wRooks) % 8;
        if ((wPawns & FILE_MASKS[file]) == 0) {
            score += ((bPawns & FILE_MASKS[file]) == 0) ? ROOK_OPEN_FILE_BONUS : ROOK_SEMI_OPEN_BONUS;
        }
        wRooks &= (wRooks - 1);
    }

    uint64_t bRooks = board.getPieceBitboard(Piece::b_rook).to_ullong();
    while (bRooks != 0) {
        int file = std::countr_zero(bRooks) % 8;
        if ((bPawns & FILE_MASKS[file]) == 0) {
            score -= ((wPawns & FILE_MASKS[file]) == 0) ? ROOK_OPEN_FILE_BONUS : ROOK_SEMI_OPEN_BONUS;
        }
        bRooks &= (bRooks - 1);
    }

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
        if (board.isSquareAttacked(sq, Color::white)) score += CORE_CENTER_BONUS;
        if (board.isSquareAttacked(sq, Color::black)) score -= CORE_CENTER_BONUS;
    }

    for (Square sq : extendedCenter) {
        if (board.isSquareAttacked(sq, Color::white)) score += EXTENDED_CENTER_BONUS;
        if (board.isSquareAttacked(sq, Color::black)) score -= EXTENDED_CENTER_BONUS;
    }

    return score;
}

int Engine::evaluateKingSafety(const Board& board, int phase) const {
    int rawSafety = evaluateKingSafetyForSide(board, Color::white)
                  - evaluateKingSafetyForSide(board, Color::black);

    return (rawSafety * phase) / MAX_GAME_PHASE;
}