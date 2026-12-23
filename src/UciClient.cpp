#include "UciClient.hpp"
#include <algorithm>
#include <cmath>
#include <vector>

namespace {
    constexpr int MATE_SCORE = 100000;
    constexpr int MATE_THRESHOLD = MATE_SCORE - 1000;
    constexpr int DEFAULT_MOVETIME_MS = 2000;
    constexpr int MIN_MOVETIME_MS = 20;
    constexpr int MAX_MOVETIME_MS = 3600000;

    Square parseSquare(char fileChar, char rankChar) {
        if (fileChar < 'a' || fileChar > 'h' || rankChar < '1' || rankChar > '8') {
            return Square::no_sqr;
        }
        return static_cast<Square>((rankChar - '1') * 8 + (fileChar - 'a'));
    }

    Piece parsePromotionPiece(char promoChar, Color side) {
        bool isWhite = (side == Color::white);
        switch (promoChar) {
            case 'q': return isWhite ? Piece::w_queen  : Piece::b_queen;
            case 'r': return isWhite ? Piece::w_rook   : Piece::b_rook;
            case 'b': return isWhite ? Piece::w_bishop : Piece::b_bishop;
            case 'n': return isWhite ? Piece::w_knight : Piece::b_knight;
            default:  return Piece::empty_sqr;
        }
    }

    char promotionToChar(Piece piece) {
        switch (piece) {
            case Piece::w_queen:
            case Piece::b_queen:  return 'q';
            case Piece::w_rook:
            case Piece::b_rook:   return 'r';
            case Piece::w_bishop:
            case Piece::b_bishop: return 'b';
            case Piece::w_knight:
            case Piece::b_knight: return 'n';
            default:              return '\0';
        }
    }
}

UciClient::UciClient(std::istream& in, std::ostream& out)
    : m_in(in), m_out(out) {
    m_engine.setLogLevel(LogLevel::Off);
    m_engine.clearHistory();
    m_engine.recordPosition(m_board);
}

void UciClient::run() {
    std::string line;
    while (std::getline(m_in, line)) {
        if (!processCommand(line)) {
            break;
        }
    }
}

bool UciClient::processCommand(const std::string& line) {
    std::istringstream iss(line);
    std::string command;

    if (!(iss >> command)) {
        return true;
    }

    if (command == "uci") {
        handleUci();
    } else if (command == "isready") {
        handleIsReady();
    } else if (command == "ucinewgame") {
        handleNewGame();
    } else if (command == "position") {
        handlePosition(iss);
    } else if (command == "go") {
        handleGo(iss);
    } else if (command == "stop") {
        m_engine.stopSearch();
    } else if (command == "quit") {
        return false;
    }

    return true;
}

std::string UciClient::formatMove(const Move& move) {
    if (move.from == Square::no_sqr || move.to == Square::no_sqr) {
        return "0000";
    }

    int fromIdx = static_cast<int>(move.from);
    int toIdx = static_cast<int>(move.to);

    std::string result;
    result.reserve(5);
    result.push_back(static_cast<char>('a' + (fromIdx % 8)));
    result.push_back(static_cast<char>('1' + (fromIdx / 8)));
    result.push_back(static_cast<char>('a' + (toIdx % 8)));
    result.push_back(static_cast<char>('1' + (toIdx / 8)));

    if (move.flag == MoveFlag::promotion) {
        char promo = promotionToChar(move.promotedPiece);
        if (promo != '\0') {
            result.push_back(promo);
        }
    }

    return result;
}

void UciClient::handleUci() {
    m_out << "id name ChessEngine 7.1\n"
          << "id author Mehdi Zergoug\n"
          << "uciok\n"
          << std::flush;
}

void UciClient::handleIsReady() {
    m_out << "readyok\n" << std::flush;
}

void UciClient::handleNewGame() {
    m_board = Board{};
    m_engine.clearTranspositionTable();
    m_engine.clearHistory();
    m_engine.recordPosition(m_board);
}

void UciClient::handlePosition(std::istringstream& iss) {
    std::string token;
    if (!(iss >> token)) {
        return;
    }

    bool hasMoves = false;

    if (token == "startpos") {
        m_board = Board{};
        if (iss >> token && token == "moves") {
            hasMoves = true;
        }
    } else if (token == "fen") {
        std::string fen;
        while (iss >> token) {
            if (token == "moves") {
                hasMoves = true;
                break;
            }
            if (!fen.empty()) {
                fen.push_back(' ');
            }
            fen += token;
        }
        if (!m_board.loadFromFEN(fen)) {
            return;
        }
    } else {
        return;
    }

    m_engine.clearHistory();
    m_engine.recordPosition(m_board);

    if (hasMoves) {
        std::string moveStr;
        while (iss >> moveStr) {
            if (!applyUciMove(moveStr)) {
                break;
            }
        }
    }
}

bool UciClient::applyUciMove(const std::string& moveStr) {
    if (moveStr.size() < 4 || moveStr.size() > 5) {
        return false;
    }

    Square from = parseSquare(moveStr[0], moveStr[1]);
    Square to   = parseSquare(moveStr[2], moveStr[3]);
    if (from == Square::no_sqr || to == Square::no_sqr) {
        return false;
    }

    Piece requestedPromo = Piece::empty_sqr;
    if (moveStr.size() == 5) {
        requestedPromo = parsePromotionPiece(moveStr[4], m_board.getSideToMove());
        if (requestedPromo == Piece::empty_sqr) {
            return false;
        }
    }

    std::vector<Move> legalMoves = m_generator.generateLegalMoves(m_board);
    for (const Move& move : legalMoves) {
        if (move.from != from || move.to != to) {
            continue;
        }

        if (move.flag == MoveFlag::promotion) {
            if (requestedPromo != Piece::empty_sqr && move.promotedPiece != requestedPromo) {
                continue;
            }
            if (requestedPromo == Piece::empty_sqr &&
                move.promotedPiece != Piece::w_queen &&
                move.promotedPiece != Piece::b_queen) {
                continue;
            }
        }

        m_board.makeMove(move);
        m_engine.recordPosition(m_board);
        return true;
    }

    return false;
}

int UciClient::computeAllocatedTimeMs(int movetime, int wtime, int btime,
                                      int winc, int binc, int movestogo) const {
    if (movetime > 0) {
        return std::clamp(movetime, MIN_MOVETIME_MS, MAX_MOVETIME_MS);
    }

    bool isWhite = (m_board.getSideToMove() == Color::white);
    int remaining = isWhite ? wtime : btime;
    int increment = isWhite ? winc : binc;

    if (remaining <= 0) {
        return DEFAULT_MOVETIME_MS;
    }

    int divisor = (movestogo > 0) ? movestogo : 30;
    int budget = (remaining / divisor) + (increment / 2);

    int safeCap = std::max(MIN_MOVETIME_MS, remaining / 4);
    return std::clamp(budget, MIN_MOVETIME_MS, std::min(safeCap, MAX_MOVETIME_MS));
}

void UciClient::handleGo(std::istringstream& iss) {
    int movetime = -1;
    int depth = 63;
    int wtime = -1;
    int btime = -1;
    int winc = 0;
    int binc = 0;
    int movestogo = 0;

    std::string token;
    while (iss >> token) {
        if (token == "movetime") {
            iss >> movetime;
        } else if (token == "depth") {
            iss >> depth;
        } else if (token == "wtime") {
            iss >> wtime;
        } else if (token == "btime") {
            iss >> btime;
        } else if (token == "winc") {
            iss >> winc;
        } else if (token == "binc") {
            iss >> binc;
        } else if (token == "movestogo") {
            iss >> movestogo;
        } else if (token == "infinite") {
            movetime = MAX_MOVETIME_MS;
        }
    }

    int timeLimitMs = (movetime < 0 && wtime < 0 && btime < 0 && depth < 63)
        ? MAX_MOVETIME_MS
        : computeAllocatedTimeMs(movetime, wtime, btime, winc, binc, movestogo);

    Move bestMove = m_engine.findBestMove(m_board, timeLimitMs, depth);
    const SearchStats& stats = m_engine.getLastSearchStats();

    if (stats.depthCompleted > 0) {
        m_out << "info depth " << stats.depthCompleted;
        if (std::abs(stats.bestScore) >= MATE_THRESHOLD) {
            int pliesToMate = std::max(1, MATE_SCORE - std::abs(stats.bestScore));
            int movesToMate = (pliesToMate + 1) / 2;
            int signedMate = (stats.bestScore > 0) ? movesToMate : -movesToMate;
            if (m_board.getSideToMove() == Color::black) {
                signedMate = -signedMate;
            }
            m_out << " score mate " << signedMate;
        } else {
            int uciScore = (m_board.getSideToMove() == Color::white)
                ? stats.bestScore
                : -stats.bestScore;
            m_out << " score cp " << uciScore;
        }
        m_out << " nodes " << stats.nodesVisited
              << " nps " << stats.nps
              << " time " << stats.elapsedMs << '\n';
    }

    m_out << "bestmove " << formatMove(bestMove) << '\n' << std::flush;
}