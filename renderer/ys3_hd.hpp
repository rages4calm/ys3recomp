#pragma once
// Ys III HD layer (authored): an optional 4x pass over a published port frame. Enabled by the declared renderer
// settings (toolkit #155): setting hd = 1 and the owner's art pack chosen as file hd_pack; without them the
// renderer's output is unchanged.
//
// - Everything is first scaled 4x nearest-neighbour (after the toolkit's CPU dedither when setting dedither > 0:
//   at 4x the display shader can no longer see one-pixel dithering, so it is applied here at guest size).
// - Gold frame: redrawn from the pack's band/side/corner art, but only when the guest frame rows hold exactly the
//   game's frame colours (a fade or a dimmed scene keeps the original pixels).
// - Status area: redrawn at 4x (labels, bars, digits) only when every label and digit cell the game displays is
//   exactly the tile the BAT names, decoded through the latched palette, and the bar outlines are full white.
//   Digits come from those tiles (0x150 + n), so they show what the game shows, not what RAM may already hold.
// The pack is private owner media (built by a private script); the format is: b"YS3HD001", u32 count, then
// name[16], u16 w, u16 h, w*h RGBA per image.
#include "pce/dedither.hpp"
#include "pce/scanline.hpp"
#include "pce/video.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace ys3hd {
constexpr unsigned scale = 4, guest_width = 288, guest_height = 240;

struct Image { unsigned w = 0, h = 0; std::vector<std::uint8_t> rgba; };
struct Art { std::map<std::string, Image> images; };

// Load an art pack once per path (the renderer is called every frame); nullptr when it cannot be read.
inline const Art* art(const std::string* path) {
    static std::string loaded_path;
    static std::optional<Art> loaded;
    if (!path || path->empty()) return nullptr;
    if (*path == loaded_path) return loaded ? &*loaded : nullptr;
    loaded_path = *path; loaded.reset();
    std::ifstream file(*path, std::ios::binary);
    const std::vector<std::uint8_t> blob{std::istreambuf_iterator<char>(file), {}};
    if (blob.size() < 12 || std::memcmp(blob.data(), "YS3HD001", 8)) return nullptr;
    auto u16 = [&](std::size_t at) { return unsigned(blob[at] | blob[at + 1] << 8); };
    Art art;
    std::size_t at = 12;
    const unsigned count = unsigned(blob[8] | blob[9] << 8 | blob[10] << 16 | unsigned(blob[11]) << 24);
    for (unsigned i = 0; i < count; ++i) {
        if (at + 20 > blob.size()) return nullptr;
        std::string name(reinterpret_cast<const char*>(&blob[at]), strnlen(reinterpret_cast<const char*>(&blob[at]), 16));
        Image img{u16(at + 16), u16(at + 18), {}};
        at += 20;
        const std::size_t bytes = std::size_t(img.w) * img.h * 4;
        if (!img.w || !img.h || at + bytes > blob.size()) return nullptr;
        img.rgba.assign(blob.begin() + std::ptrdiff_t(at), blob.begin() + std::ptrdiff_t(at + bytes));
        at += bytes;
        art.images.emplace(std::move(name), std::move(img));
    }
    loaded = std::move(art);
    return &*loaded;
}
using Rgb = std::array<std::uint8_t, 3>;

struct Canvas {
    unsigned w, h; std::vector<std::uint8_t>& rgb;
    void put(int x, int y, Rgb c) {
        if (x < 0 || y < 0 || unsigned(x) >= w || unsigned(y) >= h) return;
        std::memcpy(&rgb[(std::size_t(y) * w + unsigned(x)) * 3], c.data(), 3);
    }
    void blend(int x, int y, const std::uint8_t* s) {
        if (x < 0 || y < 0 || unsigned(x) >= w || unsigned(y) >= h || !s[3]) return;
        auto* d = &rgb[(std::size_t(y) * w + unsigned(x)) * 3];
        for (int c = 0; c < 3; ++c) d[c] = std::uint8_t((s[c] * s[3] + d[c] * (255 - s[3]) + 127) / 255);
    }
    // Draw an image at (x, y); flip_x / flip_y mirror it.
    void draw(const Image& img, int x, int y, bool flip_x = false, bool flip_y = false) {
        for (unsigned j = 0; j < img.h; ++j)
            for (unsigned i = 0; i < img.w; ++i) {
                const unsigned si = flip_x ? img.w - 1 - i : i, sj = flip_y ? img.h - 1 - j : j;
                blend(x + int(i), y + int(j), &img.rgba[(std::size_t(sj) * img.w + si) * 4]);
            }
    }
    // Fill [x0,x1)×[y0,y1) by tiling an image (offset u0, v0), optionally mirrored.
    void tile(const Image& img, int x0, int x1, int y0, int y1, int u0, int v0, bool flip_x = false, bool flip_y = false) {
        for (int y = y0; y < y1; ++y)
            for (int x = x0; x < x1; ++x) {
                unsigned u = unsigned(((x - x0 + u0) % int(img.w) + int(img.w)) % int(img.w));
                unsigned v = unsigned(((y - y0 + v0) % int(img.h) + int(img.h)) % int(img.h));
                if (flip_x) u = img.w - 1 - u;
                if (flip_y) v = img.h - 1 - v;
                blend(x, y, &img.rgba[(std::size_t(v) * img.w + u) * 4]);
            }
    }
    // The picture-frame border, the same thickness T (and so the same art scale) on all four sides, outside-in:
    // top band rows [top, top+T), bottom band [bottom-B, bottom) (B ≤ T: the band squeezed to fit), sides
    // [L, L+T) and [R-T, R). Corners are mitred: each corner square is split on the diagonal from the outer to
    // the inner corner, band on one side, side art on the other, so both rails turn the corner.
    void frame(const Image& band, const Image& side, int L, int R, int top, int bottom, int T, int B) {
        auto at = [](const Image& img, int u, int v) {
            u = (u % int(img.w) + int(img.w)) % int(img.w); v = (v % int(img.h) + int(img.h)) % int(img.h);
            return &img.rgba[(std::size_t(v) * img.w + unsigned(u)) * 4];
        };
        for (int y = top; y < bottom; ++y)
            for (int x = L; x < R; ++x) {
                const int in_left = x - L, in_right = R - 1 - x, in_top = y - top, in_bottom = bottom - 1 - y;
                const bool top_row = in_top < T, bottom_row = in_bottom < B;
                const int edge = std::min(in_left, in_right);
                const bool side_col = edge < T;
                if (!top_row && !bottom_row && !side_col) continue;
                const std::uint8_t* s;
                // In a corner square the band wins on its side of the diagonal (distance into the band row is
                // smaller than the distance into the side column, scaled when the bottom band is squeezed).
                const bool band_wins = top_row ? (!side_col || in_top * T <= edge * T)
                                     : bottom_row ? (!side_col || in_bottom * T <= edge * B) : false;
                if (band_wins && top_row) s = at(band, x - L, in_top);
                else if (band_wins) s = at(band, x - L, int(band.h) - 1 - in_bottom * int(band.h) / B);
                else s = at(side, in_left < T ? in_left : int(side.w) - 1 - in_right, y - top);
                blend(x, y, s);
            }
    }
    void rect(int x0, int y0, int x1, int y1, Rgb c) {
        for (int y = y0; y < y1; ++y) for (int x = x0; x < x1; ++x) put(x, y, c);
    }
};

inline Rgb pixel(const pce::VideoFrame& f, unsigned x, unsigned y) {
    const auto* p = &f.rgb[(std::size_t(y) * f.width + x) * 3];
    return {p[0], p[1], p[2]};
}

// The frame rows (16..23 above, 152..159 below) inside the box use only the game's own frame colours.
inline bool frame_exact(const pce::VideoFrame& low, int left, int right) {
    static constexpr std::array<Rgb, 6> colours{{{0xFF, 0xFF, 0x6D}, {0xFF, 0xB6, 0x00}, {0x91, 0x48, 0x00},
                                                 {0x48, 0x00, 0x00}, {0x24, 0x48, 0x24}, {0, 0, 0}}};
    unsigned gold = 0;
    for (unsigned line : {16u, 17u, 18u, 19u, 20u, 21u, 22u, 23u, 152u, 153u, 154u, 155u, 156u, 157u, 158u, 159u})
        for (int x = left; x < right; ++x) {
            const auto c = pixel(low, unsigned(x), line);
            bool known = false;
            for (const auto& k : colours) known |= c == k;
            if (!known) return false;
            gold += c == colours[1];
        }
    if (gold * 8 <= unsigned(right - left)) return false;   // a real frame, not a black band
    // The HD frame is thicker than the original (the same art scale on all sides), growing outward into the
    // black rows above (8..15) and below (160..166) the frame, so those must hold nothing.
    for (unsigned line : {8u, 9u, 10u, 11u, 12u, 13u, 14u, 15u, 160u, 161u, 162u, 163u, 164u, 165u, 166u})
        for (int x = left; x < right; ++x)
            if (pixel(low, unsigned(x), line) != Rgb{0, 0, 0}) return false;
    return true;
}

// A frame box shown before: its rows still lit (at least 80%, whatever their colours this frame) and the black rows
// the HD frame grows into still black (at least 90%).
inline bool frame_still_there(const pce::VideoFrame& low, int left, int right) {
    unsigned lit = 0, dark = 0, n = 0, m = 0;
    for (unsigned line : {16u, 17u, 18u, 19u, 20u, 21u, 22u, 23u, 152u, 153u, 154u, 155u, 156u, 157u, 158u, 159u})
        for (int x = left; x < right; ++x, ++n) lit += pixel(low, unsigned(x), line) != Rgb{0, 0, 0};
    for (unsigned line : {8u, 9u, 10u, 11u, 12u, 13u, 14u, 15u, 160u, 161u, 162u, 163u, 164u, 165u, 166u})
        for (int x = left; x < right; ++x, ++m) dark += pixel(low, unsigned(x), line) == Rgb{0, 0, 0};
    return lit * 10 >= n * 8 && dark * 10 >= m * 9;
}

// Status-area geometry in guest coordinates (the HUD row is the guest row centred in the output).
struct Cell { unsigned col; unsigned tile; };
struct Hud {
    unsigned player_top = 0, enemy_top = 0, digit_top = 0;    // first guest line of each 8-line tile row
    std::array<int, 3 + 5 + 3 + 5> digits{};                  // HP(3) EXP(5) RING(3) GOLD(5), -1 = blank
};

// One 8-line tile row at guest line `line`: confirm uniform scroll, then check each listed cell (label tiles
// fixed, digit tiles 0x150..0x159 or blank 0x130) against the guest pixels, decoded through the latched palette.
inline std::optional<unsigned> tile_row(const pce::FrameVideoState& s, unsigned line) {
    const unsigned y = s.line_scroll_y[line] & 511u;
    const unsigned top = line - (y & 7u);
    for (unsigned i = 0; i < 8; ++i)
        if (s.line_scroll_x[top + i] != 0 || (s.line_scroll_y[top + i] & 511u) != (y & ~7u) + i) return std::nullopt;
    return top;
}

inline bool cell_exact(const pce::FrameVideoState& s, const pce::VideoFrame& guest, unsigned top, unsigned col, unsigned& tile) {
    const unsigned row = (s.line_scroll_y[top] & 511u) >> 3;
    const auto entry = s.vram[(row & 63u) * 64 + col];
    tile = entry & 0x7FFu;
    const unsigned pal = entry >> 12;
    for (unsigned y = 0; y < 8; ++y) {
        const auto w0 = s.vram[tile * 16 + y], w1 = s.vram[tile * 16 + 8 + y];
        for (unsigned x = 0; x < 8; ++x) {
            const unsigned b = 7 - x;
            const unsigned index = ((w0 >> b) & 1u) | ((w0 >> (8 + b)) & 1u) << 1 | ((w1 >> b) & 1u) << 2 | ((w1 >> (8 + b)) & 1u) << 3;
            const auto c = pce::vce_rgb(s.palette[index ? pal * 16 + index : 0], s.vce_control);
            if (pixel(guest, col * 8 + x, top + y) != Rgb{c[0], c[1], c[2]}) return false;
        }
    }
    return true;
}

inline std::optional<Hud> read_hud(const pce::FrameVideoState& s, const pce::VideoFrame& guest) {
    Hud hud;
    const auto player = tile_row(s, 171), enemy = tile_row(s, 187), digits = tile_row(s, 203);
    if (!player || !enemy || !digits) return std::nullopt;
    hud.player_top = *player; hud.enemy_top = *enemy; hud.digit_top = *digits;
    if (hud.player_top < 1 || hud.digit_top + 8 > guest_height) return std::nullopt;
    unsigned tile = 0;
    auto label = [&](unsigned top, unsigned col, unsigned first, unsigned count) {
        for (unsigned i = 0; i < count; ++i)
            if (!cell_exact(s, guest, top, col + i, tile) || tile != first + i) return false;
        return true;
    };
    if (!label(hud.player_top, 0, 0x132, 5) || !label(hud.enemy_top, 0, 0x137, 5)) return std::nullopt;
    if (!cell_exact(s, guest, hud.digit_top, 0, tile) || tile != 0x147 || !cell_exact(s, guest, hud.digit_top, 1, tile) || tile != 0x149)
        return std::nullopt;
    if (!label(hud.digit_top, 7, 0x144, 3) || !label(hud.digit_top, 17, 0x13C, 4) || !label(hud.digit_top, 26, 0x140, 4))
        return std::nullopt;
    static constexpr std::array<unsigned, 16> cols{3, 4, 5, 11, 12, 13, 14, 15, 22, 23, 24, 31, 32, 33, 34, 35};
    for (std::size_t i = 0; i < cols.size(); ++i) {
        if (!cell_exact(s, guest, hud.digit_top, cols[i], tile)) return std::nullopt;
        if (tile >= 0x150 && tile <= 0x159) hud.digits[i] = int(tile - 0x150);
        else if (tile == 0x130) hud.digits[i] = -1;
        else return std::nullopt;
    }
    // Bar outlines: the white line above each bar must be fully lit (a fading or dimmed HUD keeps its pixels).
    for (unsigned top : {hud.player_top, hud.enemy_top}) {
        unsigned white = 0;
        for (unsigned x = 0; x < guest_width; ++x) white += pixel(guest, x, top - 1) == Rgb{255, 255, 255};
        if (white < 200) return std::nullopt;
    }
    return hud;
}

inline Rgb mix(Rgb a, Rgb b, float t) {
    return {std::uint8_t(a[0] + (b[0] - a[0]) * t + 0.5f), std::uint8_t(a[1] + (b[1] - a[1]) * t + 0.5f), std::uint8_t(a[2] + (b[2] - a[2]) * t + 0.5f)};
}

// One bar: outline lines at guest top-1 and top+8, x 47..287; the fill is whatever the guest shows on the bar's
// middle line (its last lit, non-white column and its colour).
inline void draw_bar(Canvas& hd, const pce::VideoFrame& guest, unsigned top, int ox, int dy) {
    const int x0 = ox + 47 * int(scale), x1 = ox + 288 * int(scale) - 2;
    const int y0 = int(top - 1) * int(scale) + dy, y1 = int(top + 9) * int(scale) + dy;
    hd.rect(x0, y0, x1, y1, {0x91, 0x48, 0x00});
    hd.rect(x0 + 2, y0 + 2, x1 - 2, y1 - 2, {0xFF, 0xB6, 0x00});
    hd.rect(x0 + 4, y0 + 4, x1 - 4, y1 - 4, {14, 12, 20});
    const unsigned mid = top + 3;
    int last = -1; Rgb colour{};
    for (unsigned x = 48; x < 287; ++x) {
        const auto c = pixel(guest, x, mid);
        if (c != Rgb{0, 0, 0} && c != Rgb{255, 255, 255}) { if (last < 0) colour = c; last = int(x); }
    }
    if (last < 0) return;
    const int fx = ox + (last + 1) * int(scale);
    const Rgb light = mix(colour, {255, 255, 255}, 0.35f), dark = mix(colour, {0, 0, 0}, 0.35f);
    for (int y = y0 + 6; y < y1 - 6; ++y) {
        const float t = float(y - (y0 + 6)) / float(y1 - y0 - 12);
        hd.rect(x0 + 6, y, fx, y + 1, mix(light, dark, t));
    }
    hd.rect(x0 + 8, y0 + 9, fx - 2, y0 + 11, mix(light, {255, 255, 255}, 0.6f));
}

// Quarter-pixel in-between (display-paced presents). `full` and `world` are the same 4x image with and without Adol,
// both drawn with the camera at a whole guest pixel; `layer` is world's per-pixel layer at guest size (ys3::Output:
// 0 foreground cells and world sprites, 1 layer B, 2 strip). Inside the playfield rectangle [x0,x1)×[y0,y1) every
// layer moves left by its own remaining quarters (q[0] foreground, q[1] layer B, q[2] strip): a pixel shows the
// foreground found q[0] HD pixels to its right, else the plane found its own distance to the right, else (a sliver
// a foreground edge uncovers, at most 3 HD pixels) the world pixel already there. Adol's pixels (where the two
// images differ) are then laid over it, moved by his own remaining quarters (fx, fy). Outside the rectangle the
// image is `full` unchanged.
inline void quarter_merge(pce::VideoFrame& image, const pce::VideoFrame& world, const std::vector<std::uint8_t>& layer,
                          unsigned layer_width, int x0, int x1, int y0, int y1, const std::array<int, 3>& q, int fx, int fy) {
    // In place: `image` is `full` on entry and the merged frame on return (no full-size copy).
    static_assert(scale == 4, "layer lookups use >> 2");
    if (image.width != world.width || image.height != world.height || x1 - x0 <= 4 || layer.size() != std::size_t(layer_width) * guest_height) return;
    const std::size_t stride = std::size_t(image.width) * 3;
    // Adol's pixels first (where full and world differ), before the region is overwritten.
    struct Pixel { int x, y; std::uint8_t c[3]; };
    static std::vector<Pixel> adol;
    adol.clear();
    for (int y = y0; y < y1; ++y) {
        const std::uint8_t* a = &image.rgb[std::size_t(y) * stride];
        const std::uint8_t* b = &world.rgb[std::size_t(y) * stride];
        if (!std::memcmp(a + 3 * x0, b + 3 * x0, std::size_t(x1 - x0) * 3)) continue;
        for (int x = x0; x < x1; ++x)
            if (a[3 * x] != b[3 * x] || a[3 * x + 1] != b[3 * x + 1] || a[3 * x + 2] != b[3 * x + 2])
                adol.push_back({x, y, {a[3 * x], a[3 * x + 1], a[3 * x + 2]}});
    }
    for (int y = y0; y < y1; ++y) {
        const std::uint8_t* cls = &layer[std::size_t(y >> 2) * layer_width];
        const std::uint8_t* src = &world.rgb[std::size_t(y) * stride];
        std::uint8_t* dst = &image.rgb[std::size_t(y) * stride];
        for (int x = x0; x < x1; ++x) {
            int from = std::clamp(x + q[0], x0, x1 - 1);
            if (cls[from >> 2] != 0) {
                const int b = std::clamp(x + q[1], x0, x1 - 1), s = std::clamp(x + q[2], x0, x1 - 1);
                from = cls[b >> 2] == 1 ? b : cls[s >> 2] == 2 ? s : x;
            }
            std::memcpy(dst + 3 * x, src + 3 * from, 3);
        }
    }
    for (const auto& p : adol) {
        const int dx = p.x + fx, dy = p.y + fy;
        if (dx >= x0 && dx < x1 && dy >= y0 && dy < y1) std::memcpy(&image.rgb[std::size_t(dy) * stride + std::size_t(dx) * 3], p.c, 3);
    }
}
// Build the 4x frame from the published low-resolution frame. `box_left/right` is the gold frame box.
// `playfield_only` (the in-between renderer's image without Adol): only the playfield rows are scaled; no frame art
// or status area, since quarter_merge reads nothing else from it.
inline void enhance(const Art& art, unsigned dedither, const pce::FrameVideoState& s, const pce::VideoFrame& guest, int box_left, int box_right,
                    pce::VideoFrame& output, bool playfield_only = false) {
    // Display-paced presents call this for every new and every in-between image (about 135 a second at 75 Hz),
    // so everything that does not change between frames is drawn once and copied: the frame art per box, the
    // status panel per width. Rows of the 4x upscale are built once and copied down.
    // The frame test reads the published frame as it arrived: below, `output` is overwritten in place by the 4x
    // upscale (and `low` may be dedithered, which blends the frame's colours), so testing either afterwards failed on
    // every game frame and the HD frame never replaced the original one (owner playtest B127; the menu, which draws
    // its frame without this test, showed the HD frame).
    // Held while the frame stays: one inexact frame (a hit flash, a sprite over the frame rows) used to drop the HD
    // frame for that frame only, and the thinner original frame showing for a frame shook the whole picture (owner
    // playtest B128: "every time I hit an enemy the entire UI bounces"). Once the exact test passed for this box, the
    // HD frame stays while the frame rows are still lit and the rows outside them still black.
    static struct { bool on = false; int left = 0, right = 0; } held_frame;
    bool frame_ok = false;
    if (!playfield_only && box_right - box_left >= 64) {
        if (frame_exact(output, box_left, box_right)) { held_frame = {true, box_left, box_right}; frame_ok = true; }
        else if (held_frame.on && held_frame.left == box_left && held_frame.right == box_right && frame_still_there(output, box_left, box_right))
            frame_ok = true;
        else held_frame.on = false;
    }
    const pce::VideoFrame low = dedither ? pce::dedither(output, dedither) : output;
    const unsigned W = low.width * scale, H = low.height * scale;
    // Drawn straight into the output (the host keeps its buffers between frames, so this does not reallocate).
    auto& rgb = output.rgb;
    rgb.resize(std::size_t(W) * H * 3);
    for (unsigned y = playfield_only ? 24u : 0u; y < (playfield_only ? 151u : low.height); ++y) {
        const auto* src = &low.rgb[std::size_t(y) * low.width * 3];
        auto* first = &rgb[std::size_t(y) * scale * W * 3];
        for (unsigned x = 0; x < low.width; ++x)
            for (unsigned k = 0; k < scale; ++k) std::memcpy(first + 3 * (x * scale + k), src + 3 * x, 3);
        for (unsigned k = 1; k < scale; ++k) std::memcpy(first + std::size_t(k) * W * 3, first, std::size_t(W) * 3);
    }
    if (playfield_only) { output.width = W; output.height = H; return; }
    Canvas hd{W, H, rgb};
    auto find = [&](const char* name) -> const Image* {
        const auto it = art.images.find(name);
        return it == art.images.end() ? nullptr : &it->second;
    };
    const int S = int(scale);

    // Gold frame from the pack's art (when present and the guest shows the untouched frame). The original is 8 px
    // tall above and below and 16 px wide at the sides; the HD frame is 16 guest px (64) on every side so both
    // strips use one art scale: the top band grows up into lines 8..15, the bottom band down into 160..166 (15
    // lines, the band squeezed 64 -> 60), the sides keep their place. The playfield is never covered.
    const auto* band = find("band"); const auto* side = find("side");
    if (band && side && band->h == 64 && side->w == 64 && frame_ok) {
        const int L = box_left * S, R = box_right * S, top = 8 * S, bottom = 167 * S, T = 16 * S;
        static struct { const Art* art = nullptr; unsigned W = 0; int L = 0, R = 0; std::vector<std::uint8_t> rgb; } cache;
        if (cache.art != &art || cache.W != W || cache.L != L || cache.R != R) {   // draw the art once per box
            cache.rgb.assign(std::size_t(W) * H * 3, 0);
            Canvas c{W, H, cache.rgb};
            c.frame(*band, *side, L, R, top, bottom, T, 15 * S);
            cache.art = &art; cache.W = W; cache.L = L; cache.R = R;
        }
        // The art is opaque, so the frame is exactly its spans: full rows in the bands, two side spans between.
        for (int y = top; y < bottom; ++y) {
            const std::size_t row = std::size_t(y) * W * 3;
            if (y < top + T || y >= bottom - 15 * S)
                std::memcpy(&rgb[row + std::size_t(L) * 3], &cache.rgb[row + std::size_t(L) * 3], std::size_t(R - L) * 3);
            else {
                std::memcpy(&rgb[row + std::size_t(L) * 3], &cache.rgb[row + std::size_t(L) * 3], std::size_t(T) * 3);
                std::memcpy(&rgb[row + std::size_t(R - T) * 3], &cache.rgb[row + std::size_t(R - T) * 3], std::size_t(T) * 3);
            }
        }
    }

    // Status area. A reading that fails for a moment (a flash while hitting an enemy) keeps the last one for up to 30
    // images (about a quarter second at 75 Hz with in-between images): dropping to the original status rows, which sit
    // 12 px higher in another font, for a frame made the bottom UI jump (owner playtest B128). Bars are read live.
    static std::optional<Hud> held_hud;
    static unsigned hud_misses = 0;
    auto hud = read_hud(s, guest);
    if (hud) { held_hud = hud; hud_misses = 0; }
    else if (held_hud && ++hud_misses <= 30) hud = held_hud;
    else held_hud.reset();
    if (hud) {
        const int ox = int(low.width - guest_width) / 2 * S;
        // The HD frame's bottom band reaches line 166, so the status area starts at line 167 and its rows move
        // down by dy (the redrawn status area is free to; only its contents must match the game).
        const int dy = 12, top = int(hud->player_top - 1) * S, bottom = int(hud->digit_top + 12) * S + dy;
        static struct { const Art* art = nullptr; unsigned W = 0; int top = 0, bottom = 0; std::vector<std::uint8_t> rgb; } panel_cache;
        if (panel_cache.art != &art || panel_cache.W != W || panel_cache.top != top || panel_cache.bottom != bottom) {
            panel_cache.rgb.assign(std::size_t(W) * H * 3, 0);
            Canvas c{W, H, panel_cache.rgb};
            if (const auto* panel = find("panel")) c.tile(*panel, 0, int(W), top, bottom, 0, 0);
            else c.rect(0, top, int(W), bottom, {8, 8, 14});
            c.rect(0, top, int(W), top + 2, {0xFF, 0xB6, 0x00});
            panel_cache.art = &art; panel_cache.W = W; panel_cache.top = top; panel_cache.bottom = bottom;
        }
        const std::size_t first = std::size_t(top) * W * 3, last = std::size_t(std::min(bottom, int(H))) * W * 3;
        std::memcpy(&rgb[first], &panel_cache.rgb[first], last - first);
        draw_bar(hd, guest, hud->player_top, ox, dy);
        draw_bar(hd, guest, hud->enemy_top, ox, dy);
        auto text = [&](const char* name, unsigned col, unsigned line) {
            if (const auto* img = find(name)) hd.draw(*img, ox + int(col * 8) * S, int(line) * S + 16 + dy - int(img->h) / 2);
        };
        text("label_player", 0, hud->player_top); text("label_enemy", 0, hud->enemy_top);
        text("label_hp", 0, hud->digit_top); text("label_exp", 7, hud->digit_top);
        text("label_ring", 17, hud->digit_top); text("label_gold", 26, hud->digit_top);
        static constexpr std::array<unsigned, 16> cols{3, 4, 5, 11, 12, 13, 14, 15, 22, 23, 24, 31, 32, 33, 34, 35};
        for (std::size_t i = 0; i < cols.size(); ++i)
            if (hud->digits[i] >= 0) {
                const std::string name = "digit" + std::to_string(hud->digits[i]);
                text(name.c_str(), cols[i], hud->digit_top);
            }
    }
    output.width = W; output.height = H;
}
}   // namespace ys3hd
