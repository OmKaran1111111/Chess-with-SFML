#include "Game.h"
#include <cctype>
#include <cstdlib>
#include <sstream>

namespace {
PlayerColour other(PlayerColour c) { return c == White ? Black : White; }
bool inside(int f, int r) { return f >= 0 && f < 8 && r >= 0 && r < 8; }
const int knightSteps[8][2] = {{1,2},{2,1},{2,-1},{1,-2},{-1,-2},{-2,-1},{-2,1},{-1,2}};
const int lines[8][2] = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}};  // 4 straight, 4 diagonal
std::string name(int s) { return {char('a' + s % 8), char('1' + s / 8)}; }
}

Position Position::FromFen(const std::string& fen) {
    Position p;
    std::istringstream in(fen);
    std::string placement, turn, rights, ep;
    in >> placement >> turn >> rights >> ep;
    int f = 0, r = 7;
    for (char c : placement) {
        if (c == '/') { f = 0; --r; }
        else if (std::isdigit(static_cast<unsigned char>(c))) f += c - '0';
        else {
            auto type = static_cast<PieceType>(std::string("pnbrqk").find(static_cast<char>(std::tolower(c))));
            p.board[r * 8 + f++] = Piece{type, std::isupper(static_cast<unsigned char>(c)) ? White : Black};
        }
    }
    p.turn = turn == "b" ? Black : White;
    p.castling = 0;
    for (char c : rights) {
        auto i = std::string("KQkq").find(c);
        if (i != std::string::npos) p.castling |= 1 << i;
    }
    p.enPassant = (ep.size() == 2) ? (ep[1] - '1') * 8 + (ep[0] - 'a') : -1;
    return p;
}

void Position::Apply(const Move& m) {
    Piece piece = *board[m.from];
    bool capture = board[m.to].has_value();
    if (piece.type == Pawn && m.to == enPassant) {
        board[m.from / 8 * 8 + m.to % 8].reset();
        capture = true;
    }
    board[m.to] = piece;
    board[m.from].reset();
    if (piece.type == King && std::abs(m.to - m.from) == 2) {
        int rook = m.to > m.from ? m.from + 3 : m.from - 4;
        board[(m.from + m.to) / 2] = board[rook];
        board[rook].reset();
    }
    if (piece.type == Pawn && (m.to / 8 == 0 || m.to / 8 == 7)) board[m.to]->type = m.promotion;

    // Moving from, or onto, a king or rook home square ends those castling rights.
    for (int s : {m.from, m.to}) {
        if (s == 4) castling &= ~3;
        if (s == 60) castling &= ~12;
        if (s == 7) castling &= ~1;
        if (s == 0) castling &= ~2;
        if (s == 63) castling &= ~4;
        if (s == 56) castling &= ~8;
    }
    enPassant = (piece.type == Pawn && std::abs(m.to - m.from) == 16) ? (m.from + m.to) / 2 : -1;
    halfmoves = (piece.type == Pawn || capture) ? 0 : halfmoves + 1;
    turn = other(turn);
}

bool Position::IsAttacked(int square, PlayerColour by) const {
    int f = square % 8, r = square / 8;
    auto is = [&](int x, int y, PieceType t) {
        if (!inside(x, y)) return false;
        const auto& p = board[y * 8 + x];
        return p && p->colour == by && p->type == t;
    };
    int back = by == White ? -1 : 1;
    if (is(f - 1, r + back, Pawn) || is(f + 1, r + back, Pawn)) return true;
    for (auto& s : knightSteps) if (is(f + s[0], r + s[1], Knight)) return true;
    for (int d = 0; d < 8; ++d) {
        int x = f + lines[d][0], y = r + lines[d][1];
        if (is(x, y, King)) return true;
        while (inside(x, y) && !board[y * 8 + x]) { x += lines[d][0]; y += lines[d][1]; }
        if (is(x, y, Queen) || is(x, y, d < 4 ? Rook : Bishop)) return true;
    }
    return false;
}

int Position::KingSquare(PlayerColour colour) const {
    for (int s = 0; s < 64; ++s)
        if (board[s] && board[s]->type == King && board[s]->colour == colour) return s;
    return -1;
}

bool Position::InCheck(PlayerColour c) const { return IsAttacked(KingSquare(c), other(c)); }

std::vector<Move> Position::LegalMoves() const {
    std::vector<Move> moves;
    auto add = [&](int from, int to) {
        bool promotes = board[from]->type == Pawn && (to / 8 == 0 || to / 8 == 7);
        Position next = *this;
        next.Apply({from, to});
        if (next.InCheck(turn)) return;
        if (promotes) for (PieceType t : {Queen, Rook, Bishop, Knight}) moves.push_back({from, to, t});
        else moves.push_back({from, to});
    };
    auto freeOrEnemy = [&](int s) { return !board[s] || board[s]->colour != turn; };

    for (int from = 0; from < 64; ++from) {
        if (!board[from] || board[from]->colour != turn) continue;
        PieceType type = board[from]->type;
        int f = from % 8, r = from / 8;
        if (type == Pawn) {
            int dir = turn == White ? 1 : -1, y = r + dir;
            if (y < 0 || y > 7) continue;
            if (!board[y * 8 + f]) {
                add(from, y * 8 + f);
                if (r == (turn == White ? 1 : 6) && !board[from + 16 * dir]) add(from, from + 16 * dir);
            }
            for (int x : {f - 1, f + 1}) {
                if (x < 0 || x > 7) continue;
                int to = y * 8 + x;
                if ((board[to] && board[to]->colour != turn) || to == enPassant) add(from, to);
            }
        } else if (type == Knight || type == King) {
            const auto& steps = type == Knight ? knightSteps : lines;
            for (auto& s : steps) {
                int x = f + s[0], y = r + s[1];
                if (inside(x, y) && freeOrEnemy(y * 8 + x)) add(from, y * 8 + x);
            }
        } else {
            for (int d = (type == Bishop ? 4 : 0); d < (type == Rook ? 4 : 8); ++d)
                for (int x = f + lines[d][0], y = r + lines[d][1]; inside(x, y); x += lines[d][0], y += lines[d][1]) {
                    if (freeOrEnemy(y * 8 + x)) add(from, y * 8 + x);
                    if (board[y * 8 + x]) break;
                }
        }
        if (type == King && from == (turn == White ? 4 : 60) && !InCheck(turn)) {
            int bit = turn == White ? 1 : 4;
            auto rook = [&](int s) { return board[s] && board[s]->type == Rook && board[s]->colour == turn; };
            if ((castling & bit) && rook(from + 3) && !board[from + 1] && !board[from + 2] &&
                !IsAttacked(from + 1, other(turn))) add(from, from + 2);
            if ((castling & (bit << 1)) && rook(from - 4) && !board[from - 1] && !board[from - 2] &&
                !board[from - 3] && !IsAttacked(from - 1, other(turn))) add(from, from - 2);
        }
    }
    return moves;
}

std::vector<int> Position::PremoveTargets(int from) const {
    std::vector<int> out;
    if (!board[from]) return out;
    Piece p = *board[from];
    int f = from % 8, r = from / 8, dir = p.colour == White ? 1 : -1;
    for (int to = 0; to < 64; ++to) {
        if (to == from) continue;
        int dx = std::abs(to % 8 - f), dy = to / 8 - r, ay = std::abs(dy);
        bool diagonal = dx == ay, straight = dx == 0 || dy == 0, ok = false;
        switch (p.type) {
            case Pawn:   ok = (dy == dir && dx <= 1) || (dx == 0 && dy == 2 * dir && r == (p.colour == White ? 1 : 6)); break;
            case Knight: ok = dx * ay == 2; break;
            case Bishop: ok = diagonal; break;
            case Rook:   ok = straight; break;
            case Queen:  ok = diagonal || straight; break;
            case King:   ok = (dx <= 1 && ay <= 1) || (from == (p.colour == White ? 4 : 60) && dy == 0 && dx == 2); break;
        }
        if (ok) out.push_back(to);
    }
    return out;
}

std::string Position::Key() const {
    std::string k;
    for (const auto& p : board) k += p ? char('A' + p->type + (p->colour == White ? 0 : 6)) : '.';
    k += char('0' + turn);
    k += char('a' + castling);
    // En passant only makes a position different if the capture is actually possible.
    for (const Move& m : LegalMoves())
        if (m.to == enPassant && board[m.from]->type == Pawn) { k += name(enPassant); break; }
    return k;
}

std::vector<int> Game::Targets(int from) const {
    std::vector<int> out;
    for (const Move& m : position.LegalMoves())
        if (m.from == from && (out.empty() || out.back() != m.to)) out.push_back(m.to);
    return out;
}

std::string Game::Notation(const Move& m) const {
    Piece p = *position.board[m.from];
    if (p.type == King && std::abs(m.to - m.from) == 2) return m.to > m.from ? "O-O" : "O-O-O";
    bool capture = position.board[m.to] || (p.type == Pawn && m.to == position.enPassant);
    std::string s;
    if (p.type != Pawn) {
        s += "PNBRQK"[p.type];
        bool twin = false, sameFile = false, sameRank = false;
        for (const Move& o : position.LegalMoves())
            if (o.to == m.to && o.from != m.from && position.board[o.from]->type == p.type) {
                twin = true;
                sameFile |= o.from % 8 == m.from % 8;
                sameRank |= o.from / 8 == m.from / 8;
            }
        if (twin && (!sameFile || sameRank)) s += name(m.from)[0];
        if (twin && sameFile) s += name(m.from)[1];
    } else if (capture) s += name(m.from)[0];
    if (capture) s += 'x';
    s += name(m.to);
    if (p.type == Pawn && (m.to / 8 == 0 || m.to / 8 == 7)) { s += '='; s += "PNBRQK"[m.promotion]; }
    return s;
}

bool Game::InsufficientMaterial() const {
    int knights = 0, bishops[2] = {0, 0};
    for (int s = 0; s < 64; ++s) {
        const auto& p = position.board[s];
        if (!p || p->type == King) continue;
        if (p->type == Knight) ++knights;
        else if (p->type == Bishop) ++bishops[(s / 8 + s % 8) % 2];
        else return false;
    }
    int total = knights + bishops[0] + bishops[1];
    // A lone minor piece, or only bishops that all share one square colour.
    return total <= 1 || (knights == 0 && (bishops[0] == 0 || bishops[1] == 0));
}

bool Game::Play(const Move& m) {
    if (Over()) return false;
    bool legal = false;
    bool promotes = position.board[m.from] && position.board[m.from]->type == Pawn && (m.to / 8 == 0 || m.to / 8 == 7);
    for (const Move& o : position.LegalMoves())
        legal |= o.from == m.from && o.to == m.to && (!promotes || o.promotion == m.promotion);
    if (!legal) return false;

    std::string text = Notation(m);
    position.Apply(m);
    bool check = position.InCheck(position.turn);
    bool stuck = position.LegalMoves().empty();
    if (check) text += stuck ? '#' : '+';
    history.push_back(text);
    int repeats = ++seen[position.Key()];

    if (stuck && check) { result = position.turn == White ? "0-1" : "1-0"; reason = "Checkmate"; }
    else {
        if (stuck) reason = "Stalemate";
        else if (InsufficientMaterial()) reason = "Insufficient material";
        else if (repeats >= 3) reason = "Threefold repetition";
        else if (position.halfmoves >= 100) reason = "Fifty-move rule";
        if (!reason.empty()) result = "Draw";
    }
    return true;
}

void Game::Resign() {
    if (Over()) return;
    result = position.turn == White ? "0-1" : "1-0";
    reason = "Resignation";
}
