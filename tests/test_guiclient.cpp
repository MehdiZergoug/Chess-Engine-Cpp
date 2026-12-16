#include <gtest/gtest.h>
#include "GuiClient.hpp"

class GuiClientTest : public ::testing::Test {
protected:
    GuiClient gui{ true };

    Square toSquare(int x, int y) const { return gui.screenToSquare(x, y); }
    sf::Vector2f toScreen(Square sq) const { return gui.squareToScreen(sq); }
    void clickBoard(int x, int y) { gui.handleMouseClick(x, y); }
    void clickPromotion(int x, int y) { gui.handlePromotionClick(x, y); }

    Board& board() { return gui.m_board; }
    std::optional<Square>& selected() { return gui.m_selectedSquare; }
    std::optional<std::pair<Square, Square>>& pendingPromo() { return gui.m_pendingPromotion; }
    bool isGameOver() const { return gui.m_gameOver; }
};

TEST_F(GuiClientTest, ScreenToSquareAndBackConversions) {
    EXPECT_EQ(toSquare(50, 750), Square::a1);
    EXPECT_EQ(toScreen(Square::a1), sf::Vector2f(0.0f, 700.0f));

    EXPECT_EQ(toSquare(750, 50), Square::h8);
    EXPECT_EQ(toScreen(Square::h8), sf::Vector2f(700.0f, 0.0f));

    EXPECT_EQ(toSquare(450, 450), Square::e4);

    EXPECT_EQ(toSquare(-10, 50), Square::no_sqr);
    EXPECT_EQ(toSquare(800, 50), Square::no_sqr);
}

TEST_F(GuiClientTest, PieceSelectionRespectsSideToMove) {
    clickBoard(450, 650);
    ASSERT_TRUE(selected().has_value());
    EXPECT_EQ(*selected(), Square::e2);

    clickBoard(450, 150);
    EXPECT_FALSE(selected().has_value());
}

TEST_F(GuiClientTest, MouseClickExecutesLegalMoveAndSwitchesTurn) {
    clickBoard(450, 650);
    clickBoard(450, 450);

    EXPECT_FALSE(selected().has_value());
    EXPECT_EQ(board().pieceAt(Square::e2), Piece::empty_sqr);
    EXPECT_EQ(board().pieceAt(Square::e4), Piece::w_pawn);
    EXPECT_EQ(board().getSideToMove(), Color::black);
}

TEST_F(GuiClientTest, UnderpromotionFlowPlacesChosenKnight) {
    clickBoard(750, 650); clickBoard(750, 450);
    clickBoard(650, 150); clickBoard(650, 350);
    clickBoard(750, 450); clickBoard(650, 350);
    clickBoard(550, 50);  clickBoard(750, 250);
    clickBoard(650, 350); clickBoard(650, 250);
    clickBoard(450, 150); clickBoard(450, 250);
    clickBoard(650, 250); clickBoard(750, 150);
    clickBoard(350, 150); clickBoard(350, 250);

    clickBoard(750, 150);
    clickBoard(650, 50);

    ASSERT_TRUE(pendingPromo().has_value());
    EXPECT_EQ(pendingPromo()->first, Square::h7);
    EXPECT_EQ(pendingPromo()->second, Square::g8);

    clickPromotion(550, 400);

    EXPECT_FALSE(pendingPromo().has_value());
    EXPECT_EQ(board().pieceAt(Square::g8), Piece::w_knight);
    EXPECT_EQ(board().getSideToMove(), Color::black);
}

TEST_F(GuiClientTest, DetectsCheckmateState) {
    clickBoard(550, 650); clickBoard(550, 550);
    clickBoard(450, 150); clickBoard(450, 350);
    clickBoard(650, 650); clickBoard(650, 450);
    clickBoard(350, 50);  clickBoard(750, 450);

    EXPECT_TRUE(isGameOver());
}