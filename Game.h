#pragma once
// Chess rules only: no SFML, so it can be tested on its own.
#include <array>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include "Enums.hpp"

struct Piece { PieceType type; PlayerColour colour; };
struct Move { int from = 0, to = 0; PieceType promotion = Queen; };

// Squares are 0..63: rank * 8 + file, with a1 = 0.
struct Position {
    std::array<std::optional<Piece>, 64> board;
    PlayerColour turn = White;
    int castling = 15;    // 1 = K, 2 = Q, 4 = k, 8 = q
    int enPassant = -1;   // square behind a pawn that just moved two
    int halfmoves = 0;

    static Position FromFen(const std::string& fen);
    void Apply(const Move& m);
    bool IsAttacked(int square, PlayerColour by) const;
    bool InCheck(PlayerColour colour) const;
    int KingSquare(PlayerColour colour) const;
    std::vector<Move> LegalMoves() const;
    // Where a piece could go once the opponent has moved (ignores blockers).
    std::vector<int> PremoveTargets(int from) const;
    std::string Key() const;
};

class Game {
public:
    Position position = Position::FromFen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq -");
    std::vector<std::string> history;  // moves in algebraic notation
    std::string result;                // empty while the game is running
    std::string reason;

    Game() { seen[position.Key()] = 1; }
    bool Over() const { return !result.empty(); }
    std::vector<int> Targets(int from) const;
    bool Play(const Move& m);  // false, and nothing changes, if illegal
    void Resign();

private:
    std::map<std::string, int> seen;
    std::string Notation(const Move& m) const;
    bool InsufficientMaterial() const;
};
