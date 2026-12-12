#include "GuiClient.hpp"
#include <array>
#include <iostream>
#include <string>

GuiClient::GuiClient(bool headless)
{
    if (!headless) {
        m_window.create(sf::VideoMode(TILE_SIZE * BOARD_SIZE, TILE_SIZE * BOARD_SIZE), "Chess Engine", sf::Style::Titlebar | sf::Style::Close);
        m_window.setFramerateLimit(60);

        if (!loadTextures()) {
            std::cerr << "Erreur lors du chargement des textures dans assets/pieces/\n";
        }
    }

    updateGameState();
}

void GuiClient::run() {
    while (m_window.isOpen()) {
        handleEvents();
        render();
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
            m_window.close();
            continue;
        }

        if (event.type == sf::Event::MouseButtonPressed) {
            if (event.mouseButton.button == sf::Mouse::Left) {
                if (m_pendingPromotion) {
                    handlePromotionClick(event.mouseButton.x, event.mouseButton.y);
                } else {
                    handleMouseClick(event.mouseButton.x, event.mouseButton.y);
                }
            } else if (event.mouseButton.button == sf::Mouse::Right) {
                if (m_pendingPromotion) {
                    m_pendingPromotion.reset();
                } else {
                    m_board.unmakeMove();
                    m_selectedSquare.reset();
                    updateGameState();
                }
            }
        } else if (event.type == sf::Event::KeyPressed) {
            if (event.key.code == sf::Keyboard::Escape && m_pendingPromotion) {
                m_pendingPromotion.reset();
            } else if (event.key.code == sf::Keyboard::Z && !m_pendingPromotion) {
                m_board.unmakeMove();
                m_selectedSquare.reset();
                updateGameState();
            } else if (event.key.code == sf::Keyboard::R) {
                m_board = Board{};
                m_selectedSquare.reset();
                m_pendingPromotion.reset();
                updateGameState();
            }
        }
    }
}

void GuiClient::handleMouseClick(int mouseX, int mouseY) {
    if (m_gameOver) {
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

    if (m_legalMoves.empty()) {
        m_gameOver = true;
        if (m_board.isInCheck(turn)) {
            std::string winner = (turn == Color::white) ? "Noirs" : "Blancs";
            m_window.setTitle("Chess Engine - Echec et Mat ! Victoire des " + winner);
        } else {
            m_window.setTitle("Chess Engine - Pat (Match nul)");
        }
        return;
    }

    m_gameOver = false;
    std::string title = (turn == Color::white) ? "Chess Engine - Trait aux Blancs" : "Chess Engine - Trait aux Noirs";
    if (m_board.isInCheck(turn)) {
        title += " [ECHEC]";
    }
    m_window.setTitle(title);
}

void GuiClient::render() {
    m_window.clear();
    drawBoard();
    drawMoveHints();
    drawPieces();

    if (m_pendingPromotion) {
        drawPromotionMenu();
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
    if (!m_selectedSquare || m_pendingPromotion) {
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
