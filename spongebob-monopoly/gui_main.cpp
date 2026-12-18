// Spongebopoly - graphical version (raylib).
// The window only draws and reads clicks; all game rules live in Game.h.
//
// What each part of the window shows:
//   board ring ........ circular linked list (spaces), bus routes drawn as arrows (graph)
//   turn order ........ queue (the "Next:" player is the front of the queue)
//   ranking panel ..... heap (players by net worth)
//   ownership panel ... binary search tree (alphabetical)
//   route planner ..... click a space: breadth-first search from the next player's space
//   affordable count .. merge sort + binary search
//   turn log .......... singly linked list (scroll with the mouse wheel)
//   forced sales ...... each player's stack of properties (see the log)
//
// Window: it opens large and can be resized or made fullscreen (F11). Everything is drawn on a fixed
// 1180 x 760 layout that is scaled to fit the window, so it always looks the same, just bigger.
// Text uses a real font: assets/font.ttf if you put one there, otherwise Segoe UI / Arial on Windows.
//
// Build (see README for raylib setup):
//   g++ -std=c++17 gui_main.cpp -o monopoly_gui -lraylib -lopengl32 -lgdi32 -lwinmm     (Windows)
//
// Extra for screenshots/testing:
//   monopoly_gui --screenshot out.png [players] [turns] [selectedSpace] [logScroll] [windowW] [windowH]
//   (players = 0 captures the setup screen)
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <map>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include "Game.h"
#include "raylib.h"
#include "rlgl.h"
#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>   // browser build only
#endif

static const int WIN_W = 1410;   // the layout's size; the real window is scaled to fit
static const int WIN_H = 900;
static const float PI_F = 3.14159265f;

// Board ring layout
static const float BOARD_CX = 488.0f, BOARD_CY = 462.0f;
static const float RING_RX = 380.0f, RING_RY = 340.0f;
static const float TILE_W = 190.0f, TILE_H = 128.0f;

// Auto-play speed limits (seconds per turn)
static const float MIN_INTERVAL = 0.05f, MAX_INTERVAL = 2.0f;

// Colors (dark text on light panels for easy reading)
static const Color BG = { 186, 230, 238, 255 };          // background of the window (Pastel Sea Blue)
static const Color INK = { 22, 42, 56, 255 };            // main text: almost black (Deep Abyss Navy)
static const Color MUTED = { 34, 68, 64, 255 };          // secondary text: still dark (Dark Plankton Teal)
static const Color LINE = { 66, 42, 24, 255 };           // panel borders (SquarePants Brown)
static const Color BUTTON_BLUE = { 168, 218, 172, 255 }; // buttons that do something (Light Kelp Green)
static const Color BUS_COLOR = { 255, 218, 102, 255 };   // bus route arrows and BUS labels (SpongeBob Yellow)
static const Color ROUTE_TEXT = { 28, 58, 38, 255 };     // route planner text (Dark Seaweed Green)
static const Color PLAYER_COLORS[6] = { // player tokens (drawn on top of the board tiles)
    {206, 48, 48, 255}, {40, 108, 205, 255}, {32, 145, 78, 255}, 
    {232, 138, 20, 255}, {140, 70, 195, 255}, {222, 80, 150, 255}};

struct LogLine {
    std::string t;
    bool cont;   // true for the second and later lines of a wrapped entry
};

struct AppState {
    bool inSetup;
    int numPlayers;
    std::unique_ptr<Game> game;
    bool autoPlay;
    float autoTimer;
    float autoInterval;
    int selected;   // index of the clicked space, or -1
    // turn log view
    std::vector<LogLine> logLines;   // wrapped text lines for every log entry so far
    int logEntries;                  // how many log entries are already wrapped into logLines
    int logScroll;                   // how many lines we are scrolled up from the newest (0 = following)
    bool logDragging;                // dragging the scrollbar thumb
    float logWheelAcc;               // leftover fractional wheel movement (touchpads)
    AppState() : inSetup(true), numPlayers(4), autoPlay(false), autoTimer(0.0f), autoInterval(0.6f), selected(-1),
                 logEntries(0), logScroll(0), logDragging(false), logWheelAcc(0.0f) {}
};

// ---- window scaling and mouse ----------------------------------------------------------------
static float gScale = 1.0f, gOffX = 0.0f, gOffY = 0.0f;
static float gShiftY = 0.0f;   // extra downward shift of the current screen's drawing (setup screen)

static void updateScale() {
    int w = GetScreenWidth(), h = GetScreenHeight();
    gScale = std::min((float)w / (float)WIN_W, (float)h / (float)WIN_H);
    gOffX = ((float)w - (float)WIN_W * gScale) / 2.0f;
    gOffY = ((float)h - (float)WIN_H * gScale) / 2.0f;
}

// ---- small helpers -------------------------------------------------------------
static Rectangle rect(float x, float y, float w, float h) {
    Rectangle r;
    r.x = x; r.y = y; r.width = w; r.height = h;
    return r;
}
static Vector2 vec(float x, float y) {
    Vector2 v;
    v.x = x; v.y = y;
    return v;
}
static Color playerColor(int i) { return PLAYER_COLORS[i % 6]; }

// Mouse position in layout coordinates (undoes the window scaling).
static Vector2 mousePos() {
    Vector2 m = GetMousePosition();
    return vec((m.x - gOffX) / gScale, (m.y - gOffY) / gScale - gShiftY);
}

// ---- text ---------------------------------------------------------------------------
// Art: put a PNG in the assets folder named after the space, e.g. assets/chum_bucket_st.png
// (lowercase, spaces and punctuation become _). Press R in the game to reload the pictures.
static std::map<std::string, Texture2D> gArt;
static std::set<std::string> gArtTried;

static std::string artFileName(const std::string& space) {
    std::string out;
    for (size_t i = 0; i < space.size(); ++i) {
        char c = space[i];
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
        bool ok = (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9');
        out += ok ? c : '_';
    }
    // collapse repeated underscores
    std::string clean;
    for (size_t i = 0; i < out.size(); ++i) if (!(out[i] == '_' && !clean.empty() && clean[clean.size() - 1] == '_')) clean += out[i];
    return clean;
}

// Returns the picture for a space, or nullptr if there isn't one.
static const Texture2D* artFor(const std::string& space) {
    std::map<std::string, Texture2D>::const_iterator it = gArt.find(space);
    if (it != gArt.end()) return &it->second;
    if (gArtTried.count(space)) return nullptr;
    gArtTried.insert(space);
    std::string file = "assets/" + artFileName(space) + ".png";
    std::string alt = std::string(GetApplicationDirectory()) + file;
    const char* path = FileExists(file.c_str()) ? file.c_str() : (FileExists(alt.c_str()) ? alt.c_str() : nullptr);
    if (path == nullptr) return nullptr;
    Texture2D t = LoadTexture(path);
    if (t.id == 0) return nullptr;
    GenTextureMipmaps(&t);
    SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR);
    gArt[space] = t;
    return &gArt[space];
}
static void reloadArt() {
    for (std::map<std::string, Texture2D>::iterator it = gArt.begin(); it != gArt.end(); ++it) UnloadTexture(it->second);
    gArt.clear();
    gArtTried.clear();
}

// Two copies of the font: one made for small text and one for big text, so text is never
// scaled very far from the size it was made at (that is what keeps it sharp).
static Font gFont, gFontBig;
static bool gHasFont = false;

static void loadUiFont() {
    const char* candidates[] = {
        "assets/font.ttf",
        "C:/Windows/Fonts/segoeuisb.ttf",   // Segoe UI Semibold
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/System/Library/Fonts/Supplemental/Arial.ttf"};
    for (size_t i = 0; i < sizeof(candidates) / sizeof(candidates[0]); ++i) {
        if (!FileExists(candidates[i])) continue;
        Font f = LoadFontEx(candidates[i], 32, nullptr, 0);
        Font big = LoadFontEx(candidates[i], 80, nullptr, 0);
        if (f.texture.id > 0 && f.glyphCount > 0 && big.texture.id > 0 && big.glyphCount > 0) {
            GenTextureMipmaps(&f.texture);
            SetTextureFilter(f.texture, TEXTURE_FILTER_TRILINEAR);   // stays sharp at any window size
            GenTextureMipmaps(&big.texture);
            SetTextureFilter(big.texture, TEXTURE_FILTER_TRILINEAR);
            gFont = f;
            gFontBig = big;
            gHasFont = true;
            return;
        }
    }
}

// TrueType fonts look smaller than raylib's built-in one at the same number, so make them a bit bigger.
static float uiSize(int size) { return gHasFont ? (float)size * 1.12f : (float)size; }

static const Font& fontFor(int size) { return size >= 26 ? gFontBig : gFont; }

static float measure(const std::string& s, int size) {
    if (gHasFont) return MeasureTextEx(fontFor(size), s.c_str(), uiSize(size), 0.0f).x;
    return (float)MeasureText(s.c_str(), size);
}
static void text(const std::string& s, float x, float y, int size, Color c) {
    if (gHasFont) DrawTextEx(fontFor(size), s.c_str(), vec(x, y), uiSize(size), 0.0f, c);
    else DrawText(s.c_str(), (int)x, (int)y, size, c);
}
static void textCentered(const std::string& s, float cx, float y, int size, Color c) {
    text(s, cx - measure(s, size) / 2.0f, y, size, c);
}

// Splits text into lines no wider than maxWidth pixels.
static std::vector<std::string> wrapText(const std::string& s, int maxWidth, int fontSize) {
    std::vector<std::string> lines;
    std::string line, word;
    std::istringstream in(s);
    while (in >> word) {
        std::string attempt = line.empty() ? word : line + " " + word;
        if (!line.empty() && measure(attempt, fontSize) > (float)maxWidth) {
            lines.push_back(line);
            line = word;
        } else {
            line = attempt;
        }
    }
    if (!line.empty()) lines.push_back(line);
    return lines;
}

// Splits a space name into two lines at the space nearest the middle.
static void splitName(const std::string& name, std::string& a, std::string& b) {
    size_t best = std::string::npos;
    int bestDist = 1000, mid = (int)name.size() / 2;
    for (size_t i = 0; i < name.size(); ++i) {
        if (name[i] != ' ') continue;
        int d = std::abs((int)i - mid);
        if (d < bestDist) { bestDist = d; best = i; }
    }
    if (best == std::string::npos) { a = name; b = ""; }
    else { a = name.substr(0, best); b = name.substr(best + 1); }
}

static bool drawButton(Rectangle r, const std::string& label, bool enabled, Color base) {
    bool hover = enabled && CheckCollisionPointRec(mousePos(), r);
    Color fill = !enabled ? Color{205, 211, 220, 255} : (hover ? Fade(base, 0.85f) : base);
    DrawRectangleRounded(r, 0.25f, 8, fill);
    Color tc = enabled ? WHITE : Color{92, 101, 115, 255};
    textCentered(label, r.x + r.width / 2.0f, r.y + (r.height - uiSize(14)) / 2.0f - 1.0f, 14, tc);
    return hover && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
}

static void drawBox(float x, float y, float w, float h, const std::string& title) {
    DrawRectangleRounded(rect(x, y, w, h), 0.04f, 8, WHITE);
    DrawRectangleLinesEx(rect(x, y, w, h), 1.5f, LINE);
    text(title, x + 12, y + 8, 15, MUTED);
}

static void drawArrow(Vector2 a, Vector2 b, Color c, float thick) {
    DrawLineEx(a, b, thick, c);
    float dx = b.x - a.x, dy = b.y - a.y;
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 1.0f) return;
    dx /= len; dy /= len;
    DrawLineEx(b, vec(b.x - dx * 16 + dy * 8, b.y - dy * 16 - dx * 8), thick, c);
    DrawLineEx(b, vec(b.x - dx * 16 - dy * 8, b.y - dy * 16 + dx * 8), thick, c);
}

// ---- game helpers ------------------------------------------------------------------
static int playerIndexByName(const Game& g, const std::string& name) {
    for (size_t i = 0; i < g.players().size(); ++i)
        if (g.players()[i]->name == name) return (int)i;
    return -1;
}
static int playerIndexOf(const Game& g, const Player* p) {
    for (size_t i = 0; i < g.players().size(); ++i)
        if (g.players()[i] == p) return (int)i;
    return 0;
}
static int spaceIndex(const std::vector<Property*>& sp, const std::string& name) {
    for (size_t i = 0; i < sp.size(); ++i)
        if (sp[i]->name == name) return (int)i;
    return -1;
}

static void startGame(AppState& s) {
    s.game.reset(new Game());
    for (int i = 1; i <= s.numPlayers; ++i) s.game->addPlayer("Player " + std::to_string(i));
    s.inSetup = false;
    s.autoPlay = false;
    s.autoTimer = 0.0f;
    s.selected = -1;
    s.logLines.clear();
    s.logEntries = 0;
    s.logScroll = 0;
    s.logDragging = false;
    s.logWheelAcc = 0.0f;
}

// ---- board ---------------------------------------------------------------------------
static Vector2 tileCenter(int i, int n) {
    float a = -PI_F / 2.0f + 2.0f * PI_F * (float)i / (float)n;
    return vec(BOARD_CX + RING_RX * cosf(a), BOARD_CY + RING_RY * sinf(a));
}
static Rectangle tileRect(int i, int n) {
    Vector2 c = tileCenter(i, n);
    return rect(c.x - TILE_W / 2, c.y - TILE_H / 2, TILE_W, TILE_H);
}

static void drawTile(const Game& g, const std::vector<Property*>& sp, int i, bool selected, bool onPath,
                     bool nextSpot, bool isBusStop) {
    int n = (int)sp.size();
    Rectangle r = tileRect(i, n);
    const Property* prop = sp[i];
    int owner = playerIndexByName(g, prop->owner);
    Color ownerColor = owner >= 0 ? playerColor(owner) : Color{170, 178, 190, 255};

    DrawRectangleRounded(r, 0.12f, 6, WHITE);
    if (owner >= 0) DrawRectangleRounded(r, 0.12f, 6, Fade(ownerColor, 0.20f));
    DrawRectangle((int)r.x + 4, (int)r.y + 3, (int)r.width - 8, 6, ownerColor);

    Color border = LINE;
    float thick = 1.5f;
    if (nextSpot) { border = Color{232, 138, 20, 255}; thick = 3.0f; }
    if (onPath) { border = Color{20, 140, 205, 255}; thick = 3.0f; }
    if (selected) { border = Color{16, 80, 190, 255}; thick = 4.0f; }
    DrawRectangleLinesEx(r, thick, border);

    // art area on the right side of the tile (your drawing, or a soft placeholder)
    float artH = r.height - 14.0f, artW = 80.0f;
    const Texture2D* art = artFor(prop->name);
    Rectangle slot = rect(r.x + r.width - artW - 6, r.y + 11, artW, artH);
    if (art != nullptr) {
        float aw = artH * (float)art->width / (float)art->height;
        if (aw > artW + 22.0f) aw = artW + 22.0f;
        float ah = aw * (float)art->height / (float)art->width;
        Rectangle dst = rect(r.x + r.width - aw - 5, r.y + r.height - ah - 4, aw, ah);
        DrawTexturePro(*art, rect(0, 0, (float)art->width, (float)art->height), dst, vec(0, 0), 0.0f, WHITE);
    } else {
        DrawRectangleRounded(slot, 0.12f, 6, Color{238, 242, 247, 255});
        std::string initial = prop->name.substr(0, 1);
        textCentered(initial, slot.x + slot.width / 2, slot.y + slot.height / 2 - uiSize(30) / 2.0f, 30, Color{190, 199, 211, 255});
    }

    std::string a, b;
    splitName(prop->name, a, b);
    text(a, r.x + 9, r.y + 15, 14, INK);
    text(b, r.x + 9, r.y + 34, 14, INK);
    text(prop->cost > 0 ? "$" + std::to_string(prop->cost) : std::string("Not for sale"), r.x + 9, r.y + 58, 14, MUTED);

    if (isBusStop) {
        DrawRectangle((int)r.x + 9, (int)r.y + 80, 36, 18, BUS_COLOR);
        textCentered("BUS", r.x + 27, r.y + 81, 11, WHITE);
    }

    // player tokens (bottom-left corner, drawn on top)
    for (size_t k = 0; k < g.players().size(); ++k) {
        const Player* p = g.players()[k];
        if (p->bankrupt || p->position != prop) continue;
        float cx = r.x + 17 + (float)k * 22, cy = r.y + r.height - 15;
        DrawCircle((int)cx, (int)cy, 10.5f, playerColor((int)k));
        DrawCircleLines((int)cx, (int)cy, 10.5f, INK);
        textCentered(std::to_string(k + 1), cx, cy - uiSize(12) / 2.0f - 1.0f, 12, WHITE);
    }
}

static void drawBoard(const AppState& s, const std::vector<Property*>& sp, const std::vector<std::string>& path) {
    const Game& g = *s.game;
    int n = (int)sp.size();
    std::vector<char> onPath(n, 0), isBus(n, 0);
    for (size_t k = 0; k < path.size(); ++k) {
        int i = spaceIndex(sp, path[k]);
        if (i >= 0) onPath[i] = 1;
    }

    // bus routes: arrows (only drawn when the two spaces are not next to each other on the ring)
    for (size_t k = 0; k < g.busRoutes().size(); ++k) {
        int f = spaceIndex(sp, g.busRoutes()[k].first), t = spaceIndex(sp, g.busRoutes()[k].second);
        if (f < 0 || t < 0) continue;
        isBus[f] = 1;
        int d = std::abs(f - t);
        if (d > n - d) d = n - d;
        if (d <= 1) continue;
        Vector2 a = tileCenter(f, n), b = tileCenter(t, n);
        float dx = b.x - a.x, dy = b.y - a.y, len = sqrtf(dx * dx + dy * dy);
        dx /= len; dy /= len;
        float gap = TILE_W / 2 + 4;
        drawArrow(vec(a.x + dx * gap, a.y + dy * gap), vec(b.x - dx * gap, b.y - dy * gap), BUS_COLOR, 3.0f);
        textCentered("bus route", a.x + dx * (TILE_W / 2 + 66), a.y + dy * (TILE_W / 2 + 66) - 20, 13, BUS_COLOR);
    }

    const Player* next = g.currentPlayer();
    for (int i = 0; i < n; ++i) {
        bool nextSpot = next != nullptr && next->position == sp[i];
        drawTile(g, sp, i, s.selected == i, onPath[i] != 0, nextSpot, isBus[i] != 0);
    }
}

// ---- center panel (turn info and buttons) ---------------------------------------------
static void drawCenter(AppState& s, bool& rollClicked) {
    const Game& g = *s.game;
    float px = BOARD_CX - 160, py = BOARD_CY - 131, pw = 320, ph = 262;
    DrawRectangleRounded(rect(px, py, pw, ph), 0.05f, 8, WHITE);
    DrawRectangleLinesEx(rect(px, py, pw, ph), 1.5f, LINE);

    text("Turn " + std::to_string(g.turnCount() + (g.isOver() ? 0 : 1)), px + 12, py + 8, 16, INK);

    const Player* cur = g.currentPlayer();
    if (g.isOver()) {
        const Player* w = g.winner();
        if (w != nullptr) {
            DrawCircle((int)px + 20, (int)py + 42, 9, playerColor(playerIndexOf(g, w)));
            text("Winner: " + w->name + "!", px + 36, py + 33, 18, INK);
        }
    } else if (cur != nullptr) {
        DrawCircle((int)px + 20, (int)py + 42, 9, playerColor(playerIndexOf(g, cur)));
        text("Next: " + cur->name + "   $" + std::to_string(cur->money), px + 36, py + 34, 16, INK);
    }

    // dice and last message
    DrawRectangleRounded(rect(px + 12, py + 62, 56, 56), 0.2f, 8, Color{245, 248, 252, 255});
    DrawRectangleLinesEx(rect(px + 12, py + 62, 56, 56), 2.0f, INK);
    textCentered(g.lastRoll() > 0 ? std::to_string(g.lastRoll()) : std::string("-"), px + 40, py + 72, 34, INK);

    std::vector<std::string> lines = wrapText(g.lastMessage().empty() ? "Press Roll to start." : g.lastMessage(), (int)pw - 94, 13);
    for (size_t i = 0; i < lines.size() && i < 7; ++i) text(lines[i], px + 78, py + 62 + (float)i * 16, 13, INK);

    if (cur != nullptr) {
        text("Can afford " + std::to_string(g.affordableCount(*cur)) + " of " +
             std::to_string(g.propertiesByCost(true).size()) + " unowned properties",
             px + 12, py + 178, 13, MUTED);
    }

    // buttons
    rollClicked = drawButton(rect(px + 12, py + 202, 114, 32), "Roll (Space)", !g.isOver(), BUTTON_BLUE);
    if (drawButton(rect(px + 132, py + 202, 118, 32), s.autoPlay ? "Auto: On (A)" : "Auto: Off (A)", !g.isOver(),
                   s.autoPlay ? Color{32, 145, 78, 255} : Color{80, 92, 108, 255}))
        s.autoPlay = !s.autoPlay;
    if (drawButton(rect(px + 256, py + 202, 54, 32), "New", true, Color{135, 65, 190, 255})) {
        s.inSetup = true;
        s.game.reset();
    }
    char speed[64];
    snprintf(speed, sizeof(speed), "Auto speed: %.2f s per turn (Up/Down)", s.autoInterval);
    text(speed, px + 12, py + 242, 12, MUTED);
}

// ---- right-hand panels -------------------------------------------------------------------
static void drawRanking(const Game& g, float x, float y, float w, float h) {
    drawBox(x, y, w, h, "Ranking by net worth  (heap)");
    std::vector<Player*> order = g.ranking();
    int maxWorth = 1;
    for (size_t k = 0; k < order.size(); ++k) if (order[k]->netWorth() > maxWorth) maxWorth = order[k]->netWorth();
    for (size_t k = 0; k < order.size(); ++k) {
        const Player* p = order[k];
        float ry = y + 34 + (float)k * 23;
        Color c = p->bankrupt ? Color{160, 166, 175, 255} : playerColor(playerIndexOf(g, p));
        DrawCircle((int)x + 20, (int)ry + 9, 8, c);
        text(p->name, x + 36, ry, 14, p->bankrupt ? MUTED : INK);
        DrawRectangle((int)x + 140, (int)ry + 4, 150, 10, Color{222, 228, 238, 255});
        DrawRectangle((int)x + 140, (int)ry + 4, (int)(150.0f * (float)p->netWorth() / (float)maxWorth), 10, c);
        text(p->bankrupt ? "out" : "$" + std::to_string(p->netWorth()), x + 300, ry, 14, p->bankrupt ? MUTED : INK);
    }
}

static void drawRoutePlanner(const AppState& s, const std::vector<Property*>& sp, const std::vector<std::string>& path,
                             float x, float y, float w, float h) {
    const Game& g = *s.game;
    drawBox(x, y, w, h, "Selected space and route planner  (BFS)");
    if (s.selected < 0 || s.selected >= (int)sp.size()) {
        std::vector<std::string> lines = wrapText("Click a space on the board to see the fewest-hop route to it from the next player, counting bus routes.", (int)w - 24, 13);
        for (size_t i = 0; i < lines.size(); ++i) text(lines[i], x + 12, y + 36 + (float)i * 17, 13, MUTED);
        return;
    }
    const Property* prop = sp[s.selected];
    const Texture2D* art = artFor(prop->name);
    float artW = 0.0f;
    if (art != nullptr) {
        float ah = h - 14.0f, aw = ah * (float)art->width / (float)art->height;
        if (aw > 150.0f) { aw = 150.0f; ah = aw * (float)art->height / (float)art->width; }
        DrawTexturePro(*art, rect(0, 0, (float)art->width, (float)art->height), rect(x + w - aw - 10, y + h - ah - 6, aw, ah), vec(0, 0), 0.0f, WHITE);
        artW = aw + 12.0f;
    }
    text(prop->name, x + 12, y + 32, 16, INK);
    std::string info = prop->cost > 0 ? "Cost $" + std::to_string(prop->cost) : std::string("Not for sale");
    info += "    Owner: " + prop->owner;
    text(info, x + 12, y + 55, 13, MUTED);

    const Player* cur = g.currentPlayer();
    if (cur == nullptr) { text("Game over: no next player.", x + 12, y + 77, 13, MUTED); return; }
    if (path.empty()) { text("No route found.", x + 12, y + 77, 13, MUTED); return; }
    std::string route = cur->name + ": " + std::to_string(path.size() - 1) + " hop(s)  ";
    for (size_t i = 0; i < path.size(); ++i) route += (i ? " > " : "") + path[i];
    std::vector<std::string> lines = wrapText(route, (int)(w - 24 - artW), 13);
    for (size_t i = 0; i < lines.size() && i < 5; ++i) text(lines[i], x + 12, y + 77 + (float)i * 16, 13, ROUTE_TEXT);
}

static void drawOwnership(const Game& g, float x, float y, float w, float h) {
    drawBox(x, y, w, h, "Ownership, alphabetical  (binary search tree)");
    std::vector<std::pair<std::string, std::string> > rows = g.ownership();
    if (rows.empty()) text("Nobody owns anything yet.", x + 12, y + 36, 13, MUTED);
    for (size_t i = 0; i < rows.size() && i < 9; ++i) {
        float ry = y + 34 + (float)i * 16;
        int owner = playerIndexByName(g, rows[i].second);
        DrawCircle((int)x + 18, (int)ry + 8, 5, owner >= 0 ? playerColor(owner) : MUTED);
        text(rows[i].first, x + 30, ry, 13, INK);
        text(rows[i].second, x + 250, ry, 13, MUTED);
    }
}

// Turn log: every turn is kept, and you can scroll back through all of them.
//   mouse wheel over the panel, drag the scrollbar, or PageUp / PageDown / Home / End.
static void drawLog(AppState& s, float x, float y, float w, float h) {
    const Game& g = *s.game;
    drawBox(x, y, w, h, "Turn log  (linked list)");
    const float lineH = 15.5f;
    const float top = y + 36, bottom = y + h - 10;
    const int textWidth = (int)(w - 50);

    // 1) wrap any entries that were added since last frame (older ones are cached)
    int total = g.logSize();
    if (total < s.logEntries) { s.logLines.clear(); s.logEntries = 0; s.logScroll = 0; }   // new game
    if (total > s.logEntries) {
        std::vector<std::string> fresh = g.recentLog(total - s.logEntries);
        size_t before = s.logLines.size();
        for (size_t i = 0; i < fresh.size(); ++i) {
            std::vector<std::string> lines = wrapText(std::to_string(s.logEntries + (int)i + 1) + ". " + fresh[i], textWidth, 12);
            for (size_t j = 0; j < lines.size(); ++j) {
                LogLine L;
                L.t = lines[j];
                L.cont = (j > 0);
                s.logLines.push_back(L);
            }
        }
        if (s.logScroll > 0) s.logScroll += (int)(s.logLines.size() - before);   // keep the view where it was
        s.logEntries = total;
    }

    int totalLines = (int)s.logLines.size();
    int visible = (int)((bottom - top) / lineH);
    int maxScroll = std::max(0, totalLines - visible);

    // 2) input: wheel, keys, scrollbar dragging
    Vector2 m = mousePos();
    if (CheckCollisionPointRec(m, rect(x, y, w, h))) {
        s.logWheelAcc += GetMouseWheelMove() * 3.0f;        // wheel up = older entries
        int step = (int)s.logWheelAcc;
        s.logWheelAcc -= (float)step;
        s.logScroll += step;
    }
    if (IsKeyPressed(KEY_PAGE_UP)) s.logScroll += visible - 1;
    if (IsKeyPressed(KEY_PAGE_DOWN)) s.logScroll -= visible - 1;
    if (IsKeyPressed(KEY_HOME)) s.logScroll = maxScroll;
    if (IsKeyPressed(KEY_END)) s.logScroll = 0;

    Rectangle track = rect(x + w - 20, top, 10, bottom - top);
    float thumbH = std::max(28.0f, track.height * (float)std::min(visible, std::max(1, totalLines)) / (float)std::max(1, totalLines));
    if (maxScroll > 0) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
            CheckCollisionPointRec(m, rect(track.x - 8, track.y, track.width + 16, track.height)))
            s.logDragging = true;
        if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT)) s.logDragging = false;
        if (s.logDragging) {
            float frac = (m.y - track.y - thumbH / 2.0f) / (track.height - thumbH);
            frac = std::max(0.0f, std::min(1.0f, frac));
            s.logScroll = (int)((1.0f - frac) * (float)maxScroll + 0.5f);
        }
    } else {
        s.logDragging = false;
    }
    s.logScroll = std::max(0, std::min(s.logScroll, maxScroll));

    // 3) draw the visible lines
    int first = std::max(0, totalLines - visible - s.logScroll);
    int last = std::min(totalLines, first + visible);
    for (int i = first; i < last; ++i) {
        const LogLine& L = s.logLines[i];
        text(L.t, x + 12 + (L.cont ? 18.0f : 0.0f), top + (float)(i - first) * lineH, 12, INK);
    }

    // 4) scrollbar and hints
    DrawRectangleRounded(track, 0.5f, 4, Color{214, 221, 232, 255});
    if (maxScroll > 0) {
        float frac = 1.0f - (float)s.logScroll / (float)maxScroll;
        float ty = track.y + frac * (track.height - thumbH);
        DrawRectangleRounded(rect(track.x, ty, track.width, thumbH), 0.5f, 4, s.logDragging ? INK : Color{70, 84, 106, 255});
    }
    if (s.logScroll > 0) {
        if (drawButton(rect(x + w - 140, y + 6, 126, 24), "Jump to latest", true, BUTTON_BLUE)) s.logScroll = 0;
    } else if (maxScroll > 0) {
        std::string hint = "scroll: mouse wheel";
        text(hint, x + w - 14 - measure(hint, 12), y + 10, 12, MUTED);
    }
}

// ---- screens --------------------------------------------------------------------------------
static void doTurn(AppState& s) {
    if (s.game && !s.game->isOver()) s.game->playTurn();
    if (s.game && s.game->isOver()) s.autoPlay = false;
}

static void updateAndDrawPlay(AppState& s) {
    // input
    if (IsKeyPressed(KEY_A) && !s.game->isOver()) s.autoPlay = !s.autoPlay;
    if (IsKeyPressed(KEY_R)) reloadArt();
    if (IsKeyPressed(KEY_UP)) s.autoInterval = std::max(MIN_INTERVAL, s.autoInterval - 0.1f);
    if (IsKeyPressed(KEY_DOWN)) s.autoInterval = std::min(MAX_INTERVAL, s.autoInterval + 0.1f);
    if (IsKeyPressed(KEY_SPACE)) doTurn(s);
    if (s.autoPlay && !s.game->isOver()) {
        s.autoTimer += GetFrameTime();
        if (s.autoTimer >= s.autoInterval) { s.autoTimer = 0.0f; doTurn(s); }
    }

    std::vector<Property*> sp = s.game->spaces();
    int n = (int)sp.size();
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        for (int i = 0; i < n; ++i) {
            if (CheckCollisionPointRec(mousePos(), tileRect(i, n))) s.selected = (s.selected == i) ? -1 : i;
        }
    }

    // route from the next player's space to the selected space (graph + BFS)
    std::vector<std::string> path;
    const Player* cur = s.game->currentPlayer();
    if (cur != nullptr && s.selected >= 0 && s.selected < n) s.game->route(cur->position->name, sp[s.selected]->name, path);

    ClearBackground(BG);
    text("Spongebopoly", 20, 14, 28, INK);
    drawBoard(s, sp, path);

    bool rollClicked = false;
    drawCenter(s, rollClicked);
    if (rollClicked) doTurn(s);

    float rx = 990, rw = 400;
    drawRanking(*s.game, rx, 16, rw, 176);
    drawRoutePlanner(s, sp, path, rx, 202, rw, 150);
    drawOwnership(*s.game, rx, 362, rw, 182);
    drawLog(s, rx, 554, rw, 330);

    text("Space: roll     A: auto-play     Up/Down: speed", 20, 822, 13, MUTED);
#if defined(PLATFORM_WEB)
    text("Click a space: route     R: reload art", 20, 842, 13, MUTED);
#else
    text("Click a space: route     F11: fullscreen     R: reload art", 20, 842, 13, MUTED);
#endif
    text("Mouse wheel / PageUp / PageDown: scroll the log", 20, 862, 13, MUTED);
}

static void updateAndDrawSetup(AppState& s) {
    for (int k = 2; k <= 6; ++k) if (IsKeyPressed(KEY_ZERO + k)) s.numPlayers = k;
    if (IsKeyPressed(KEY_LEFT) && s.numPlayers > MIN_PLAYERS) --s.numPlayers;
    if (IsKeyPressed(KEY_RIGHT) && s.numPlayers < MAX_PLAYERS) ++s.numPlayers;

    ClearBackground(BG);
    float cx = WIN_W / 2.0f;
    textCentered("Spongebopoly", cx, 64, 56, INK);
    textCentered("A SpongeBob Monopoly built from CS 210 data structures", cx, 134, 20, MUTED);
    textCentered("How many players?", cx, 204, 26, INK);

    for (int k = MIN_PLAYERS; k <= MAX_PLAYERS; ++k) {
        float bx = cx - 232 + (float)(k - MIN_PLAYERS) * 96;
        if (drawButton(rect(bx, 248, 80, 56), std::to_string(k), true,
                       k == s.numPlayers ? BUTTON_BLUE : Color{110, 126, 148, 255}))
            s.numPlayers = k;
    }
    for (int k = 0; k < s.numPlayers; ++k) {
        float tx = cx - (float)(s.numPlayers - 1) * 25 + (float)k * 50;
        DrawCircle((int)tx, 345, 18, playerColor(k));
        DrawCircleLines((int)tx, 345, 18, INK);
        textCentered(std::to_string(k + 1), tx, 345 - uiSize(16) / 2.0f - 1.0f, 16, WHITE);
    }

    DrawRectangleRounded(rect(cx - 440, 390, 880, 226), 0.05f, 8, WHITE);
    DrawRectangleLinesEx(rect(cx - 440, 390, 880, 226), 1.5f, LINE);
    std::string rules[] = {
        "Everyone starts with $" + std::to_string(STARTING_MONEY) + ". Roll the die and move around the circular board.",
        "Buy an unowned property if you can afford it. Owned properties can't be bought: pay " + std::to_string(RENT_PERCENT) + "% rent.",
        "Can't pay rent? Your most recently bought property is sold (a stack) for " + std::to_string(SALE_PERCENT) + "% of its cost.",
        "Out of properties and still short? You're bankrupt and leave the game.",
        "Bus stops send you along a shortcut: Patrick's Rock Pt to Goo Lagoon Ave, Chum Bucket St to JAIL.",
        "Last player standing wins. Click any space during the game to plan a route to it."};
    for (int i = 0; i < 6; ++i) text(rules[i], cx - 420, 410 + (float)i * 31, 16, INK);

    #if defined(PLATFORM_WEB)
    textCentered("Tip: the game fills your browser window. Resize the window or zoom to make it bigger.", cx, 638, 14, MUTED);
#else
    textCentered("Tip: press F11 for fullscreen, or drag the window edges to resize it.", cx, 638, 14, MUTED);
#endif
    bool start = drawButton(rect(cx - 120, 670, 240, 58), "Start Game (Enter)", true, Color{32, 145, 78, 255});
    if (start || IsKeyPressed(KEY_ENTER)) startGame(s);
}

// One frame: everything is drawn in the fixed layout and scaled to fit the window.
static void drawFrame(AppState& state) {
#if !defined(PLATFORM_WEB)
    if (IsKeyPressed(KEY_F11)) ToggleBorderlessWindowed();
#endif
    updateScale();
    BeginDrawing();
    ClearBackground(BG);
    rlPushMatrix();
    rlTranslatef(gOffX, gOffY, 0.0f);
    rlScalef(gScale, gScale, 1.0f);
    gShiftY = state.inSetup ? 70.0f : 0.0f;   // mousePos() subtracts this so clicks match what is drawn
    if (state.inSetup) { rlTranslatef(0.0f, 70.0f, 0.0f); updateAndDrawSetup(state); }
    else updateAndDrawPlay(state);
    rlPopMatrix();
    EndDrawing();
}

// Opens the window as large as comfortably fits on this monitor, centered.
static void fitWindowToMonitor() {
    int mon = GetCurrentMonitor();
    int mw = GetMonitorWidth(mon), mh = GetMonitorHeight(mon);
    if (mw <= 0 || mh <= 0) return;
    float fit = std::min(0.94f * (float)mw / (float)WIN_W, 0.86f * (float)mh / (float)WIN_H);
    fit = std::max(0.8f, fit);
    int w = (int)((float)WIN_W * fit), h = (int)((float)WIN_H * fit);
    Vector2 mp = GetMonitorPosition(mon);
    SetWindowSize(w, h);
    SetWindowPosition((int)mp.x + (mw - w) / 2, (int)mp.y + std::max(0, (mh - h) / 2 - 12));
}

#if defined(PLATFORM_WEB)
// Only needed when building with an old Emscripten whose GLFW lacks this function (raylib 6 calls it).
extern "C" void* glfwSetWindowContentScaleCallback(void*, void*) { return 0; }
static AppState* gWebState = nullptr;
// Keeps the canvas at one pixel per real screen pixel (page size x devicePixelRatio) so text stays sharp
// on scaled displays. The page stretches the canvas to fill the window (see shell.html).
static void webFrame() {
    double dpr = emscripten_get_device_pixel_ratio();
    int w = (int)((double)EM_ASM_INT({ return window.innerWidth; }) * dpr + 0.5);
    int h = (int)((double)EM_ASM_INT({ return window.innerHeight; }) * dpr + 0.5);
    if (w < 400) w = 400;
    if (h < 300) h = 300;
    if (w != GetScreenWidth() || h != GetScreenHeight()) SetWindowSize(w, h);
    // Make the page size of the canvas exactly w x h real pixels. If they differ even slightly, the
    // browser resamples the whole picture and everything looks blurry.
    EM_ASM({
        var c = Module.canvas;
        var d = window.devicePixelRatio || 1;
        if (c.width != $0) c.width = $0;      // make sure the drawing area really is w x h pixels
        if (c.height != $1) c.height = $1;
        c.style.width = ($0 / d) + 'px';
        c.style.height = ($1 / d) + 'px';
    }, w, h);
    drawFrame(*gWebState);
}
#endif

static int appMain(int argc, char** argv) {
    srand((unsigned)time(0));
    static AppState state;

    // Screenshot mode (used to make report/slide images and to test drawing without clicking)
    bool screenshot = false, setupShot = false;
    std::string shotFile;
    int shotTurns = 12, shotSelected = -1, shotScroll = 0, shotW = 0, shotH = 0;
    if (argc >= 3 && std::string(argv[1]) == "--screenshot") {
        screenshot = true;
        shotFile = argv[2];
        if (argc >= 4) {
            setupShot = (atoi(argv[3]) == 0);   // players = 0 means: screenshot the setup screen
            state.numPlayers = std::max(MIN_PLAYERS, std::min(MAX_PLAYERS, atoi(argv[3])));
        }
        if (argc >= 5) shotTurns = atoi(argv[4]);
        if (argc >= 6) shotSelected = atoi(argv[5]);
        if (argc >= 7) shotScroll = atoi(argv[6]);
        if (argc >= 9) { shotW = atoi(argv[7]); shotH = atoi(argv[8]); }
        srand(7);
    }

#if defined(PLATFORM_WEB)
    SetConfigFlags(FLAG_MSAA_4X_HINT);   // browser: webFrame() sizes the canvas to the page
#else
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
#endif
    InitWindow(WIN_W, WIN_H, "Spongebopoly");
    SetWindowMinSize(900, 580);
    SetTargetFPS(60);
    loadUiFont();

    if (screenshot) {
        if (shotW > 0 && shotH > 0) SetWindowSize(shotW, shotH);
        if (!setupShot) {
            startGame(state);
            for (int t = 0; t < shotTurns; ++t) doTurn(state);
            state.selected = shotSelected;
        }
        for (int frame = 0; frame < 4; ++frame) {
            if (frame == 1) state.logScroll = shotScroll;
            drawFrame(state);
        }
        TakeScreenshot(shotFile.c_str());
        reloadArt();
        if (gHasFont) { UnloadFont(gFont); UnloadFont(gFontBig); }
        CloseWindow();
        return 0;
    }

#if defined(PLATFORM_WEB)
    SetExitKey(KEY_NULL);            // Esc should not close a browser tab
    gWebState = &state;
    emscripten_set_main_loop(webFrame, 0, 1);   // the browser calls webFrame every frame
#else
    fitWindowToMonitor();
    while (!WindowShouldClose()) drawFrame(state);
#endif

    if (gHasFont) { UnloadFont(gFont); UnloadFont(gFontBig); }
    CloseWindow();
    return 0;
}

// The program starts here. The browser build uses a main() with no arguments.
#if defined(PLATFORM_WEB)
int main() {
    char name[] = "spongebopoly";
    char* args[] = {name, nullptr};
    return appMain(1, args);
}
#else
int main(int argc, char** argv) { return appMain(argc, argv); }
#endif
