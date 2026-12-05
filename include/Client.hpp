#pragma once

#include "Board.hpp"
#include "Engine.hpp"
#include "MoveGenerator.hpp"

class Client {
private:
    Board board;
    MoveGenerator moveGenerator;
    Engine engine;

public:
    Client() = default;

    void run();
};