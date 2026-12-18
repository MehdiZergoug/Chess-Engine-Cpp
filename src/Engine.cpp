#include "Engine.hpp"
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace {
    constexpr int INF = 1000000;
    constexpr int MATE_SCORE = 100000;
    constexpr int MATE_THRESHOLD = MATE_SCORE - 1000;
    constexpr int MAX_QUIESCENCE_DEPTH = 6;
    constexpr int MAX_GAME_PHASE = 24;
    constexpr int DELTA_PRUNING_MARGIN = 200;
    constexpr int HISTORY_MAX_SCORE = 7500;
    constexpr uint64_t TIME_CHECK_INTERVAL = 2048;

    constexpr int PAWN_VALUE   = 100;
    constexpr int KNIGHT_VALUE = 320;
    constexpr int BISHOP_VALUE = 330;
    constexpr int ROOK_VALUE   = 500;
    constexpr int QUEEN_VALUE  = 900;
    constexpr int KING_VALUE   = 20000;

    constexpr int DOUBLED_PAWN_PENALTY   = 15;
    constexpr int ISOLATED_PAWN_PENALTY  = 15;
    constexpr int BACKWARD_PAWN_PENALTY  = 12;
    constexpr int PROTECTED_PAWN_BONUS   = 10;
    constexpr int BISHOP_PAIR_BONUS      = 35;
    constexpr int ROOK_OPEN_FILE_BONUS   = 20;
    constexpr int ROOK_SEMI_OPEN_BONUS   = 10;
    constexpr int ROOK_SEVENTH_BONUS     = 25;
    constexpr int CONNECTED_ROOKS_BONUS  = 15;
    constexpr int KNIGHT_OUTPOST_BONUS   = 22;
    constexpr int CORE_CENTER_BONUS      = 14;
    constexpr int EXTENDED_CENTER_BONUS  = 4;

    constexpr std::array<int, 13> PIECE_VALUES = {
        PAWN_VALUE, KNIGHT_VALUE, BISHOP_VALUE, ROOK_VALUE, QUEEN_VALUE, KING_VALUE,
        PAWN_VALUE, KNIGHT_VALUE, BISHOP_VALUE, ROOK_VALUE, QUEEN_VALUE, KING_VALUE,
        0
    };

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
        0x0101010101010101ULL, 0x0202020202020202ULL,
        0x0404040404040404ULL, 0x0808080808080808ULL,
        0x1010101010101010ULL, 0x2020202020202020ULL,
        0x4040404040404040ULL, 0x8080808080808080ULL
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

    constexpr uint64_t NOT_A_FILE = ~FILE_MASKS[0];
    constexpr uint64_t NOT_H_FILE = ~FILE_MASKS[7];

    int mirrorSquare(int sq) {
        return sq ^ 56;
    }

    int colorIndex(Color side) {
        return (side == Color::white) ? 0 : 1;
    }

    bool sameMove(const Move& a, const Move& b) {
        return a.from == b.from && a.to == b.to && a.promotedPiece == b.promotedPiece;
    }

    bool isQuietMove(const Move& move) {
        return move.capturedPiece == Piece::empty_sqr
            && move.flag != MoveFlag::promotion
            && move.flag != MoveFlag::en_passant;
    }

    int scoreToTT(int score, int ply) {
        if (score >= MATE_THRESHOLD) return score + ply;
        if (score <= -MATE_THRESHOLD) return score - ply;
        return score;
    }

    int scoreFromTT(int score, int ply) {
        if (score >= MATE_THRESHOLD) return score - ply;
        if (score <= -MATE_THRESHOLD) return score + ply;
        return score;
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

    bool hasNonPawnMaterial(const Board& board, Color side) {
        if (side == Color::white) {
            return board.getPieceBitboard(Piece::w_knight).any()
                || board.getPieceBitboard(Piece::w_bishop).any()
                || board.getPieceBitboard(Piece::w_rook).any()
                || board.getPieceBitboard(Piece::w_queen).any();
        }
        return board.getPieceBitboard(Piece::b_knight).any()
            || board.getPieceBitboard(Piece::b_bishop).any()
            || board.getPieceBitboard(Piece::b_rook).any()
            || board.getPieceBitboard(Piece::b_queen).any();
    }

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

    uint64_t whitePawnAttacks(uint64_t pawns) {
        return ((pawns & NOT_A_FILE) << 7) | ((pawns & NOT_H_FILE) << 9);
    }

    uint64_t blackPawnAttacks(uint64_t pawns) {
        return ((pawns & NOT_H_FILE) >> 7) | ((pawns & NOT_A_FILE) >> 9);
    }

    int countKnightMobility(int sq, uint64_t friendlyMask) {
        static constexpr std::array<std::pair<int, int>, 8> offsets = {{
            { 1, 2 }, { 2, 1 }, { 2, -1 }, { 1, -2 },
            { -1, -2 }, { -2, -1 }, { -2, 1 }, { -1, 2 }
        }};

        int rank = sq / 8;
        int file = sq % 8;
        int count = 0;

        for (auto [dr, df] : offsets) {
            int r = rank + dr;
            int f = file + df;
            if (r >= 0 && r < 8 && f >= 0 && f < 8) {
                if ((friendlyMask & (1ULL << (r * 8 + f))) == 0) {
                    ++count;
                }
            }
        }
        return count;
    }

    int countSlidingMobility(int sq, uint64_t occupancy, uint64_t friendlyMask,
                             const int* drs, const int* dfs, int dirCount) {
        int rank = sq / 8;
        int file = sq % 8;
        int count = 0;

        for (int d = 0; d < dirCount; ++d) {
            int r = rank + drs[d];
            int f = file + dfs[d];
            while (r >= 0 && r < 8 && f >= 0 && f < 8) {
                uint64_t bit = 1ULL << (r * 8 + f);
                if ((friendlyMask & bit) != 0) {
                    break;
                }
                ++count;
                if ((occupancy & bit) != 0) {
                    break;
                }
                r += drs[d];
                f += dfs[d];
            }
        }
        return count;
    }

    bool areRooksConnected(int sq1, int sq2, uint64_t occupancy) {
        int r1 = sq1 / 8, f1 = sq1 % 8;
        int r2 = sq2 / 8, f2 = sq2 % 8;

        if (r1 != r2 && f1 != f2) {
            return false;
        }

        int dr = (r2 > r1) - (r2 < r1);
        int df = (f2 > f1) - (f2 < f1);
        int r = r1 + dr;
        int f = f1 + df;

        while (r != r2 || f != f2) {
            if ((occupancy & (1ULL << (r * 8 + f))) != 0) {
                return false;
            }
            r += dr;
            f += df;
        }
        return true;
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

Engine::Engine() {
    initZobrist();
    m_tt.resize(TT_SIZE);
    for (auto& buffer : m_moveBuffers) {
        buffer.reserve(64);
    }
    m_gameHistory.reserve(256);
}

void Engine::initZobrist() {
    std::mt19937_64 rng(0x9E3779B97F4A7C15ULL);

    for (auto& pieceKeys : m_zobristPieces) {
        for (uint64_t& key : pieceKeys) {
            key = rng();
        }
    }

    m_zobristBlackToMove = rng();

    for (uint64_t& key : m_zobristCastling) {
        key = rng();
    }

    for (uint64_t& key : m_zobristEnPassant) {
        key = rng();
    }
}

uint64_t Engine::computeZobristHash(const Board& board) const {
    uint64_t hash = 0;

    for (int p = 0; p < 12; ++p) {
        uint64_t bb = board.getPieceBitboard(static_cast<Piece>(p)).to_ullong();
        while (bb != 0) {
            int sq = std::countr_zero(bb);
            hash ^= m_zobristPieces[p][sq];
            bb &= (bb - 1);
        }
    }

    if (board.getSideToMove() == Color::black) {
        hash ^= m_zobristBlackToMove;
    }

    int castlingMask = 0;
    if (board.canCastle(CastlingRight::w_kingside))  castlingMask |= 1;
    if (board.canCastle(CastlingRight::w_queenside)) castlingMask |= 2;
    if (board.canCastle(CastlingRight::b_kingside))  castlingMask |= 4;
    if (board.canCastle(CastlingRight::b_queenside)) castlingMask |= 8;
    hash ^= m_zobristCastling[castlingMask];

    Square ep = board.getEnPassantSquare();
    int epIndex = (ep == Square::no_sqr) ? 8 : (static_cast<int>(ep) % 8);
    hash ^= m_zobristEnPassant[epIndex];

    return hash;
}

void Engine::clearHistory() {
    m_gameHistory.clear();
}

void Engine::clearTranspositionTable() {
    std::fill(m_tt.begin(), m_tt.end(), TTEntry{});
}

void Engine::recordPosition(const Board& board) {
    m_gameHistory.push_back(computeZobristHash(board));
}

bool Engine::isRepetition(uint64_t hash, int ply) const {
    for (int i = 0; i < ply; ++i) {
        if (m_searchHistory[i] == hash) {
            return true;
        }
    }

    for (uint64_t pastHash : m_gameHistory) {
        if (pastHash == hash) {
            return true;
        }
    }

    return false;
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

void Engine::decayHistoryTable() {
    for (auto& colorTable : m_historyTable) {
        for (auto& fromRow : colorTable) {
            for (int& value : fromRow) {
                value /= 2;
            }
        }
    }
}

void Engine::recordQuietCutoff(const Move& move, Color side, int depth, int ply) {
    if (!isQuietMove(move)) {
        return;
    }

    if (ply < MAX_PLY && !sameMove(move, m_killerMoves[ply][0])) {
        m_killerMoves[ply][1] = m_killerMoves[ply][0];
        m_killerMoves[ply][0] = move;
    }

    int from = static_cast<int>(move.from);
    int to = static_cast<int>(move.to);
    if (from >= 0 && from < 64 && to >= 0 && to < 64) {
        int& entry = m_historyTable[colorIndex(side)][from][to];
        entry = std::min(entry + depth * depth, HISTORY_MAX_SCORE);
    }
}

int Engine::scoreMove(const Move& move, Color side, int ply, const Move& ttMove) const {
    if (ttMove.from != Square::no_sqr && sameMove(move, ttMove)) {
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
            return 9000;
        }
        if (sameMove(move, m_killerMoves[ply][1])) {
            return 8000;
        }
    }

    int from = static_cast<int>(move.from);
    int to = static_cast<int>(move.to);
    if (from >= 0 && from < 64 && to >= 0 && to < 64) {
        score += m_historyTable[colorIndex(side)][from][to];
    }

    if (move.flag == MoveFlag::king_castle || move.flag == MoveFlag::queen_castle) {
        score += 500;
    }

    return score;
}

void Engine::sortMoves(std::vector<Move>& moves, Color side, int ply, const Move& ttMove) const {
    std::sort(moves.begin(), moves.end(), [this, side, ply, &ttMove](const Move& a, const Move& b) {
        return scoreMove(a, side, ply, ttMove) > scoreMove(b, side, ply, ttMove);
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
        m_ttHits,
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
              << " | cutoffs=" << cutoffPct << "%"
              << " | ttHits=" << m_ttHits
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
              << " | ttHits=" << m_lastStats.ttHits
              << " | time=" << m_lastStats.elapsedMs << "ms"
              << " | nps=" << m_lastStats.nps << "\n\n";
}

Move Engine::findBestMove(Board& board, int timeLimitMs, int maxDepth) {
    m_lastStats = SearchStats{};

    std::vector<Move>& rootMoves = m_moveBuffers[0];
    m_generator.generateLegalMoves(board, rootMoves);
    if (rootMoves.empty()) {
        return Move{};
    }

    if (rootMoves.size() == 1) {
        m_lastStats.depthCompleted = 1;
        m_lastStats.nodesVisited = 1;
        m_lastStats.bestMove = rootMoves[0];
        if (m_logLevel != LogLevel::Off) {
            std::cout << "[Engine] Coup force : " << formatMove(rootMoves[0]) << "\n\n";
        }
        return rootMoves[0];
    }

    m_startTime = std::chrono::steady_clock::now();
    m_timeLimitMs = std::clamp(timeLimitMs, 10, MAX_SEARCH_TIME_MS);
    m_timeUp.store(false, std::memory_order_relaxed);
    m_nodesVisited = 0;
    m_qNodesVisited = 0;
    m_cutoffs = 0;
    m_ttHits = 0;
    m_killerMoves = {};
    decayHistoryTable();

    Color rootSide = board.getSideToMove();
    bool isMaxing = (rootSide == Color::white);
    uint64_t rootHash = computeZobristHash(board);
    m_searchHistory[0] = rootHash;

    int depthLimit = std::clamp(maxDepth, 1, MAX_PLY - 1);
    Move bestMove = rootMoves[0];
    int bestScore = 0;
    int completedDepth = 0;

    for (int depth = 1; depth <= depthLimit; ++depth) {
        sortMoves(rootMoves, rootSide, 0, bestMove);

        Move iterationBestMove = rootMoves[0];
        int iterationBestScore = isMaxing ? -INF : INF;
        int alpha = -INF;
        int beta = INF;

        for (size_t i = 0; i < rootMoves.size(); ++i) {
            const Move& move = rootMoves[i];
            board.makeMove(move);

            int score = 0;
            if (i == 0) {
                score = alphabeta(board, depth - 1, 1, alpha, beta, !isMaxing, true);
            } else if (isMaxing) {
                score = alphabeta(board, depth - 1, 1, alpha, alpha + 1, false, true);
                if (score > alpha && score < beta && !m_timeUp.load(std::memory_order_relaxed)) {
                    score = alphabeta(board, depth - 1, 1, alpha, beta, false, true);
                }
            } else {
                score = alphabeta(board, depth - 1, 1, beta - 1, beta, true, true);
                if (score < beta && score > alpha && !m_timeUp.load(std::memory_order_relaxed)) {
                    score = alphabeta(board, depth - 1, 1, alpha, beta, true, true);
                }
            }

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

        m_tt[rootHash & (TT_SIZE - 1)] = TTEntry{
            rootHash, scoreToTT(bestScore, 0), depth, TTFlag::Exact, bestMove
        };

        logIteration(depth, bestScore, bestMove);

        if (std::abs(bestScore) >= MATE_THRESHOLD) {
            break;
        }
    }

    updateStats(completedDepth, bestScore, bestMove);
    logSummary();

    return bestMove;
}

int Engine::alphabeta(Board& board, int depth, int ply, int alpha, int beta, bool isMaxing, bool allowNull) {
    if (isTimeExpired()) {
        return 0;
    }

    if (ply >= MAX_PLY) {
        return evaluatePosition(board);
    }

    uint64_t hash = computeZobristHash(board);
    if (ply > 0 && isRepetition(hash, ply)) {
        return 0;
    }

    m_searchHistory[ply] = hash;

    Color side = board.getSideToMove();
    bool inCheck = board.isInCheck(side);

    int searchDepth = depth + ((inCheck && ply < MAX_PLY - 4) ? 1 : 0);

    int origAlpha = alpha;
    int origBeta = beta;
    Move ttMove{};

    const TTEntry& ttEntry = m_tt[hash & (TT_SIZE - 1)];
    if (ttEntry.hash == hash) {
        ttMove = ttEntry.bestMove;
        if (ttEntry.depth >= searchDepth) {
            int ttScore = scoreFromTT(ttEntry.score, ply);
            if (ttEntry.flag == TTFlag::Exact) {
                ++m_ttHits;
                return ttScore;
            }
            if (ttEntry.flag == TTFlag::Upper && ttScore <= alpha) {
                ++m_ttHits;
                return ttScore;
            }
            if (ttEntry.flag == TTFlag::Lower && ttScore >= beta) {
                ++m_ttHits;
                return ttScore;
            }
        }
    }

    if (searchDepth <= 0) {
        return quiescence(board, ply, alpha, beta, isMaxing, 0);
    }

    if (allowNull && !inCheck && searchDepth >= 3 && hasNonPawnMaterial(board, side)) {
        int reduction = (searchDepth >= 6) ? 3 : 2;
        board.makeNullMove();

        int nullScore = isMaxing
            ? alphabeta(board, searchDepth - 1 - reduction, ply + 1, beta - 1, beta, false, false)
            : alphabeta(board, searchDepth - 1 - reduction, ply + 1, alpha, alpha + 1, true, false);

        board.unmakeNullMove();

        if (m_timeUp.load(std::memory_order_relaxed)) {
            return 0;
        }
        if ((isMaxing && nullScore >= beta) || (!isMaxing && nullScore <= alpha)) {
            ++m_cutoffs;
            return isMaxing ? beta : alpha;
        }
    }

    std::vector<Move>& moves = m_moveBuffers[ply];
    m_generator.generateLegalMoves(board, moves);

    if (moves.empty()) {
        if (inCheck) {
            return isMaxing ? (-MATE_SCORE + ply) : (MATE_SCORE - ply);
        }
        return 0;
    }

    sortMoves(moves, side, ply, ttMove);

    Move localBestMove = moves[0];
    int bestValue = isMaxing ? -INF : INF;
    int nextDepth = searchDepth - 1;

    for (size_t i = 0; i < moves.size(); ++i) {
        const Move& move = moves[i];
        board.makeMove(move);

        bool canReduce = (searchDepth >= 3 && i >= 3 && !inCheck && isQuietMove(move));
        int lmrReduction = canReduce ? ((i >= 8 && searchDepth >= 5) ? 2 : 1) : 0;
        int reducedDepth = std::max(0, nextDepth - lmrReduction);

        int score = 0;
        if (i == 0) {
            score = alphabeta(board, nextDepth, ply + 1, alpha, beta, !isMaxing, true);
        } else if (isMaxing) {
            score = alphabeta(board, reducedDepth, ply + 1, alpha, alpha + 1, false, true);
            if (lmrReduction > 0 && score > alpha && !m_timeUp.load(std::memory_order_relaxed)) {
                score = alphabeta(board, nextDepth, ply + 1, alpha, alpha + 1, false, true);
            }
            if (score > alpha && score < beta && !m_timeUp.load(std::memory_order_relaxed)) {
                score = alphabeta(board, nextDepth, ply + 1, alpha, beta, false, true);
            }
        } else {
            score = alphabeta(board, reducedDepth, ply + 1, beta - 1, beta, true, true);
            if (lmrReduction > 0 && score < beta && !m_timeUp.load(std::memory_order_relaxed)) {
                score = alphabeta(board, nextDepth, ply + 1, beta - 1, beta, true, true);
            }
            if (score < beta && score > alpha && !m_timeUp.load(std::memory_order_relaxed)) {
                score = alphabeta(board, nextDepth, ply + 1, alpha, beta, true, true);
            }
        }

        board.unmakeMove();

        if (m_timeUp.load(std::memory_order_relaxed)) {
            return bestValue;
        }

        if (isMaxing) {
            if (score > bestValue) {
                bestValue = score;
                localBestMove = move;
            }
            alpha = std::max(alpha, bestValue);
            if (bestValue >= beta) {
                ++m_cutoffs;
                recordQuietCutoff(move, side, searchDepth, ply);
                break;
            }
        } else {
            if (score < bestValue) {
                bestValue = score;
                localBestMove = move;
            }
            beta = std::min(beta, bestValue);
            if (bestValue <= alpha) {
                ++m_cutoffs;
                recordQuietCutoff(move, side, searchDepth, ply);
                break;
            }
        }
    }

    if (!m_timeUp.load(std::memory_order_relaxed)) {
        TTFlag flag = TTFlag::Exact;
        if (bestValue <= origAlpha) {
            flag = TTFlag::Upper;
        } else if (bestValue >= origBeta) {
            flag = TTFlag::Lower;
        }

        TTEntry& entry = m_tt[hash & (TT_SIZE - 1)];
        if (entry.hash != hash || searchDepth >= entry.depth) {
            entry = TTEntry{ hash, scoreToTT(bestValue, ply), searchDepth, flag, localBestMove };
        }
    }

    return bestValue;
}

int Engine::quiescence(Board& board, int ply, int alpha, int beta, bool isMaxing, int qDepth) {
    if (isTimeExpired()) {
        return 0;
    }

    ++m_qNodesVisited;

    int standPat = evaluatePosition(board);
    if (qDepth >= MAX_QUIESCENCE_DEPTH || ply >= static_cast<int>(m_moveBuffers.size()) - 1) {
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

    std::vector<Move>& captures = m_moveBuffers[ply];
    m_generator.generateLegalCaptures(board, captures);

    if (captures.empty()) {
        return standPat;
    }

    Color side = board.getSideToMove();
    Move noMove{};
    sortMoves(captures, side, MAX_PLY, noMove);

    int bestValue = standPat;
    for (const Move& move : captures) {
        if (move.flag != MoveFlag::promotion) {
            int gain = (move.flag == MoveFlag::en_passant)
                ? PAWN_VALUE
                : PIECE_VALUES[static_cast<int>(move.capturedPiece)];
            if (isMaxing && (standPat + gain + DELTA_PRUNING_MARGIN < alpha)) {
                continue;
            }
            if (!isMaxing && (standPat - gain - DELTA_PRUNING_MARGIN > beta)) {
                continue;
            }
        }

        board.makeMove(move);
        int score = quiescence(board, ply + 1, alpha, beta, !isMaxing, qDepth + 1);
        board.unmakeMove();

        if (m_timeUp.load(std::memory_order_relaxed)) {
            return bestValue;
        }

        if (isMaxing) {
            bestValue = std::max(bestValue, score);
            if (bestValue >= beta) {
                ++m_cutoffs;
                break;
            }
            alpha = std::max(alpha, bestValue);
        } else {
            bestValue = std::min(bestValue, score);
            if (bestValue <= alpha) {
                ++m_cutoffs;
                break;
            }
            beta = std::min(beta, bestValue);
        }
    }

    return bestValue;
}

int Engine::evaluatePosition(const Board& board) const {
    int phase = computeGamePhase(board);

    return evaluateMaterialAndPST(board, phase)
         + evaluatePawnStructure(board)
         + evaluatePieceBonuses(board)
         + evaluateMobility(board, phase)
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
    uint64_t wAttacks = whitePawnAttacks(wPawns);
    uint64_t bAttacks = blackPawnAttacks(bPawns);

    int score = 0;

    for (int file = 0; file < 8; ++file) {
        int wCount = std::popcount(wPawns & FILE_MASKS[file]);
        if (wCount > 1) score -= (wCount - 1) * DOUBLED_PAWN_PENALTY;

        int bCount = std::popcount(bPawns & FILE_MASKS[file]);
        if (bCount > 1) score += (bCount - 1) * DOUBLED_PAWN_PENALTY;
    }

    uint64_t wIter = wPawns;
    while (wIter != 0) {
        int sq = std::countr_zero(wIter);
        int file = sq % 8;
        int rank = sq / 8;
        uint64_t bit = 1ULL << sq;

        bool isolated = (wPawns & ADJACENT_FILE_MASKS[file]) == 0;
        if (isolated) {
            score -= ISOLATED_PAWN_PENALTY;
        }

        if ((wAttacks & bit) != 0) {
            score += PROTECTED_PAWN_BONUS;
        } else if (!isolated && rank < 7) {
            uint64_t behindMask = (1ULL << ((rank + 1) * 8)) - 1ULL;
            bool noSupportBehind = (wPawns & ADJACENT_FILE_MASKS[file] & behindMask) == 0;
            bool stopAttacked = (bAttacks & (1ULL << (sq + 8))) != 0;
            if (noSupportBehind && stopAttacked) {
                score -= BACKWARD_PAWN_PENALTY;
            }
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
        uint64_t bit = 1ULL << sq;

        bool isolated = (bPawns & ADJACENT_FILE_MASKS[file]) == 0;
        if (isolated) {
            score += ISOLATED_PAWN_PENALTY;
        }

        if ((bAttacks & bit) != 0) {
            score -= PROTECTED_PAWN_BONUS;
        } else if (!isolated && rank > 0) {
            uint64_t behindMask = ~0ULL << (rank * 8);
            bool noSupportBehind = (bPawns & ADJACENT_FILE_MASKS[file] & behindMask) == 0;
            bool stopAttacked = (wAttacks & (1ULL << (sq - 8))) != 0;
            if (noSupportBehind && stopAttacked) {
                score += BACKWARD_PAWN_PENALTY;
            }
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

    if (board.getPieceBitboard(Piece::w_bishop).count() >= 2) score += BISHOP_PAIR_BONUS;
    if (board.getPieceBitboard(Piece::b_bishop).count() >= 2) score -= BISHOP_PAIR_BONUS;

    uint64_t wPawns = board.getPieceBitboard(Piece::w_pawn).to_ullong();
    uint64_t bPawns = board.getPieceBitboard(Piece::b_pawn).to_ullong();
    uint64_t wPawnAtk = whitePawnAttacks(wPawns);
    uint64_t bPawnAtk = blackPawnAttacks(bPawns);
    uint64_t occupancy = board.getWhitePieces().to_ullong() | board.getBlackPieces().to_ullong();

    uint64_t wRooks = board.getPieceBitboard(Piece::w_rook).to_ullong();
    int wRookSq1 = -1;
    while (wRooks != 0) {
        int sq = std::countr_zero(wRooks);
        int file = sq % 8;
        int rank = sq / 8;

        if ((wPawns & FILE_MASKS[file]) == 0) {
            score += ((bPawns & FILE_MASKS[file]) == 0) ? ROOK_OPEN_FILE_BONUS : ROOK_SEMI_OPEN_BONUS;
        }
        if (rank == 6) {
            score += ROOK_SEVENTH_BONUS;
        }
        if (wRookSq1 == -1) {
            wRookSq1 = sq;
        } else if (areRooksConnected(wRookSq1, sq, occupancy)) {
            score += CONNECTED_ROOKS_BONUS;
        }

        wRooks &= (wRooks - 1);
    }

    uint64_t bRooks = board.getPieceBitboard(Piece::b_rook).to_ullong();
    int bRookSq1 = -1;
    while (bRooks != 0) {
        int sq = std::countr_zero(bRooks);
        int file = sq % 8;
        int rank = sq / 8;

        if ((bPawns & FILE_MASKS[file]) == 0) {
            score -= ((wPawns & FILE_MASKS[file]) == 0) ? ROOK_OPEN_FILE_BONUS : ROOK_SEMI_OPEN_BONUS;
        }
        if (rank == 1) {
            score -= ROOK_SEVENTH_BONUS;
        }
        if (bRookSq1 == -1) {
            bRookSq1 = sq;
        } else if (areRooksConnected(bRookSq1, sq, occupancy)) {
            score -= CONNECTED_ROOKS_BONUS;
        }

        bRooks &= (bRooks - 1);
    }

    uint64_t wKnights = board.getPieceBitboard(Piece::w_knight).to_ullong();
    while (wKnights != 0) {
        int sq = std::countr_zero(wKnights);
        int file = sq % 8;
        int rank = sq / 8;
        if (rank >= 3 && rank <= 5 && (wPawnAtk & (1ULL << sq)) != 0) {
            uint64_t frontMask = ~0ULL << ((rank + 1) * 8);
            if ((bPawns & ADJACENT_FILE_MASKS[file] & frontMask) == 0) {
                score += KNIGHT_OUTPOST_BONUS;
            }
        }
        wKnights &= (wKnights - 1);
    }

    uint64_t bKnights = board.getPieceBitboard(Piece::b_knight).to_ullong();
    while (bKnights != 0) {
        int sq = std::countr_zero(bKnights);
        int file = sq % 8;
        int rank = sq / 8;
        if (rank >= 2 && rank <= 4 && (bPawnAtk & (1ULL << sq)) != 0) {
            uint64_t frontMask = (1ULL << (rank * 8)) - 1ULL;
            if ((wPawns & ADJACENT_FILE_MASKS[file] & frontMask) == 0) {
                score -= KNIGHT_OUTPOST_BONUS;
            }
        }
        bKnights &= (bKnights - 1);
    }

    return score;
}

int Engine::evaluateMobility(const Board& board, int phase) const {
    static constexpr int BISHOP_DR[4] = { 1, 1, -1, -1 };
    static constexpr int BISHOP_DF[4] = { 1, -1, 1, -1 };
    static constexpr int ROOK_DR[4]   = { 1, -1, 0, 0 };
    static constexpr int ROOK_DF[4]   = { 0, 0, 1, -1 };

    uint64_t whiteOcc = board.getWhitePieces().to_ullong();
    uint64_t blackOcc = board.getBlackPieces().to_ullong();
    uint64_t occupancy = whiteOcc | blackOcc;

    auto sideMobility = [&](bool isWhite) {
        uint64_t friendly = isWhite ? whiteOcc : blackOcc;
        uint64_t knights = board.getPieceBitboard(isWhite ? Piece::w_knight : Piece::b_knight).to_ullong();
        uint64_t bishops = board.getPieceBitboard(isWhite ? Piece::w_bishop : Piece::b_bishop).to_ullong();
        uint64_t rooks   = board.getPieceBitboard(isWhite ? Piece::w_rook   : Piece::b_rook).to_ullong();
        uint64_t queens  = board.getPieceBitboard(isWhite ? Piece::w_queen  : Piece::b_queen).to_ullong();

        int mob = 0;

        while (knights != 0) {
            mob += (countKnightMobility(std::countr_zero(knights), friendly) - 4) * 4;
            knights &= (knights - 1);
        }
        while (bishops != 0) {
            mob += (countSlidingMobility(std::countr_zero(bishops), occupancy, friendly, BISHOP_DR, BISHOP_DF, 4) - 6) * 4;
            bishops &= (bishops - 1);
        }
        while (rooks != 0) {
            mob += (countSlidingMobility(std::countr_zero(rooks), occupancy, friendly, ROOK_DR, ROOK_DF, 4) - 7) * 3;
            rooks &= (rooks - 1);
        }
        while (queens != 0) {
            int sq = std::countr_zero(queens);
            int qMob = countSlidingMobility(sq, occupancy, friendly, BISHOP_DR, BISHOP_DF, 4)
                     + countSlidingMobility(sq, occupancy, friendly, ROOK_DR, ROOK_DF, 4);
            mob += (qMob - 14) * 2;
            queens &= (queens - 1);
        }
        return mob;
    };

    int rawMobility = sideMobility(true) - sideMobility(false);
    return (rawMobility * (12 + phase)) / (12 + MAX_GAME_PHASE);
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