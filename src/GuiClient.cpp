#include "GuiClient.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <iostream>
#include <string>

GuiClient::GuiClient(bool headless)
{
    if (headless) {
        m_gameMode = GameMode::HumanVsHuman;
        m_inSetupMenu = false;
    } else {
        m_window.create(sf::VideoMode(TILE_SIZE * BOARD_SIZE, TILE_SIZE * BOARD_SIZE), "Chess Engine", sf::Style::Titlebar | sf::Style::Close);
        m_window.setFramerateLimit(60);

        if (!loadTextures()) {
            std::cerr << "Erreur lors du chargement des textures dans assets/pieces/\n";
        }
    }

    updateGameState();
}

GuiClient::~GuiClient() {
    cancelAiSearch();
}

void GuiClient::run() {
    while (m_window.isOpen()) {
        handleEvents();
        updateAiTurn();
        render();
    }
}

void GuiClient::cancelAiSearch() {
    if (m_aiThinking) {
        m_engine.stopSearch();
        if (m_aiFuture.valid()) {
            m_aiFuture.wait();
        }
        m_aiThinking = false;
    }
}

void GuiClient::startNewGame(GameMode mode) {
    cancelAiSearch();
    m_gameMode = mode;
    m_board = Board{};
    m_selectedSquare.reset();
    m_pendingPromotion.reset();
    m_inSetupMenu = false;
    updateGameState();
}

bool GuiClient::isAiTurn() const {
    if (m_gameOver || m_inSetupMenu || m_pendingPromotion) {
        return false;
    }

    Color turn = m_board.getSideToMove();
    switch (m_gameMode) {
        case GameMode::HumanVsHuman:   return false;
        case GameMode::HumanWhiteVsAi: return turn == Color::black;
        case GameMode::HumanBlackVsAi: return turn == Color::white;
        case GameMode::AiVsAi:         return true;
    }
    return false;
}

void GuiClient::updateAiTurn() {
    if (!isAiTurn()) {
        return;
    }

    if (!m_aiThinking) {
        m_aiThinking = true;
        updateGameState();

        Board boardCopy = m_board;
        m_aiFuture = std::async(std::launch::async, [this, boardCopy]() mutable {
            return m_engine.findBestMove(boardCopy);
        });
        return;
    }

    if (m_aiFuture.valid() &&
        m_aiFuture.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready) {
        Move aiMove = m_aiFuture.get();
        m_aiThinking = false;

        if (aiMove.from != Square::no_sqr && aiMove.to != Square::no_sqr) {
            m_board.makeMove(aiMove);
            m_selectedSquare.reset();
            updateGameState();
        }
    }
}

bool GuiClient::loadTextures() {
    const std::array<std::pair<Piece, std::string>, 12> assets = {{
        { Piece::w_pawn,   "assets/pieces/w_pawn.png" },
        { Piece::w_knight, "assets/pieces/w_knight.png" },
        { Piece::w_bishop, "assets/pieces/w_bishop.png" },
        { Piece::w_rook,   "assets/pieces/w_rook.png" },
        { Piece::w_queen,  "assets/pieces/w_queen.png" },
        { Piece::w_king,   "assets/pieces/w_king.png" },
        { Piece::b_pawn,   "assets/pieces/b_pawn.png" },
        { Piece::b_knight, "assets/pieces/b_knight.png" },
        { Piece::b_bishop, "assets/pieces/b_bishop.png" },
        { Piece::b_rook,   "assets/pieces/b_rook.png" },
        { Piece::b_queen,  "assets/pieces/b_queen.png" },
        { Piece::b_king,   "assets/pieces/b_king.png" }
    }};

    bool ok = true;
    for (const auto& [piece, path] : assets) {
        sf::Texture texture;
        if (!texture.loadFromFile(path)) {
            std::cerr << "Texture introuvable : " << path << '\n';
            ok = false;
            continue;
        }
        texture.setSmooth(true);
        m_textures[piece] = std::move(texture);
    }

    return ok;
}

void GuiClient::handleEvents() {
    sf::Event event;
    while (m_window.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            cancelAiSearch();
            m_window.close();
            continue;
        }

        if (event.type == sf::Event::MouseButtonPressed) {
            if (m_inSetupMenu) {
                if (event.mouseButton.button == sf::Mouse::Left) {
                    handleSetupMenuClick(event.mouseButton.x, event.mouseButton.y);
                }
                continue;
            }

            if (event.mouseButton.button == sf::Mouse::Left) {
                if (m_pendingPromotion) {
                    handlePromotionClick(event.mouseButton.x, event.mouseButton.y);
                } else if (!isAiTurn()) {
                    handleMouseClick(event.mouseButton.x, event.mouseButton.y);
                }
            } else if (event.mouseButton.button == sf::Mouse::Right) {
                if (m_pendingPromotion) {
                    m_pendingPromotion.reset();
                } else if (!m_aiThinking) {
                    m_board.unmakeMove();
                    if ((m_gameMode == GameMode::HumanWhiteVsAi || m_gameMode == GameMode::HumanBlackVsAi) && isAiTurn()) {
                        m_board.unmakeMove();
                    }
                    m_selectedSquare.reset();
                    updateGameState();
                }
            }
        } else if (event.type == sf::Event::KeyPressed) {
            if (event.key.code == sf::Keyboard::M) {
                cancelAiSearch();
                m_inSetupMenu = !m_inSetupMenu;
                updateGameState();
            } else if (event.key.code == sf::Keyboard::Num1) {
                startNewGame(GameMode::HumanVsHuman);
            } else if (event.key.code == sf::Keyboard::Num2) {
                startNewGame(GameMode::HumanWhiteVsAi);
            } else if (event.key.code == sf::Keyboard::Num3) {
                startNewGame(GameMode::HumanBlackVsAi);
            } else if (event.key.code == sf::Keyboard::Num4) {
                startNewGame(GameMode::AiVsAi);
            } else if (event.key.code == sf::Keyboard::Escape && m_pendingPromotion) {
                m_pendingPromotion.reset();
            } else if (event.key.code == sf::Keyboard::Z && !m_pendingPromotion && !m_inSetupMenu && !m_aiThinking) {
                m_board.unmakeMove();
                if ((m_gameMode == GameMode::HumanWhiteVsAi || m_gameMode == GameMode::HumanBlackVsAi) && isAiTurn()) {
                    m_board.unmakeMove();
                }
                m_selectedSquare.reset();
                updateGameState();
            } else if (event.key.code == sf::Keyboard::R && !m_inSetupMenu) {
                startNewGame(m_gameMode);
            }
        }
    }
}

void GuiClient::handleSetupMenuClick(int mouseX, int mouseY) {
    const float startX = 1.5f * TILE_SIZE;
    const float slotW = 1.1f * TILE_SIZE;
    const float gap = 0.2f * TILE_SIZE;
    const float modeY = 3.0f * TILE_SIZE;

    constexpr std::array<GameMode, 4> modes = {
        GameMode::HumanVsHuman,
        GameMode::HumanWhiteVsAi,
        GameMode::HumanBlackVsAi,
        GameMode::AiVsAi
    };

    for (int i = 0; i < 4; ++i) {
        float x = startX + i * (slotW + gap);
        if (mouseX >= x && mouseX <= x + slotW &&
            mouseY >= modeY && mouseY <= modeY + TILE_SIZE) {
            m_gameMode = modes[i];
            updateGameState();
            return;
        }
    }

    const float playX = 2.5f * TILE_SIZE;
    const float playY = 4.8f * TILE_SIZE;
    if (mouseX >= playX && mouseX <= playX + 3.0f * TILE_SIZE &&
        mouseY >= playY && mouseY <= playY + 0.8f * TILE_SIZE) {
        startNewGame(m_gameMode);
    }
}

void GuiClient::handleMouseClick(int mouseX, int mouseY) {
    if (m_gameOver || isAiTurn()) {
        return;
    }

    Square target = screenToSquare(mouseX, mouseY);
    if (target == Square::no_sqr) {
        return;
    }

    if (m_selectedSquare) {
        for (const Move& move : m_legalMoves) {
            if (move.from == *m_selectedSquare && move.to == target) {
                if (move.flag == MoveFlag::promotion) {
                    m_pendingPromotion = { move.from, move.to };
                    return;
                }

                m_board.makeMove(move);
                m_selectedSquare.reset();
                updateGameState();
                return;
            }
        }
    }

    Piece piece = m_board.pieceAt(target);
    if (piece != Piece::empty_sqr) {
        bool isWhitePiece = (piece >= Piece::w_pawn && piece <= Piece::w_king);
        bool isWhiteTurn = (m_board.getSideToMove() == Color::white);

        if (isWhitePiece == isWhiteTurn) {
            m_selectedSquare = target;
            return;
        }
    }

    m_selectedSquare.reset();
}

void GuiClient::handlePromotionClick(int mouseX, int mouseY) {
    bool isWhite = (m_board.getSideToMove() == Color::white);
    const std::array<Piece, 4> choices = {
        isWhite ? Piece::w_queen  : Piece::b_queen,
        isWhite ? Piece::w_rook   : Piece::b_rook,
        isWhite ? Piece::w_bishop : Piece::b_bishop,
        isWhite ? Piece::w_knight : Piece::b_knight
    };

    const float menuX = 2.0f * TILE_SIZE;
    const float menuY = 3.5f * TILE_SIZE;

    if (mouseY >= menuY && mouseY <= menuY + TILE_SIZE &&
        mouseX >= menuX && mouseX < menuX + 4.0f * TILE_SIZE) {
        int index = static_cast<int>((mouseX - menuX) / TILE_SIZE);
        executePromotion(choices[index]);
    } else {
        m_pendingPromotion.reset();
    }
}

void GuiClient::executePromotion(Piece chosenPiece) {
    if (!m_pendingPromotion) {
        return;
    }

    auto [from, to] = *m_pendingPromotion;
    for (const Move& move : m_legalMoves) {
        if (move.from == from && move.to == to &&
            move.flag == MoveFlag::promotion &&
            move.promotedPiece == chosenPiece) {
            m_board.makeMove(move);
            break;
        }
    }

    m_pendingPromotion.reset();
    m_selectedSquare.reset();
    updateGameState();
}

void GuiClient::updateGameState() {
    m_legalMoves = m_generator.generateLegalMoves(m_board);
    Color turn = m_board.getSideToMove();

    std::string modeLabel;
    switch (m_gameMode) {
        case GameMode::HumanVsHuman:   modeLabel = "Humain vs Humain"; break;
        case GameMode::HumanWhiteVsAi: modeLabel = "Humain (Blancs) vs IA"; break;
        case GameMode::HumanBlackVsAi: modeLabel = "IA (Blancs) vs Humain"; break;
        case GameMode::AiVsAi:         modeLabel = "IA vs IA"; break;
    }

    std::string configTag = " [" + modeLabel + "]";

    if (m_inSetupMenu) {
        m_window.setTitle("Chess Engine - Choix du mode (1-4 ou clic)" + configTag);
        return;
    }

    if (m_legalMoves.empty()) {
        m_gameOver = true;
        if (m_board.isInCheck(turn)) {
            std::string winner = (turn == Color::white) ? "Noirs" : "Blancs";
            m_window.setTitle("Chess Engine - Echec et Mat ! Victoire des " + winner + configTag);
        } else {
            m_window.setTitle("Chess Engine - Pat (Match nul)" + configTag);
        }
        return;
    }

    m_gameOver = false;
    std::string title = (turn == Color::white) ? "Chess Engine - Trait aux Blancs" : "Chess Engine - Trait aux Noirs";
    if (m_aiThinking) {
        title += " (IA reflechit...)";
    } else if (m_board.isInCheck(turn)) {
        title += " [ECHEC]";
    }
    m_window.setTitle(title + configTag);
}

void GuiClient::render() {
    m_window.clear();
    drawBoard();
    drawMoveHints();
    drawPieces();

    if (m_pendingPromotion) {
        drawPromotionMenu();
    } else if (m_inSetupMenu) {
        drawSetupMenu();
    }

    m_window.display();
}

void GuiClient::drawBoard() {
    const sf::Color lightTile(240, 217, 181);
    const sf::Color darkTile(181, 136, 99);
    const sf::Color highlight(246, 246, 105, 180);

    sf::RectangleShape rect(sf::Vector2f(static_cast<float>(TILE_SIZE), static_cast<float>(TILE_SIZE)));

    for (int rank = 0; rank < BOARD_SIZE; ++rank) {
        for (int file = 0; file < BOARD_SIZE; ++file) {
            Square sq = static_cast<Square>(rank * 8 + file);
            bool isLight = ((rank + file) % 2 != 0);

            rect.setFillColor(isLight ? lightTile : darkTile);
            rect.setPosition(squareToScreen(sq));
            m_window.draw(rect);

            if (m_selectedSquare && *m_selectedSquare == sq) {
                rect.setFillColor(highlight);
                m_window.draw(rect);
            }
        }
    }
}

void GuiClient::drawMoveHints() {
    if (!m_selectedSquare || m_pendingPromotion || m_inSetupMenu) {
        return;
    }

    constexpr float radius = 14.0f;
    sf::CircleShape dot(radius);
    dot.setFillColor(sf::Color(30, 30, 30, 95));
    dot.setOrigin(radius, radius);

    for (const Move& move : m_legalMoves) {
        if (move.from == *m_selectedSquare) {
            sf::Vector2f pos = squareToScreen(move.to);
            dot.setPosition(pos.x + TILE_SIZE / 2.0f, pos.y + TILE_SIZE / 2.0f);
            m_window.draw(dot);
        }
    }
}

void GuiClient::drawPieces() {
    constexpr float scaleRatio = 0.98f;

    for (int i = 0; i < 64; ++i) {
        Square sq = static_cast<Square>(i);
        Piece piece = m_board.pieceAt(sq);

        if (piece == Piece::empty_sqr) {
            continue;
        }

        auto it = m_textures.find(piece);
        if (it == m_textures.end()) {
            continue;
        }

        const sf::Texture& tex = it->second;
        sf::Vector2u size = tex.getSize();
        if (size.x == 0 || size.y == 0) {
            continue;
        }

        sf::Sprite sprite(tex);
        float scaleX = (TILE_SIZE * scaleRatio) / static_cast<float>(size.x);
        float scaleY = (TILE_SIZE * scaleRatio) / static_cast<float>(size.y);
        sprite.setScale(scaleX, scaleY);

        sf::Vector2f pos = squareToScreen(sq);
        float offsetX = (TILE_SIZE - size.x * scaleX) / 2.0f;
        float offsetY = (TILE_SIZE - size.y * scaleY) / 2.0f;
        sprite.setPosition(pos.x + offsetX, pos.y + offsetY);

        m_window.draw(sprite);
    }
}

void GuiClient::drawPromotionMenu() {
    const float boardPixels = static_cast<float>(TILE_SIZE * BOARD_SIZE);
    sf::RectangleShape backdrop(sf::Vector2f(boardPixels, boardPixels));
    backdrop.setFillColor(sf::Color(0, 0, 0, 140));
    m_window.draw(backdrop);

    bool isWhite = (m_board.getSideToMove() == Color::white);
    const std::array<Piece, 4> choices = {
        isWhite ? Piece::w_queen  : Piece::b_queen,
        isWhite ? Piece::w_rook   : Piece::b_rook,
        isWhite ? Piece::w_bishop : Piece::b_bishop,
        isWhite ? Piece::w_knight : Piece::b_knight
    };

    const float menuX = 2.0f * TILE_SIZE;
    const float menuY = 3.5f * TILE_SIZE;
    sf::Vector2i mouse = sf::Mouse::getPosition(m_window);

    for (int i = 0; i < 4; ++i) {
        float x = menuX + i * TILE_SIZE;
        float y = menuY;

        bool hovered = (mouse.x >= x && mouse.x < x + TILE_SIZE &&
                        mouse.y >= y && mouse.y < y + TILE_SIZE);

        sf::RectangleShape slot(sf::Vector2f(static_cast<float>(TILE_SIZE), static_cast<float>(TILE_SIZE)));
        slot.setPosition(x, y);
        slot.setFillColor(hovered ? sf::Color(246, 246, 105) : sf::Color(240, 217, 181));
        slot.setOutlineThickness(2.0f);
        slot.setOutlineColor(sf::Color(50, 50, 50));
        m_window.draw(slot);

        auto it = m_textures.find(choices[i]);
        if (it == m_textures.end()) {
            continue;
        }

        const sf::Texture& tex = it->second;
        sf::Vector2u size = tex.getSize();
        if (size.x == 0 || size.y == 0) {
            continue;
        }

        sf::Sprite sprite(tex);
        float scaleX = (TILE_SIZE * 0.90f) / static_cast<float>(size.x);
        float scaleY = (TILE_SIZE * 0.90f) / static_cast<float>(size.y);
        sprite.setScale(scaleX, scaleY);
        sprite.setPosition(
            x + (TILE_SIZE - size.x * scaleX) / 2.0f,
            y + (TILE_SIZE - size.y * scaleY) / 2.0f
        );

        m_window.draw(sprite);
    }
}

void GuiClient::drawSetupMenu() {
    const float boardPixels = static_cast<float>(TILE_SIZE * BOARD_SIZE);
    sf::RectangleShape backdrop(sf::Vector2f(boardPixels, boardPixels));
    backdrop.setFillColor(sf::Color(0, 0, 0, 175));
    m_window.draw(backdrop);

    const float startX = 1.5f * TILE_SIZE;
    const float slotW = 1.1f * TILE_SIZE;
    const float gap = 0.2f * TILE_SIZE;
    const float modeY = 3.0f * TILE_SIZE;

    constexpr std::array<GameMode, 4> modes = {
        GameMode::HumanVsHuman,
        GameMode::HumanWhiteVsAi,
        GameMode::HumanBlackVsAi,
        GameMode::AiVsAi
    };

    constexpr std::array<Piece, 4> modeIcons = {
        Piece::w_pawn,
        Piece::w_king,
        Piece::b_king,
        Piece::b_queen
    };

    sf::Vector2i mouse = sf::Mouse::getPosition(m_window);

    for (int i = 0; i < 4; ++i) {
        float x = startX + i * (slotW + gap);
        bool selected = (m_gameMode == modes[i]);
        bool hovered = (mouse.x >= x && mouse.x <= x + slotW && mouse.y >= modeY && mouse.y <= modeY + TILE_SIZE);

        sf::RectangleShape box(sf::Vector2f(slotW, static_cast<float>(TILE_SIZE)));
        box.setPosition(x, modeY);
        box.setFillColor(selected ? sf::Color(246, 246, 105) : (hovered ? sf::Color(225, 200, 165) : sf::Color(181, 136, 99)));
        box.setOutlineThickness(selected ? 4.0f : 2.0f);
        box.setOutlineColor(selected ? sf::Color(40, 160, 60) : sf::Color(40, 40, 40));
        m_window.draw(box);

        auto it = m_textures.find(modeIcons[i]);
        if (it != m_textures.end()) {
            const sf::Texture& tex = it->second;
            sf::Vector2u size = tex.getSize();
            if (size.x > 0 && size.y > 0) {
                sf::Sprite sprite(tex);
                float scale = (TILE_SIZE * 0.75f) / static_cast<float>(std::max(size.x, size.y));
                sprite.setScale(scale, scale);
                sprite.setPosition(
                    x + (slotW - size.x * scale) / 2.0f,
                    modeY + (TILE_SIZE - size.y * scale) / 2.0f
                );
                m_window.draw(sprite);
            }
        }
    }

    const float playX = 2.5f * TILE_SIZE;
    const float playY = 4.8f * TILE_SIZE;
    const float playW = 3.0f * TILE_SIZE;
    const float playH = 0.8f * TILE_SIZE;
    bool playHovered = (mouse.x >= playX && mouse.x <= playX + playW && mouse.y >= playY && mouse.y <= playY + playH);

    sf::RectangleShape playBtn(sf::Vector2f(playW, playH));
    playBtn.setPosition(playX, playY);
    playBtn.setFillColor(playHovered ? sf::Color(60, 190, 85) : sf::Color(45, 155, 70));
    playBtn.setOutlineThickness(3.0f);
    playBtn.setOutlineColor(sf::Color(240, 240, 240));
    m_window.draw(playBtn);

    sf::CircleShape playIcon(22.0f, 3);
    playIcon.setOrigin(22.0f, 22.0f);
    playIcon.setRotation(90.0f);
    playIcon.setFillColor(sf::Color(245, 245, 245));
    playIcon.setPosition(playX + playW / 2.0f, playY + playH / 2.0f);
    m_window.draw(playIcon);
}

Square GuiClient::screenToSquare(int x, int y) const {
    if (x < 0 || x >= TILE_SIZE * BOARD_SIZE || y < 0 || y >= TILE_SIZE * BOARD_SIZE) {
        return Square::no_sqr;
    }

    int file = x / TILE_SIZE;
    int rank = 7 - (y / TILE_SIZE);
    return static_cast<Square>(rank * 8 + file);
}

sf::Vector2f GuiClient::squareToScreen(Square sq) const {
    int index = static_cast<int>(sq);
    int file = index % 8;
    int rank = index / 8;

    return sf::Vector2f(
        static_cast<float>(file * TILE_SIZE),
        static_cast<float>((7 - rank) * TILE_SIZE)
    );
}