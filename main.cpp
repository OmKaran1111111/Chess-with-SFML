#include <SFML/Graphics.hpp>
#include <algorithm>
#include <cmath>
#include <iostream>
#include "Game.h"

namespace {
const float Sq = 88, Margin = 12, BoardPx = Sq * 8, Width = 1040, Height = BoardPx + Margin * 2;
const float PanelX = Margin * 2 + BoardPx, PanelW = Width - PanelX - Margin;
const sf::Color Background(28, 28, 30), Surface(44, 44, 46), Raised(58, 58, 60), Ink(242, 242, 247),
    Muted(174, 174, 178), Blue(10, 132, 255), Red(255, 69, 58), LightSq(222, 227, 232), DarkSq(112, 135, 159),
    LastMove(255, 214, 10, 105), Selected(10, 132, 255, 130), Premove(255, 69, 58, 150);

struct Button { sf::FloatRect box; std::string label; };

class App {
public:
    App(std::string white, std::string black) : names{std::move(black), std::move(white)} {
        if (!regular.openFromFile("fonts/Inter-Regular.ttf") || !bold.openFromFile("fonts/Inter-SemiBold.ttf"))
            throw std::runtime_error("Missing fonts/ folder");
        const char* kinds[] = {"pawn", "knight", "bishop", "rook", "queen", "king"};
        for (int c = 0; c < 2; ++c)
            for (int t = 0; t < 6; ++t) {
                if (!art[c][t].loadFromFile(std::string("data/") + (c == White ? "w_" : "b_") + kinds[t] + ".png"))
                    throw std::runtime_error("Missing data/ folder");
                art[c][t].setSmooth(true);
            }
    }

    void Run() {
        sf::ContextSettings settings;
        settings.antiAliasingLevel = 4;
        window.create(sf::VideoMode({unsigned(Width), unsigned(Height)}), "Chess", sf::Style::Default,
                      sf::State::Windowed, settings);
        window.setFramerateLimit(60);
        Resize(window.getSize());
        while (window.isOpen()) {
            while (auto e = window.pollEvent()) Handle(*e);
            RunPremove();
            Draw();
        }
    }

private:
    sf::RenderWindow window;
    sf::Font regular, bold;
    sf::Texture art[2][6];
    std::string names[2];  // indexed by PlayerColour
    Game game;
    int selected = -1, dragging = -1, promoFrom = -1, promoTo = -1, scroll = 0;
    bool wasSelected = false, flipped = false, autoFlip = true, confirmResign = false;
    std::optional<Move> premove;  // belongs to the player who is waiting
    int lastFrom = -1, lastTo = -1;
    sf::Vector2f mouse, pressedAt;
    sf::Clock moved;
    bool animate = false;

    const Button flipButton{{{PanelX, 552}, {PanelW / 2 - 4, 40}}, "Flip board"};
    const Button autoButton{{{PanelX + PanelW / 2 + 4, 552}, {PanelW / 2 - 4, 40}}, "Auto-flip"};
    const Button resignButton{{{PanelX, 600}, {PanelW / 2 - 4, 40}}, "Resign"};
    const Button newButton{{{PanelX + PanelW / 2 + 4, 600}, {PanelW / 2 - 4, 40}}, "New game"};
    const Button rematchButton{{{Margin + BoardPx / 2 - 90, Margin + BoardPx / 2 + 30}, {180, 44}}, "Play again"};

    // Letterbox so the board stays square at any window size.
    void Resize(sf::Vector2u size) {
        sf::View view(sf::FloatRect({0, 0}, {Width, Height}));
        float scale = std::min(size.x / Width, size.y / Height);
        sf::Vector2f used(Width * scale / size.x, Height * scale / size.y);
        view.setViewport({{(1 - used.x) / 2, (1 - used.y) / 2}, used});
        window.setView(view);
    }

    sf::Vector2f Corner(int square) const {
        int f = square % 8, r = square / 8;
        return {Margin + (flipped ? 7 - f : f) * Sq, Margin + (flipped ? r : 7 - r) * Sq};
    }
    int SquareAt(sf::Vector2f p) const {
        if (p.x < Margin || p.y < Margin || p.x >= Margin + BoardPx || p.y >= Margin + BoardPx) return -1;
        int x = int((p.x - Margin) / Sq), y = int((p.y - Margin) / Sq);
        return (flipped ? y : 7 - y) * 8 + (flipped ? 7 - x : x);
    }

    void Reset() {
        game = Game();
        selected = dragging = promoFrom = lastFrom = lastTo = -1;
        premove.reset();
        flipped = confirmResign = animate = false;
        scroll = 0;
    }

    void Commit(const Move& m) {
        // A manual move replaces the mover's own queued premove.
        if (premove && game.position.board[premove->from] &&
            game.position.board[premove->from]->colour == game.position.turn) premove.reset();
        if (!game.Play(m)) return;
        // Drop a premove whose piece has just been captured.
        if (premove && (!game.position.board[premove->from] ||
                        game.position.board[premove->from]->colour != game.position.turn)) premove.reset();
        lastFrom = m.from;
        lastTo = m.to;
        selected = -1;
        scroll = 0;
        confirmResign = false;
        animate = true;
        moved.restart();
        if (autoFlip && !game.Over()) flipped = game.position.turn == Black;
        if (game.Over()) premove.reset();
    }

    // Plays the queued premove once the opponent's move has been seen; drops it if illegal.
    void RunPremove() {
        if (!premove || moved.getElapsedTime().asSeconds() < 0.35f) return;
        const auto& piece = game.position.board[premove->from];
        if (!piece || piece->colour != game.position.turn) return;
        Move m = *premove;
        premove.reset();
        dragging = -1;
        Commit(m);
    }

    bool CanReach(int from, int to) const {
        const auto& p = game.position.board[from];
        auto list = p->colour == game.position.turn ? game.Targets(from) : game.position.PremoveTargets(from);
        return std::find(list.begin(), list.end(), to) != list.end();
    }

    void Attempt(int from, int to) {
        const auto& p = *game.position.board[from];
        selected = -1;
        if (p.colour != game.position.turn) { premove = Move{from, to, Queen}; return; }
        if (p.type == Pawn && (to / 8 == 0 || to / 8 == 7)) { promoFrom = from; promoTo = to; return; }
        Commit({from, to});
    }

    sf::FloatRect PromoBox(int i) const {
        sf::Vector2f c = Corner(promoTo);
        float step = c.y < Height / 2 ? Sq : -Sq;
        return {{c.x, c.y + i * step}, {Sq, Sq}};
    }

    void Press(sf::Vector2f p) {
        if (promoFrom >= 0) {
            const PieceType choices[] = {Queen, Knight, Rook, Bishop};
            for (int i = 0; i < 4; ++i)
                if (PromoBox(i).contains(p)) Commit({promoFrom, promoTo, choices[i]});
            promoFrom = -1;
            return;
        }
        if (newButton.box.contains(p) || (game.Over() && rematchButton.box.contains(p))) return Reset();
        if (flipButton.box.contains(p)) { flipped = !flipped; return; }
        if (autoButton.box.contains(p)) { autoFlip = !autoFlip; return; }
        if (resignButton.box.contains(p) && !game.Over()) {
            if (confirmResign) { game.Resign(); premove.reset(); selected = -1; }
            confirmResign = !confirmResign;
            return;
        }
        confirmResign = false;

        int s = SquareAt(p);
        if (s < 0 || game.Over()) return;
        const auto& piece = game.position.board[s];
        bool ownSwitch = piece && selected >= 0 && game.position.board[selected] &&
                         piece->colour == game.position.board[selected]->colour && s != selected;
        if (selected >= 0 && game.position.board[selected] && !ownSwitch && s != selected && CanReach(selected, s))
            return Attempt(selected, s);
        if (!piece) {  // clicking an empty square clears, but the mover's misclick keeps the premove
            bool movers = selected >= 0 && game.position.board[selected] &&
                          game.position.board[selected]->colour == game.position.turn;
            if (!movers) premove.reset();
            selected = -1;
            return;
        }
        if (piece->colour != game.position.turn) premove.reset();
        wasSelected = selected == s;
        selected = dragging = s;
        pressedAt = p;
    }

    void Release(sf::Vector2f p) {
        if (dragging < 0) return;
        int from = dragging, to = SquareAt(p);
        dragging = -1;
        if (!game.position.board[from]) return;
        if (to == from) {  // a second click on the same piece deselects it
            if (wasSelected && std::hypot(p.x - pressedAt.x, p.y - pressedAt.y) < 8) selected = -1;
        } else if (to >= 0 && CanReach(from, to)) {
            Attempt(from, to);
            animate = false;  // the piece is already where the pointer left it
        }
    }

    void Cancel() { selected = dragging = promoFrom = -1; premove.reset(); confirmResign = false; }

    void Handle(const sf::Event& e) {
        if (e.is<sf::Event::Closed>()) window.close();
        else if (auto* r = e.getIf<sf::Event::Resized>()) Resize(r->size);
        else if (auto* m = e.getIf<sf::Event::MouseMoved>()) mouse = window.mapPixelToCoords(m->position);
        else if (auto* b = e.getIf<sf::Event::MouseButtonPressed>()) {
            mouse = window.mapPixelToCoords(b->position);
            if (b->button == sf::Mouse::Button::Left) Press(mouse);
            else if (b->button == sf::Mouse::Button::Right) Cancel();
        } else if (auto* u = e.getIf<sf::Event::MouseButtonReleased>()) {
            if (u->button == sf::Mouse::Button::Left) Release(window.mapPixelToCoords(u->position));
        } else if (auto* w = e.getIf<sf::Event::MouseWheelScrolled>()) {
            scroll = std::max(0, scroll + (w->delta > 0 ? 1 : -1));
        } else if (auto* k = e.getIf<sf::Event::KeyPressed>()) {
            if (k->code == sf::Keyboard::Key::Escape) Cancel();
            if (k->code == sf::Keyboard::Key::F) flipped = !flipped;
            if (k->code == sf::Keyboard::Key::N && k->control) Reset();
        }
    }

    void Rect(sf::FloatRect b, sf::Color c, float radius = 0) {
        sf::ConvexShape shape(32);
        for (int i = 0; i < 32; ++i) {
            int corner = i / 8;
            float a = (corner * 90 + (i % 8) * 90.f / 7) * 3.14159265f / 180;
            float cx = (corner == 0 || corner == 3) ? b.position.x + b.size.x - radius : b.position.x + radius;
            float cy = corner < 2 ? b.position.y + b.size.y - radius : b.position.y + radius;
            shape.setPoint(i, {cx + radius * std::cos(a), cy + radius * std::sin(a)});
        }
        shape.setFillColor(c);
        window.draw(shape);
    }
    // align: 0 = left, 0.5 = centre, 1 = right
    void Text(const std::string& s, sf::Vector2f at, unsigned size, sf::Color c, bool strong = false, float align = 0) {
        sf::Text t(strong ? bold : regular, sf::String::fromUtf8(s.begin(), s.end()), size);
        t.setFillColor(c);
        auto b = t.getLocalBounds();
        t.setPosition({std::round(at.x - (b.position.x + b.size.x) * align), std::round(at.y)});
        window.draw(t);
    }
    void Draw(const Button& b, sf::Color fill, sf::Color ink) {
        bool hover = b.box.contains(mouse);
        bool down = hover && sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);
        if (hover) fill = sf::Color(std::min(fill.r + 14, 255), std::min(fill.g + 14, 255), std::min(fill.b + 14, 255));
        sf::FloatRect r = b.box;
        if (down) r = {r.position + sf::Vector2f(2, 1), r.size - sf::Vector2f(4, 2)};
        Rect(r, fill, 10);
        Text(b.label, {r.position.x + r.size.x / 2, r.position.y + r.size.y / 2 - 10}, 15, ink, true, 0.5f);
    }
    void DrawPiece(Piece p, sf::Vector2f corner, float size = Sq) {
        sf::Sprite s(art[p.colour][p.type]);
        float scale = size * 0.92f / std::max(art[p.colour][p.type].getSize().x, art[p.colour][p.type].getSize().y);
        s.setScale({scale, scale});
        s.setPosition(corner + sf::Vector2f(size * 0.04f, size * 0.04f));
        window.draw(s);
    }

    void DrawBoard() {
        const Position& pos = game.position;
        float t = std::min(1.f, moved.getElapsedTime().asSeconds() / 0.18f);
        float ease = 1 - std::pow(1 - t, 3.f);
        for (int s = 0; s < 64; ++s) {
            sf::FloatRect cell{Corner(s), {Sq, Sq}};
            bool light = (s % 8 + s / 8) % 2;
            Rect(cell, light ? LightSq : DarkSq);
            if (s == lastFrom || s == lastTo) Rect(cell, LastMove);
            if (s == selected) Rect(cell, Selected);
            if (premove && (s == premove->from || s == premove->to)) Rect(cell, Premove);
            if (pos.board[s] && pos.board[s]->type == King && pos.InCheck(pos.board[s]->colour))
                Rect({cell.position + sf::Vector2f(3, 3), {Sq - 6, Sq - 6}}, Red, Sq / 2 - 3);
            // Coordinates along the near edges.
            sf::Color ink = light ? DarkSq : LightSq;
            if (s % 8 == (flipped ? 7 : 0)) Text(std::string(1, char('1' + s / 8)), cell.position + sf::Vector2f(4, 3), 13, ink, true);
            if (s / 8 == (flipped ? 7 : 0))
                Text(std::string(1, char('a' + s % 8)), cell.position + sf::Vector2f(Sq - 4, Sq - 18), 13, ink, true, 1);
        }
        for (int s = 0; s < 64; ++s) {
            if (!pos.board[s] || s == dragging) continue;
            sf::Vector2f at = Corner(s);
            if (animate && t < 1) {
                int from = s == lastTo ? lastFrom : -1;
                // The rook slides too when castling.
                if (pos.board[lastTo] && pos.board[lastTo]->type == King && std::abs(lastTo - lastFrom) == 2 &&
                    s == (lastFrom + lastTo) / 2)
                    from = lastTo > lastFrom ? lastFrom + 3 : lastFrom - 4;
                if (from >= 0) at = Corner(from) + (at - Corner(from)) * ease;
            }
            DrawPiece(*pos.board[s], at);
        }
        if (selected >= 0 && pos.board[selected]) {
            bool waiting = pos.board[selected]->colour != pos.turn;
            auto targets = waiting ? pos.PremoveTargets(selected) : game.Targets(selected);
            for (int s : targets) {
                bool occupied = pos.board[s].has_value();
                float radius = occupied ? Sq / 2 - 4 : 13;
                sf::CircleShape dot(radius);
                dot.setOrigin({radius, radius});
                dot.setPosition(Corner(s) + sf::Vector2f(Sq / 2, Sq / 2));
                sf::Color c = waiting ? sf::Color(200, 40, 30, 150) : sf::Color(0, 0, 0, 65);
                dot.setFillColor(occupied ? sf::Color::Transparent : c);
                if (occupied) { dot.setOutlineThickness(4); dot.setOutlineColor(c); }
                window.draw(dot);
            }
        }
        if (dragging >= 0 && pos.board[dragging]) DrawPiece(*pos.board[dragging], mouse - sf::Vector2f(Sq * 0.55f, Sq * 0.55f), Sq * 1.1f);
    }

    void DrawPlayer(PlayerColour c, float y) {
        bool active = !game.Over() && game.position.turn == c;
        Rect({{PanelX, y}, {PanelW, 64}}, active ? Raised : Surface, 12);
        DrawPiece({King, c}, {PanelX + 8, y + 10}, 44);
        std::string shown = names[c].substr(0, 18);
        while (!shown.empty() && shown.size() < names[c].size() && (names[c][shown.size()] & 0xC0) == 0x80) shown.pop_back();
        Text(shown, {PanelX + 60, y + 11}, 17, Ink, true);
        bool queued = premove && game.position.board[premove->from] && game.position.board[premove->from]->colour == c;
        Text(queued ? "Premove set" : active ? "To move" : "Waiting", {PanelX + 60, y + 36}, 13,
             queued ? Red : active ? sf::Color(100, 180, 255) : Muted);
    }

    void Draw() {
        window.clear(Background);
        DrawBoard();
        DrawPlayer(flipped ? White : Black, Margin);
        DrawPlayer(flipped ? Black : White, Height - Margin - 64);

        Rect({{PanelX, 88}, {PanelW, 452}}, Surface, 12);
        if (game.history.empty()) {
            Text("No moves yet.", {PanelX + 16, 104}, 15, Ink);
            Text("Drag a piece, or click it and\nthen click where it should go.\n\nTo premove, pick up a piece\n"
                 "while it's the other side's turn.\nRight-click or Esc cancels.", {PanelX + 16, 132}, 13, Muted);
        }
        const int visible = 14;
        int rows = int(game.history.size() + 1) / 2;
        scroll = std::min(scroll, std::max(0, rows - visible));
        int first = std::max(0, rows - visible - scroll);
        for (int i = first; i < std::min(rows, first + visible); ++i) {
            float y = 100 + (i - first) * 29.f;
            Text(std::to_string(i + 1) + ".", {PanelX + 44, y}, 15, Muted, false, 1);
            Text(game.history[i * 2], {PanelX + 60, y}, 15, Ink);
            if (size_t(i * 2 + 1) < game.history.size()) Text(game.history[i * 2 + 1], {PanelX + 160, y}, 15, Ink);
        }

        Draw(flipButton, Surface, Ink);
        Draw(autoButton, autoFlip ? Blue : Surface, Ink);
        Draw({resignButton.box, confirmResign ? "Confirm resign" : "Resign"}, confirmResign ? Red : Surface, game.Over() ? Muted : Ink);
        Draw(newButton, Surface, Ink);

        if (promoFrom >= 0) {
            Rect({{Margin, Margin}, {BoardPx, BoardPx}}, sf::Color(0, 0, 0, 120));
            const PieceType choices[] = {Queen, Knight, Rook, Bishop};
            for (int i = 0; i < 4; ++i) {
                Rect(PromoBox(i), PromoBox(i).contains(mouse) ? Blue : LightSq, 12);
                DrawPiece({choices[i], game.position.turn}, PromoBox(i).position);
            }
        }
        if (game.Over() && moved.getElapsedTime().asSeconds() > 0.3f) {
            float cx = Margin + BoardPx / 2, cy = Margin + BoardPx / 2;
            Rect({{cx - 170, cy - 110}, {340, 210}}, sf::Color(36, 36, 38, 242), 20);
            std::string title = game.result == "Draw" ? "Draw" : game.result == "1-0" ? "White wins" : "Black wins";
            Text(title, {cx, cy - 84}, 32, Ink, true, 0.5f);
            Text(game.reason, {cx, cy - 34}, 16, Muted, false, 0.5f);
            Draw(rematchButton, Blue, Ink);
        }
        window.display();
    }
};
}  // namespace

int main() {
    std::string white, black;
    std::cout << "Name of the player with White (Enter for \"White\"): ";
    std::getline(std::cin, white);
    std::cout << "Name of the player with Black (Enter for \"Black\"): ";
    std::getline(std::cin, black);
    try {
        App(white.empty() ? "White" : white, black.empty() ? "Black" : black).Run();
    } catch (const std::exception& ex) {
        std::cerr << "Could not start the game: " << ex.what() << '\n';
        return 1;
    }
}
