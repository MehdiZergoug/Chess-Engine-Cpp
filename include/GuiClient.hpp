#pragma once

#include <SFML/Graphics.hpp>
#include <optional>
#include <unordered_map>
#include <utility>
#include <vector>
#include "Board.hpp"
#include "MoveGenerator.hpp"
#include "Types.hpp"

class GuiClient {
    friend class GuiClientTest;

public:
    explicit GuiClient(bool headless = false);
    void run();

private:
    static constexpr int TILE_SIZE = 100;
    static constexpr int BOARD_SIZE = 8;

    sf::RenderWindow m_window;
    Board m_board;
    MoveGenerator m_generator;

    std::unordered_map<Piece, sf::Texture> m_textures;
    std::vector<Move> m_legalMoves;
    std::optional<Square> m_selectedSquare;
    std::optional<std::pair<Square, Square>> m_pendingPromotion;
    bool m_gameOver{ false };

    bool loadTextures();
    void handleEvents();
    void handleMouseClick(int mouseX, int mouseY);
    void handlePromotionClick(int mouseX, int mouseY);
    void executePromotion(Piece chosenPiece);
    void updateGameState();

    void render();
    void drawBoard();
    void drawMoveHints();
    void drawPieces();
    void drawPromotionMenu();

    Square screenToSquare(int x, int y) const;
    sf::Vector2f squareToScreen(Square sq) const;
};
