#include <cstdio>
#include "../Game.h"

static long perft(const Position& p, int depth) {
    if (!depth) return 1;
    long n = 0;
    for (const Move& m : p.LegalMoves()) { Position q = p; q.Apply(m); n += perft(q, depth - 1); }
    return n;
}

int main() {
    int failed = 0;
    auto check = [&](const char* what, bool ok) { std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what); failed += !ok; };
    auto count = [&](const char* what, const char* fen, int d, long want) { check(what, perft(Position::FromFen(fen), d) == want); };
    count("start position", "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq -", 4, 197281);
    count("castling and pins", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq -", 3, 97862);
    count("en passant", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - -", 4, 43238);
    count("promotion", "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq -", 3, 9467);

    auto sq = [](const char* s) { return (s[1] - '1') * 8 + s[0] - 'a'; };
    auto play = [&](Game& g, std::initializer_list<const char*> ms) {
        for (const char* m : ms) if (!g.Play({sq(m), sq(m + 2)})) return false;
        return true;
    };
    Game mate;
    check("fool's mate", play(mate, {"f2f3", "e7e5", "g2g4", "d8h4"}) && mate.result == "0-1" && mate.history.back() == "Qh4#");
    Game rep;
    play(rep, {"g1f3","g8f6","f3g1","f6g8","g1f3","g8f6","f3g1","f6g8"});
    check("threefold repetition", rep.reason == "Threefold repetition");
    Game bad;
    check("illegal move rejected", !bad.Play({sq("a1"), sq("a2")}) && bad.history.empty());
    return failed;
}
