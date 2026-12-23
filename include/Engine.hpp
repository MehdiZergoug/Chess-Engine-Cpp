#pragma once

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <vector>
#include "Board.hpp"
#include "MoveGenerator.hpp"
#include "Types.hpp"

enum class LogLevel {
    Off,
    Summary,
    Detailed
};

struct SearchStats {
    int depthCompleted{ 0 };
    int bestScore{ 0 };
    uint64_t nodesVisited{ 0 };
    uint64_t qNodesVisited{ 0 };
    uint64_t cutoffs{ 0 };
    uint64_t ttHits{ 0 };
    int64_t elapsedMs{ 0 };
    uint64_t nps{ 0 };
    Move bestMove{};
};

class Engine {
public:
    Engine();

    void setLogging(bool enabled) { m_logLevel = enabled ? LogLevel::Detailed : LogLevel::Off; }
    void setLogLevel(LogLevel level) { m_logLevel = level; }
    LogLevel getLogLevel() const { return m_logLevel; }
    const SearchStats& getLastSearchStats() const { return m_lastStats; }

    void clearHistory();
    void clearTranspositionTable();
    void recordPosition(const Board& board);

    Move findBestMove(Board& board, int timeLimitMs = DEFAULT_SEARCH_TIME_MS, int maxDepth = MAX_PLY - 1);
    void stopSearch();

private:
    static constexpr int DEFAULT_SEARCH_TIME_MS = 4000;
    static constexpr int MAX_SEARCH_TIME_MS = 3600000; // 1 heure (plafond de securite)
    static constexpr int MAX_PLY = 64;
    static constexpr size_t TT_SIZE = 1ULL << 20; // 1 048 576 entrees (~24 Mo)

    enum class TTFlag : uint8_t {
        None,
        Exact,
        Lower,
        Upper
    };

    struct TTEntry {
        uint64_t hash{ 0 };
        int score{ 0 };
        int depth{ -1 };
        TTFlag flag{ TTFlag::None };
        Move bestMove{};
    };

    MoveGenerator m_generator;

    std::chrono::steady_clock::time_point m_startTime;
    int m_timeLimitMs{ DEFAULT_SEARCH_TIME_MS };
    std::atomic<bool> m_timeUp{ false };

    uint64_t m_nodesVisited{ 0 };
    uint64_t m_qNodesVisited{ 0 };
    uint64_t m_cutoffs{ 0 };
    uint64_t m_ttHits{ 0 };
    LogLevel m_logLevel{ LogLevel::Off };
    SearchStats m_lastStats{};

    std::array<std::array<uint64_t, 64>, 12> m_zobristPieces{};
    uint64_t m_zobristBlackToMove{ 0 };
    std::array<uint64_t, 16> m_zobristCastling{};
    std::array<uint64_t, 9> m_zobristEnPassant{};
    std::vector<TTEntry> m_tt;

    std::array<std::vector<Move>, MAX_PLY + 12> m_moveBuffers{};
    std::array<std::array<Move, 2>, MAX_PLY> m_killerMoves{};
    std::array<std::array<std::array<int, 64>, 64>, 2> m_historyTable{};

    std::vector<uint64_t> m_gameHistory;
    std::array<uint64_t, MAX_PLY + 12> m_searchHistory{};

    void initZobrist();
    uint64_t computeZobristHash(const Board& board) const;
    bool isRepetition(uint64_t hash, int ply) const;

    bool isTimeExpired();
    void decayHistoryTable();
    void recordQuietCutoff(const Move& move, Color side, int depth, int ply);
    void sortMoves(std::vector<Move>& moves, Color side, int ply, const Move& ttMove) const;
    int scoreMove(const Move& move, Color side, int ply, const Move& ttMove) const;

    int alphabeta(Board& board, int depth, int ply, int alpha, int beta, bool isMaxing, bool allowNull);
    int quiescence(Board& board, int ply, int alpha, int beta, bool isMaxing, int qDepth = 0);

    int evaluatePosition(const Board& board) const;
    int evaluateMaterialAndPST(const Board& board, int phase) const;
    int evaluatePawnStructure(const Board& board) const;
    int evaluatePieceBonuses(const Board& board) const;
    int evaluateMobility(const Board& board, int phase) const;
    int evaluateCenterControl(const Board& board) const;
    int evaluateKingSafety(const Board& board, int phase) const;

    int64_t elapsedMilliseconds() const;
    void updateStats(int depth, int score, const Move& bestMove);
    void logIteration(int depth, int score, const Move& bestMove) const;
    void logSummary() const;
};