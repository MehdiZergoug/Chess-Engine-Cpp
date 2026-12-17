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
    int64_t elapsedMs{ 0 };
    uint64_t nps{ 0 };
    Move bestMove{};
};

class Engine {
public:
    Engine() = default;

    void setLogging(bool enabled) { m_logLevel = enabled ? LogLevel::Detailed : LogLevel::Off; }
    void setLogLevel(LogLevel level) { m_logLevel = level; }
    LogLevel getLogLevel() const { return m_logLevel; }
    const SearchStats& getLastSearchStats() const { return m_lastStats; }

    Move findBestMove(Board& board, int timeLimitMs = MAX_SEARCH_TIME_MS, int maxDepth = MAX_PLY);
    void stopSearch();

private:
    static constexpr int MAX_SEARCH_TIME_MS = 4000;
    static constexpr int MAX_PLY = 64;

    MoveGenerator m_generator;

    std::chrono::steady_clock::time_point m_startTime;
    int m_timeLimitMs{ MAX_SEARCH_TIME_MS };
    std::atomic<bool> m_timeUp{ false };

    uint64_t m_nodesVisited{ 0 };
    uint64_t m_qNodesVisited{ 0 };
    uint64_t m_cutoffs{ 0 };
    LogLevel m_logLevel{ LogLevel::Off };
    SearchStats m_lastStats{};

    std::array<std::array<Move, 2>, MAX_PLY> m_killerMoves{};

    bool isTimeExpired();
    void storeKillerMove(const Move& move, int ply);
    void sortMoves(std::vector<Move>& moves, int ply, const Move& pvMove) const;
    int scoreMove(const Move& move, int ply, const Move& pvMove) const;

    int alphabeta(Board& board, int depth, int ply, int alpha, int beta, bool isMaxing);
    int quiescence(Board& board, int alpha, int beta, bool isMaxing, int qDepth = 0);

    int evaluatePosition(const Board& board) const;
    int evaluateMaterialAndPST(const Board& board, int phase) const;
    int evaluatePawnStructure(const Board& board) const;
    int evaluatePieceBonuses(const Board& board) const;
    int evaluateCenterControl(const Board& board) const;
    int evaluateKingSafety(const Board& board, int phase) const;

    int64_t elapsedMilliseconds() const;
    void updateStats(int depth, int score, const Move& bestMove);
    void logIteration(int depth, int score, const Move& bestMove) const;
    void logSummary() const;
};