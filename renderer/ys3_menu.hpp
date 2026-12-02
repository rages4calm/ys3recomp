// Ys III in-game options menu (toolkit #172): drawn over the last presented image, in the same pixel grid as the
// game and with the HD frame's own art and colours, so the menu and the frame look like one piece.
// The toolkit owns opening, navigation, values and persistence; this only draws what the view says.
#pragma once
#include "ys3_hd.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace ys3menu {
using ys3hd::Rgb;

// What the host tells the port to draw (mirrors pce::DesktopMenuView; render.cpp adapts one to the other).
struct Item {
    std::string section, label, value, help;
    bool selected = false, next_launch = false, action = false;
};
// The device the player is using, for button prompts (toolkit #174).
enum class Input : std::uint8_t { keyboard, xbox, playstation, nintendo, gamepad };
struct View {
    const pce::VideoFrame* background = nullptr;   // the last presented image
    std::vector<Item> items;
    std::string title;
    std::uint64_t tick = 0;                         // refresh counter (cursor blink); 0 = steady
    Input input = Input::keyboard;
};

// The game's own frame colours (ys3hd::frame_exact) plus two text tones between them.
namespace colour {
constexpr Rgb gold{0xFF, 0xB6, 0x00}, light{0xFF, 0xFF, 0x6D}, brown{0x91, 0x48, 0x00}, red{0x48, 0x00, 0x00},
              ink{0x0C, 0x06, 0x04}, shadow{0x1C, 0x04, 0x00}, dim{0xC8, 0xAE, 0x78}, help{0xE6, 0xD8, 0xB0};
}

// Authored 5x7 capitals, digits and punctuation (rows top to bottom, bit 4 = leftmost). Lower case draws as
// capitals. \x01-\x04 are arrows up/down/left/right, \x05 the cursor, \x06 / \x07 the PlayStation cross / circle.
inline const std::array<std::uint8_t, 7>* glyph(char c) {
    struct G { char c; std::array<std::uint8_t, 7> rows; };
    static constexpr G table[] = {
        {'0', {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}}, {'1', {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}},
        {'2', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}}, {'3', {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E}},
        {'4', {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}}, {'5', {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}},
        {'6', {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}}, {'7', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}},
        {'8', {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}}, {'9', {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}},
        {'A', {0x0E, 0x11, 0x11, 0x11, 0x1F, 0x11, 0x11}}, {'B', {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}},
        {'C', {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}}, {'D', {0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C}},
        {'E', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}}, {'F', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}},
        {'G', {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}}, {'H', {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
        {'I', {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}}, {'J', {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C}},
        {'K', {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}}, {'L', {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}},
        {'M', {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}}, {'N', {0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11}},
        {'O', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}}, {'P', {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}},
        {'Q', {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}}, {'R', {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}},
        {'S', {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}}, {'T', {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}},
        {'U', {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}}, {'V', {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}},
        {'W', {0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0A}}, {'X', {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}},
        {'Y', {0x11, 0x11, 0x11, 0x0A, 0x04, 0x04, 0x04}}, {'Z', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F}},
        {' ', {0, 0, 0, 0, 0, 0, 0}},
        {'.', {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C}}, {',', {0x00, 0x00, 0x00, 0x00, 0x0C, 0x04, 0x08}},
        {':', {0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x0C, 0x00}}, {'-', {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}},
        {'+', {0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00}}, {'/', {0x00, 0x01, 0x02, 0x04, 0x08, 0x10, 0x00}},
        {'(', {0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02}}, {')', {0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08}},
        {'%', {0x18, 0x19, 0x02, 0x04, 0x08, 0x13, 0x03}}, {'\'', {0x0C, 0x04, 0x08, 0x00, 0x00, 0x00, 0x00}},
        {'!', {0x04, 0x04, 0x04, 0x04, 0x00, 0x00, 0x04}}, {'?', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x00, 0x04}},
        {'<', {0x02, 0x04, 0x08, 0x10, 0x08, 0x04, 0x02}}, {'>', {0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08}},
        {'=', {0x00, 0x00, 0x1F, 0x00, 0x1F, 0x00, 0x00}}, {'*', {0x00, 0x04, 0x15, 0x0E, 0x15, 0x04, 0x00}},
        {'&', {0x0C, 0x12, 0x14, 0x08, 0x15, 0x12, 0x0D}}, {'_', {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1F}},
        {'\x01', {0x04, 0x0E, 0x15, 0x04, 0x04, 0x04, 0x04}}, {'\x02', {0x04, 0x04, 0x04, 0x04, 0x15, 0x0E, 0x04}},
        {'\x03', {0x00, 0x04, 0x08, 0x1F, 0x08, 0x04, 0x00}}, {'\x04', {0x00, 0x04, 0x02, 0x1F, 0x02, 0x04, 0x00}},
        {'\x05', {0x10, 0x18, 0x1C, 0x1E, 0x1C, 0x18, 0x10}},
        {'\x06', {0x00, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x00}}, {'\x07', {0x00, 0x0E, 0x11, 0x11, 0x11, 0x0E, 0x00}},
    };
    if (c >= 'a' && c <= 'z') c = char(c - 'a' + 'A');
    for (const auto& g : table) if (g.c == c) return &g.rows;
    return nullptr;
}

constexpr int advance = 6;   // game pixels per character

// Everything is laid out in game pixels and drawn u screen pixels per game pixel, so the menu sits on the same
// pixel grid as the picture behind it (u = 4 on the HD image).
struct Painter {
    ys3hd::Canvas& c; int u;
    void rect(int x0, int y0, int x1, int y1, Rgb col) const { c.rect(x0 * u, y0 * u, x1 * u, y1 * u, col); }
    void text(int x, int y, const std::string& s, Rgb col, bool shadow = true) const {
        for (char ch : s) {
            if (const auto* g = glyph(ch))
                for (int r = 0; r < 7; ++r)
                    for (int b = 0; b < 5; ++b)
                        if ((*g)[std::size_t(r)] >> (4 - b) & 1) {
                            if (shadow) c.rect((x + b + 1) * u, (y + r + 1) * u, (x + b + 2) * u, (y + r + 2) * u, colour::shadow);
                            c.rect((x + b) * u, (y + r) * u, (x + b + 1) * u, (y + r + 1) * u, col);
                        }
            x += advance;
        }
    }
    static int width(const std::string& s) { return int(s.size()) * advance - 1; }
};

// Split help text into lines of at most `chars` characters at spaces.
inline std::vector<std::string> wrap(const std::string& s, std::size_t chars) {
    std::vector<std::string> lines; std::string line, word;
    auto flush_word = [&] {
        if (word.empty()) return;
        if (!line.empty() && line.size() + 1 + word.size() > chars) { lines.push_back(line); line.clear(); }
        line += (line.empty() ? "" : " ") + word; word.clear();
    };
    for (char ch : s) { if (ch == ' ') flush_word(); else word += ch; }
    flush_word();
    if (!line.empty()) lines.push_back(line);
    return lines;
}

// The frame art is drawn 4 screen pixels per game pixel. On a smaller picture (HD off: 1 or 2 per game pixel) it is
// box-averaged down by 4 / u so the knotwork keeps its look at the game's own pixel size. Cached per art and size.
inline const ys3hd::Image& shrink(const ys3hd::Image& img, int u) {
    if (u >= 4) return img;
    static std::map<std::pair<const ys3hd::Image*, int>, ys3hd::Image> cache;
    auto& out = cache[{&img, u}];
    if (out.w) return out;
    const unsigned k = unsigned(4 / u);
    out.w = img.w / k; out.h = img.h / k; out.rgba.assign(std::size_t(out.w) * out.h * 4, 0);
    for (unsigned y = 0; y < out.h; ++y)
        for (unsigned x = 0; x < out.w; ++x)
            for (unsigned c = 0; c < 4; ++c) {
                unsigned sum = 0;
                for (unsigned j = 0; j < k; ++j)
                    for (unsigned i = 0; i < k; ++i) sum += img.rgba[((std::size_t(y) * k + j) * img.w + x * k + i) * 4 + c];
                out.rgba[(std::size_t(y) * out.w + x) * 4 + c] = std::uint8_t((sum + k * k / 2) / (k * k));
            }
    return out;
}

// Draw the whole menu image into `output` (same size as the background). `art` may be null: the frame is then
// drawn as plain rules in the frame colours.
inline bool draw(const View& view, const ys3hd::Art* art, pce::VideoFrame& output) {
    if (!view.background || !view.background->width || !view.background->height || view.items.empty()) return false;
    const unsigned W = view.background->width, H = view.background->height;
    output.width = W; output.height = H;
    output.rgb.resize(std::size_t(W) * H * 3);
    // The paused picture stays visible, dimmed so the menu reads first.
    for (std::size_t i = 0; i < output.rgb.size(); ++i) output.rgb[i] = std::uint8_t(view.background->rgb[i] / 3);
    ys3hd::Canvas canvas{W, H, output.rgb};
    const int u = std::max(1, int(H) / 240);
    const Painter p{canvas, u};
    const int gw = int(W) / u, gh = int(H) / u;

    // Sections in item order, and the one holding the selection.
    std::vector<std::string> sections; std::size_t selected = 0;
    for (std::size_t i = 0; i < view.items.size(); ++i) {
        if (std::find(sections.begin(), sections.end(), view.items[i].section) == sections.end()) sections.push_back(view.items[i].section);
        if (view.items[i].selected) selected = i;
    }
    const auto& current = view.items[selected];

    // Panel geometry (game pixels): frame F thick, a tab column on the left, the section's rows on the right.
    const bool framed_art = art && 4 % std::min(u, 4) == 0 && art->images.count("band") && art->images.count("side");
    const int F = framed_art ? 16 : 6;
    const int pw = std::min(320, gw - 8), ph = std::min(216, gh - 8);
    const int x0 = (gw - pw) / 2, y0 = (gh - ph) / 2, x1 = x0 + pw, y1 = y0 + ph;
    const int ix0 = x0 + F, iy0 = y0 + F, ix1 = x1 - F, iy1 = y1 - F;

    // Panel fill: the frame's darkest tone (the status bar's texture has rules that would cross the rows).
    p.rect(ix0, iy0, ix1, iy1, colour::ink);
    if (framed_art) {
        const auto& band = shrink(art->images.at("band"), u); const auto& side = shrink(art->images.at("side"), u);
        canvas.frame(band, side, x0 * u, x1 * u, y0 * u, y1 * u, F * u, F * u);
    } else {
        p.rect(x0, y0, x1, y0 + 1, colour::light); p.rect(x0, y1 - 1, x1, y1, colour::brown);
        p.rect(x0, y0, x0 + 1, y1, colour::light); p.rect(x1 - 1, y0, x1, y1, colour::brown);
        p.rect(x0 + 1, y0 + 1, x1 - 1, y0 + F - 1, colour::gold); p.rect(x0 + 1, y1 - F + 1, x1 - 1, y1 - 1, colour::gold);
        p.rect(x0 + 1, y0 + 1, x0 + F - 1, y1 - 1, colour::gold); p.rect(x1 - F + 1, y0 + 1, x1 - 1, y1 - 1, colour::gold);
        p.rect(x0 + F - 1, y0 + F - 1, x1 - F + 1, y0 + F, colour::red); p.rect(x0 + F - 1, y1 - F, x1 - F + 1, y1 - F + 1, colour::red);
    }

    // Title, centred, over a gold rule.
    const std::string title = view.title.empty() ? "OPTIONS" : view.title;
    p.text((ix0 + ix1 - Painter::width(title)) / 2, iy0 + 4, title, colour::light);
    p.rect(ix0 + 4, iy0 + 15, ix1 - 4, iy0 + 16, colour::gold);

    // Tabs: the selected item's section is lit; the others are dimmed but readable.
    const int tabs_w = 4 + advance * int(std::max_element(sections.begin(), sections.end(),
                           [](const auto& a, const auto& b) { return a.size() < b.size(); })->size()) + 8;
    int ty = iy0 + 22;
    for (const auto& s : sections) {
        const bool on = s == current.section;
        if (on) { p.rect(ix0 + 2, ty - 3, ix0 + tabs_w, ty + 10, colour::red); p.rect(ix0 + 2, ty - 3, ix0 + 3, ty + 10, colour::gold); }
        p.text(ix0 + 6, ty, s, on ? colour::light : colour::dim);
        ty += 15;
    }
    p.rect(ix0 + tabs_w + 2, iy0 + 20, ix0 + tabs_w + 3, iy1 - 49, colour::brown);

    // The current section's rows: label on the left, value on the right; settings show < value >.
    const int rx0 = ix0 + tabs_w + 8, rx1 = ix1 - 6;
    const bool blink_on = view.tick == 0 || (view.tick / 20) % 2 == 0;
    int ry = iy0 + 22;
    for (const auto& item : view.items) {
        if (item.section != current.section) continue;
        if (item.selected) {
            p.rect(rx0 - 2, ry - 3, rx1 + 2, ry + 10, colour::brown);
            if (blink_on) p.text(rx0, ry, "\x05", colour::light);
        }
        const Rgb label = item.selected ? colour::light : colour::gold;
        p.text(rx0 + 9, ry, item.label, label);
        if (!item.action) {
            const std::string value = (item.selected ? "\x03 " : "  ") + item.value + (item.selected ? " \x04" : "  ")
                                      + (item.next_launch ? " *" : "  ");
            p.text(rx1 - Painter::width(value), ry, value, item.selected ? colour::light : colour::help);
        }
        ry += 15;
    }

    // Help for the selection (three lines at most), then the controls, under a brown rule.
    p.rect(ix0 + 4, iy1 - 46, ix1 - 4, iy1 - 45, colour::brown);
    std::string help = current.help;
    if (current.next_launch) help += (help.empty() ? "" : " ") + std::string("* Applies next launch.");
    const auto lines = wrap(help, std::size_t((ix1 - ix0 - 8) / advance));
    for (std::size_t i = 0; i < std::min<std::size_t>(3, lines.size()); ++i) p.text(ix0 + 4, iy1 - 41 + int(i) * 9, lines[i], colour::help);
    // Prompts for the device in hand. The host's confirm is the south face button and back the east one, so
    // Nintendo pads read B / A.
    const char* confirm = "ENTER"; const char* back = "ESC";
    switch (view.input) {
    case Input::keyboard: break;
    case Input::playstation: confirm = "\x06"; back = "\x07"; break;
    case Input::nintendo: confirm = "B"; back = "A"; break;
    case Input::xbox: case Input::gamepad: confirm = "A"; back = "B"; break;
    }
    const std::string keys = std::string("\x01\x02 SELECT  \x03\x04 CHANGE  ") + confirm + " OK  " + back + " RESUME";
    p.rect(ix0 + 4, iy1 - 13, ix1 - 4, iy1 - 12, colour::red);
    p.text((ix0 + ix1 - Painter::width(keys)) / 2, iy1 - 9, keys, colour::dim, false);
    return true;
}
}   // namespace ys3menu
