#pragma once

#include <atomic>
#include <chrono>
#include "Board.hpp"
#include "MoveGenerator.hpp"
#include "Types.hpp"

class Engine {
private:
    static constexpr int MAX_SEARCH_TIME_MS = 4000;

    MoveGenerator m_generator;

    std::chrono::steady_clock::time_point m_startTime;
    int m_timeLimitMs{ MAX_SEARCH_TIME_MS };
    std::atomic<bool> m_timeUp{ false };
    uint64_t m_nodesVisited{ 0 };

    bool isTimeExpired();
    int alphabeta(Board& board, int depth, int alpha, int beta, bool isMaxing);

    int evaluatePosition(const Board& board) const;
    int evaluateMaterial(const Board& board) const;
    int evaluateCenterControl(const Board& board) const;
    int evaluateKingSafety(const Board& board) const;

public:
    Engine() = default;

    Move findBestMove(Board& board, int timeLimitMs = MAX_SEARCH_TIME_MS, int maxDepth = 64);
    void stopSearch();
};