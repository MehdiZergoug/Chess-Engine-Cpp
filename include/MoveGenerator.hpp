#pragma once

#include <vector>
#include "Board.hpp"
#include "Types.hpp"

class MoveGenerator {
public:
    MoveGenerator() = default;

    std::vector<Move> generateLegalMoves(Board& board) const;
    void generateLegalMoves(Board& board, std::vector<Move>& outMoves) const;

    std::vector<Move> generatePseudoLegalMoves(const Board& board) const;
    void generatePseudoLegalMoves(const Board& board, std::vector<Move>& outMoves) const;

    std::vector<Move> generateLegalCaptures(Board& board) const;
    void generateLegalCaptures(Board& board, std::vector<Move>& outMoves) const;

private:
    void generatePawnMoves(const Board& board, std::vector<Move>& moves) const;
    void generateKnightMoves(const Board& board, std::vector<Move>& moves) const;
    void generateSlidingMoves(const Board& board, Piece piece, const int* directions, int dirCount, std::vector<Move>& moves) const;
    void generateBishopMoves(const Board& board, std::vector<Move>& moves) const;
    void generateRookMoves(const Board& board, std::vector<Move>& moves) const;
    void generateQueenMoves(const Board& board, std::vector<Move>& moves) const;
    void generateKingMoves(const Board& board, std::vector<Move>& moves) const;
    void generateCastlingMoves(const Board& board, std::vector<Move>& moves) const;
};