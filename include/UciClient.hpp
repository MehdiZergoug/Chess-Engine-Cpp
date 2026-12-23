#pragma once

#include <iostream>
#include <sstream>
#include <string>
#include "Board.hpp"
#include "Engine.hpp"
#include "MoveGenerator.hpp"
#include "Types.hpp"

class UciClient {
public:
    explicit UciClient(std::istream& in = std::cin, std::ostream& out = std::cout);

    void run();
    bool processCommand(const std::string& line);

    static std::string formatMove(const Move& move);

private:
    std::istream& m_in;
    std::ostream& m_out;

    Board m_board;
    MoveGenerator m_generator;
    Engine m_engine;

    void handleUci();
    void handleIsReady();
    void handleNewGame();
    void handlePosition(std::istringstream& iss);
    void handleGo(std::istringstream& iss);

    bool applyUciMove(const std::string& moveStr);
    int computeAllocatedTimeMs(int movetime, int wtime, int btime, int winc, int binc, int movestogo) const;
};