// Ys III wide view: game-specific scene rules for the port renderer (authored; contains no game data).
//
// Everything is read at run time from guest RAM (room planes, BAT bases, flag/strip tables, camera)
// and from the frame-latched video state (VRAM tiles, VCE palette, SAT, per-line scroll). The original
// 256-px playfield is redrawn from the BAT the game actually displayed, then compared byte for byte
// with the completed guest frame; any difference publishes the guest frame instead.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <optional>
#include <unordered_map>
#include <vector>

namespace ys3 {
constexpr unsigned guest_width = 288, guest_height = 240;
constexpr unsigned play_top = 24, play_bottom = 151;   // line 151 already uses the HUD scroll
constexpr unsigned edge = 16;                          // guest border columns (sprites) on each side
constexpr std::uint32_t wram = 0x1F0000, plane_a = 0x10E000, plane_b = 0x10F000, area_file = 0x106000;
constexpr std::uint32_t code_81 = 0x102000;   // bank $81 (logical $6000): the room builder and its tables

struct Video {
    const std::uint16_t* vram;       // 32768 words
    const std::uint16_t* palette;    // 512 GRB9 entries
    const std::uint16_t* satb;       // 256 words: the sprite table the displayed frame used (see displayed_satb)
    const std::uint16_t* scroll_x;   // per raster line
    const std::uint16_t* scroll_y;
};

// Toolkits before #117 latched the SAT after the end-of-frame SATB DMA, i.e. the next frame's sprites; the
// harness still uses this for captures from those builds.
// Ys III double-buffers its SATB in VRAM ($0E00/$0F00) and points R19 at the next page before that DMA, so the
// displayed frame's table is the other page, still intact in the latched VRAM. Measured on real frames: 100%.
inline std::array<std::uint16_t, 256> displayed_satb(const std::uint16_t* vram, std::uint16_t r19) {
    std::array<std::uint16_t, 256> sat{};
    const unsigned page = (r19 ^ 0x100u) & 0x7FFFu;
    for (unsigned i = 0; i < 256; ++i) sat[i] = vram[(page + i) & 0x7FFF];
    return sat;
}

struct Room {
    int cam_x = 0, cam_y = 0;
    std::uint8_t f24 = 0, f54 = 0, f55 = 0;
    unsigned stride = 0, rows = 0, mask = 0;
    std::array<std::uint16_t, 3> tiles{};
    std::array<std::uint8_t, 128> flag{};
    std::array<std::uint8_t, 2048> strip{};   // 16 rows of 32, plus the pages the $24 strip modes step into
    std::vector<std::uint8_t> a, b;
    int b_tail = 128;   // half-speed layer: period of its last columns, repeated past column 127 (read_room)
    int b_head = 128;   // and of its first columns, repeated before column 0
    int right = 0, bottom = 0;
    int tx_ref = 0;    // tile camera of the displayed window (parallax origin)
    int ctr = 0;       // $37B5 animation counter as read; ctr_ref is the value the displayed window was built with
    int ctr_ref = 0;
    // $55 bit6: layer-A cells take palette 14, or palette 0 inside a per-row column window ($6ED3/$6EF4)
    // that is active only while $2D67 == 5. Window start = the builder's own operand at $6ED9 + table $6EFD.
    bool dim = false, spot = false;
    int spot_base = 0;
    std::array<std::uint8_t, 32> spot_table{};
    std::uint16_t a_palette(int brow, int screen_col) const {
        if (!dim) return 0;
        if (spot) {
            const int x0 = spot_base + spot_table[2 * brow], x1 = x0 + spot_table[2 * brow + 1];
            if (screen_col >= x0 && screen_col < x1) return 0;
        }
        return 0xE000;
    }

    // Layer-B byte offset for window row brow at window column screen_col ($6D70: base + ((screen + add) & mask)).
    unsigned b_offset(int brow, int screen_col) const {
        const int tl = tx_ref & 0xFF, c = ctr_ref & 0xFF;
        int base = 0, add = 0, wrap = 0x1F;
        if (f24 & 0x20) { base = 32 * (c & 3); add = tl >> 1; }
        else if (f24 & 0x02) { add = c >> 1; wrap = 0x7F; }
        else if (f24 & 0x40) { base = (tl & 1) ? 0 : 0x20; add = tl >> 1; }
        else if (f54 & 0x10) {   // half-speed parallax over a 128-column layer
            // The tile as a signed number: at a room's west end the window starts at tile -2 (byte 254), where the
            // game's (254 >> 1) + 1 wraps to column 0. Read as 254, the window's own column 31 looked like a column
            // past the layer's end and took the tail rule below: 851 playfield pixels unlike the original on every
            // west-end frame, which then showed the original's middle against the model's sides (owner playtest B128:
            // the left side fading in and out on the plain and in Redmont).
            int k = (tx_ref >> 1) + 1 + screen_col;
            // Short of a room's east end the wide view shows the last room columns, which at half speed need layer
            // columns past 127 that the game never draws (its own window, columns 0..30, stops at 126 or 127).
            // Wrapping showed the layer's start there (the slanted west wall in Redmont); repeat its last stretch.
            if (screen_col > 30 && k >= 128) k = 128 - b_tail + (k - 128) % b_tail;
            // Near the west end the view needs columns before the layer's first one; wrapping showed its last columns
            // (the plain's brown wall art beside the sky). Repeat its first stretch instead.
            else if (screen_col < 0 && k < 0) k = (k % b_head + b_head) % b_head;
            return unsigned(brow * 0x100 + (k % 128 + 128) % 128) & 0xFFF;
        }
        else if (f24 & 0x04) { add = c >> 1; }
        else if (f54 & 0x20) { base = 32 * (c & 3); }
        else if (f54 & 0x40) { base = 32 * (c & 7); }
        else if (f54 & 0x08) { add = c; }
        return unsigned(brow * 0x100 + base + ((screen_col + add) & wrap)) & 0xFFF;
    }
    // Strip byte offset ($6E26: page step and column add, then & $1F).
    unsigned strip_offset(int brow, int screen_col) const {
        const int tl = tx_ref & 0xFF;
        int page = 0, add = 0;
        if (f24 & 0x08) { page = (tl & 1) ? 0 : 2; add = tl >> 1; }
        else if (f24 & 0x40) { page = 6 - 2 * (tl & 3); add = tl >> 1; }
        else if (f54 & 0x04) { add = ctr_ref & 0xFF; }
        return unsigned(page * 0x100 + 32 * brow + ((screen_col + add) & 0x1F)) & 0x7FF;
    }

    // Screen-locked planes (no camera or counter term in b_offset / strip_offset): a 32-column picture fixed to the
    // game's window. The wider view needs more of it than the 32 columns exist; repeating it showed a hard seam at both
    // edges of the original picture (the plain's clouds), so columns outside 0..31 mirror it instead.
    bool b_locked() const {
        if (f24 & (0x20 | 0x02 | 0x40 | 0x04)) return false;
        return !(f54 & (0x10 | 0x08));
    }
    bool s_locked() const { return !(f24 & (0x08 | 0x40)) && !(f54 & 0x04); }
    // Smooth scrolling: is map cell (col,row) a foreground (layer A) cell, i.e. not one that shows the planes behind?
    bool a_cell(int col, int row) const {
        const auto cell = a[unsigned(row * int(stride) + col) & mask] & 0x7F;
        return !(flag[cell] & 0x80) || (f55 & 0x30) == 0x10;
    }
    // The plane behind a flagged cell: layer B at window column sc_b, or the strip at sc_s when B is empty there
    // (or the room shows only the strip). `strip_out` says which one the word came from.
    std::uint16_t under(int row, int top_row, int sc_b, int sc_s, bool& strip_out) const {
        const auto sel = f55 & 0x30;
        const int brow = ((row - top_row) % 16 + 16) % 16;
        const std::uint8_t v = (f55 & 2) ? 0 : b[b_offset(brow, sc_b)];
        strip_out = sel == 0x30 || (v == 0 && sel == 0x20);
        if (strip_out) return std::uint16_t(0x2000 + tiles[2] + strip[strip_offset(brow, sc_s)]);
        return std::uint16_t(0x1000 + tiles[1] + v);
    }
    // How far (px) layer B and the strip should be sampled from their coarse place when the foreground is drawn
    // d px past the coarse camera (d = the game's camera - the drawn window). Measured on real scrolls: the game
    // steps the foreground 8 px per tile; half-speed planes step 4 px (pre-shifted pages) or 8 px every 2 tiles
    // (add = tile >> 1); other modes are screen-locked or counter-driven (0).
    // Each plane's speed as a share of the camera's, in eighths (8 = moves with the foreground): what plane_shift
    // implements, for the quarter-pixel remainder of an in-between frame.
    std::pair<int, int> plane_rates() const {
        int rb = 0, rs = 0;
        if (f24 & 0x20) rb = 4;
        else if (f24 & 0x02) rb = 0;
        else if (f24 & 0x40) rb = 4;
        else if (f54 & 0x10) rb = 4;
        if (f24 & 0x08) rs = 4;
        else if (f24 & 0x40) rs = 4;
        return {rb, rs};
    }
    std::pair<int, int> plane_shift(int d) const {
        const int tl = tx_ref & 0xFF;
        int sb = 0, ss = 0;
        if (f24 & 0x20) sb = 4 * (tl & 1) + d / 2;
        else if (f24 & 0x02) sb = 0;
        else if (f24 & 0x40) sb = d / 2;
        else if (f54 & 0x10) sb = 4 * (tl & 1) + d / 2;
        if (f24 & 0x08) ss = d / 2;
        else if (f24 & 0x40) ss = d / 2;
        return {sb, ss};
    }

    // BAT word the game would write for map cell (col,row) at window column screen_col ($6CD8 rule).
    std::uint16_t bat(int col, int row, int screen_col, int top_row) const {
        const auto cell = a[unsigned(row * int(stride) + col) & mask] & 0x7F;
        const auto sel = f55 & 0x30;
        const int brow = ((row - top_row) % 16 + 16) % 16;
        if (!(flag[cell] & 0x80) || sel == 0x10) return std::uint16_t(a_palette(brow, screen_col) | (tiles[0] + cell));
        const std::uint8_t v = (f55 & 2) ? 0 : b[b_offset(brow, screen_col)];
        if (sel == 0x30 || (v == 0 && sel == 0x20))
            return std::uint16_t(0x2000 + tiles[2] + strip[strip_offset(brow, screen_col)]);
        return std::uint16_t(0x1000 + tiles[1] + v);
    }
};

template <class Peek> std::optional<Room> read_room(Peek&& peek) {
    std::optional<std::uint8_t> fail;
    auto w8 = [&](std::uint32_t at) -> int { auto v = peek(wram + at); if (!v) fail = 1; return v.value_or(0); };
    auto w16 = [&](std::uint32_t at) { return w8(at) | w8(at + 1) << 8; };
    auto s16 = [&](std::uint32_t at) { const int v = w16(at); return v & 0x8000 ? v - 0x10000 : v; };
    Room r;
    r.cam_x = s16(0xD0C); r.cam_y = s16(0xD0E);
    r.f24 = std::uint8_t(w8(0x24)); r.f54 = std::uint8_t(w8(0x54)); r.f55 = std::uint8_t(w8(0x55));
    r.ctr = r.ctr_ref = w8(0x17B5);
    if (r.f55 & 0x40) {
        r.dim = true;
        r.spot = w8(0xD67) == 5;
        auto code = [&](std::uint32_t at) { auto v = peek(code_81 + at); if (!v) fail = 1; return int(v.value_or(0)); };
        if (code(0xED8) != 0xA9) return std::nullopt;   // not the builder we decoded
        r.spot_base = code(0xED9);
        for (unsigned i = 0; i < 32; ++i) r.spot_table[i] = std::uint8_t(code(0xEFD + i));
    }
    r.stride = r.f55 & 2 ? 0x80 : r.f55 & 1 ? 0x40 : 0x100;
    r.rows = r.f55 & 3 ? 64 : 16;
    r.mask = r.stride * r.rows - 1;
    for (unsigned i = 0; i < 3; ++i) r.tiles[i] = std::uint16_t(w16(0x66 + 4 * i));
    const int flag_ptr = w16(0x59), strip_ptr = w16(0xD2F);
    // A room in strip mode $10 (every cell drawn from layer A) has no strip: pointer $FFFF.
    const bool no_strip = strip_ptr == 0xFFFF && (r.f55 & 0x30) == 0x10;
    if (flag_ptr < 0x8000 || flag_ptr >= 0xBF80 || (!no_strip && (strip_ptr < 0x8000 || strip_ptr >= 0xC000))) return std::nullopt;
    auto bytes = [&](std::uint32_t at, auto& out) {
        for (std::size_t i = 0; i < out.size(); ++i) { auto v = peek(at + std::uint32_t(i)); if (!v) fail = 1; out[i] = v.value_or(0); }
    };
    bytes(area_file + std::uint32_t(flag_ptr - 0x8000), r.flag);
    if (!no_strip) bytes(area_file + std::uint32_t(strip_ptr - 0x8000), r.strip);
    r.a.resize(r.mask + 1); bytes(plane_a, r.a);
    r.b.resize(0x1000); bytes(plane_b, r.b);
    if (r.f54 & 0x10) {   // the period (2..24 columns) that best repeats the layer's last 16 columns, byte by byte
        int best = 1 << 30;
        for (int p = 2; p <= 24; ++p) {
            int miss = 0;
            for (int i = 112; i < 128; ++i)
                for (int row = 0; row < 16; ++row) miss += r.b[unsigned(row * 0x100 + i)] != r.b[unsigned(row * 0x100 + i - p)];
            if (miss < best) { best = miss; r.b_tail = p; }
        }
        best = 1 << 30;
        for (int p = 2; p <= 24; ++p) {   // the same for its first 16 columns
            int miss = 0;
            for (int i = 0; i < 16; ++i)
                for (int row = 0; row < 16; ++row) miss += r.b[unsigned(row * 0x100 + i)] != r.b[unsigned(row * 0x100 + i + p)];
            if (miss < best) { best = miss; r.b_head = p; }
        }
    }
    r.right = std::min(int(w8(0xD33) + 1) * 128, int(r.stride) * 8);
    r.bottom = std::min(int(w8(0xD34)) * 128, int(r.rows) * 8);
    if (fail || r.right <= 0 || r.bottom <= 0) return std::nullopt;
    return r;
}

inline unsigned bg_index(const std::uint16_t* vram, std::uint16_t word, unsigned px, unsigned py) {
    const unsigned base = (word & 0x7FFu) * 16;
    const unsigned w01 = vram[base + py], w23 = vram[base + 8 + py], bit = 7 - px;
    const unsigned ci = (w01 >> bit & 1) | (w01 >> (bit + 8) & 1) << 1 | (w23 >> bit & 1) << 2 | (w23 >> (bit + 8) & 1) << 3;
    return ci ? ((word >> 12) * 16 + ci) : 0;
}

// The gold frame's post sprites: palette 15, one 16-px cell wide (measured: x 0 and 272, 64 px tall, every room).
constexpr bool is_post(unsigned attr, int w) { return (attr & 15) == 15 && w == 16; }

struct SpriteLayer {   // one candidate per pixel, SAT index 0 on top
    unsigned width = 0;
    std::vector<std::uint16_t> index;  // 0 or 256+pal*16+ci
    std::vector<std::uint8_t> front;
};

// One sprite cell group drawn into a layer at output x = place + x (guest lines y..), clipped to [clip_left, clip_right).
inline void draw_sprite(SpriteLayer& layer, const Video& v, int x, int y, std::uint16_t pattern, std::uint16_t attr, int place,
                        int clip_left, int clip_right) {
    const unsigned cgx = attr >> 8 & 1, cgy = attr >> 12 & 3;
    const int w = 16 * int(cgx + 1), h = 16 * (cgy == 0 ? 1 : cgy == 1 ? 2 : 4);
    unsigned p = pattern >> 1 & 0x3FF;
    if (cgx) p &= ~1u;
    if (cgy == 1) p &= ~2u;
    if (cgy >= 2) p &= ~6u;
    for (int sy = 0; sy < h; ++sy) {
        const int line = y + sy;
        if (line < int(play_top) || line >= int(play_bottom)) continue;
        const int fy = attr & 0x8000 ? h - 1 - sy : sy;
        for (int sx = 0; sx < w; ++sx) {
            const int ox = place + x + sx;
            if (ox < clip_left || ox >= clip_right) continue;
            const int fx = attr & 0x800 ? w - 1 - sx : sx;
            const unsigned cell = p + unsigned(fx >> 4) + unsigned(fy >> 4) * 2, a = cell * 64 + unsigned(fy & 15), bit = 15 - unsigned(fx & 15);
            const unsigned ci = (v.vram[a & 0x7FFF] >> bit & 1) | (v.vram[(a + 16) & 0x7FFF] >> bit & 1) << 1 |
                                (v.vram[(a + 32) & 0x7FFF] >> bit & 1) << 2 | (v.vram[(a + 48) & 0x7FFF] >> bit & 1) << 3;
            if (!ci) continue;
            const auto at = unsigned(line) * layer.width + unsigned(ox);
            layer.index[at] = std::uint16_t(256 + (attr & 15) * 16 + ci);
            layer.front[at] = attr & 0x80 ? 1 : 0;
        }
    }
}

// Scenery built from sprites (the bridge gate's pillars and railing). The game keeps sprites in the SAT only while
// they are inside its own window, so the wider view lost them the moment they scrolled past the original picture's
// edge (owner playtests B127/B128: "the bridge disappears when walking left and right"). A sprite seen at one world
// place for 3 game frames running counts as scenery; when it leaves the SAT within 24 px of the window's edge (it
// scrolled out, it was not destroyed) it is kept at that world place and drawn outside the original picture only,
// until the room changes or the game draws it again. Moving sprites (enemies) never qualify: the game does not say
// where they are once off its screen.
struct WorldSprite { int wx = 0, wy = 0; std::uint16_t pattern = 0, attr = 0; int seen = 0, last_sx = 0; std::uint64_t last = 0; bool kept = false; };
struct Scenery {
    std::vector<WorldSprite> items;
    std::uint64_t frame = 0;
    std::uint32_t key = 0;
    int x0 = 0, y0 = 0;
    void update(const Video& v, int world_x0, int world_y0, std::uint32_t room_key) {
        ++frame;
        if (room_key != key || std::abs(world_x0 - x0) > 64 || std::abs(world_y0 - y0) > 64) items.clear();
        key = room_key; x0 = world_x0; y0 = world_y0;
        for (int i = 0; i < 64; ++i) {
            const std::uint16_t* e = v.satb + 4 * i;
            const int y = int(e[0] & 0x3FF) - 64, x = int(e[1] & 0x3FF) - 32;
            const unsigned attr = e[3], cgx = attr >> 8 & 1, cgy = attr >> 12 & 3;
            const int w = 16 * int(cgx + 1), h = 16 * (cgy == 0 ? 1 : cgy == 1 ? 2 : 4);
            if ((attr & 15) == 13 || is_post(attr, w)) continue;
            if (y + h <= int(play_top) || y >= int(play_bottom) || x + w <= 0 || x >= int(guest_width)) continue;
            const int wx = x + world_x0, wy = y - int(play_top) + world_y0;
            auto it = std::find_if(items.begin(), items.end(), [&](const WorldSprite& s) {
                return s.wx == wx && s.wy == wy && s.pattern == e[2] && s.attr == e[3];
            });
            if (it == items.end()) {
                if (items.size() < 256) items.push_back({wx, wy, e[2], e[3], 1, x, frame, false});
            } else if (it->last != frame) {
                it->seen = it->last + 1 == frame || it->kept ? it->seen + 1 : 1;
                it->last = frame; it->last_sx = x; it->kept = false;
            }
        }
        std::erase_if(items, [&](WorldSprite& s) {
            if (s.last == frame) return false;
            const unsigned cgx = s.attr >> 8 & 1;
            const int w = 16 * int(cgx + 1), sx = s.wx - world_x0;
            if (!s.kept) {
                // Gone this frame: keep it only if it was scenery and it went by the window's edge.
                if (s.last + 1 != frame || s.seen < 3) return true;
                const bool by_edge = s.last_sx <= int(edge) + 24 || s.last_sx + w >= int(guest_width - edge) - 24;
                if (!by_edge) return true;
                s.kept = true;
            }
            // Back fully inside the window but not drawn by the game: it is really gone.
            return sx >= int(edge) && sx + w <= int(guest_width - edge);
        });
    }
};

// Sprites in guest screen space placed at output x = shift + screen_x. For wide views (hide_edges)
// the frame-post sprites inside the guest's 16-px border columns go to the frame box edges instead.
// Smooth scrolling (`fine` = px the view is drawn past the coarse camera): the game places Adol (the one sprite
// with palette 13, measured in every captured room) from its fine camera and every other sprite from the coarse
// window, so only Adol moves with the view; the others keep their place in the world.
// `adol` false leaves Adol out (the in-between renderer draws him on his own, at quarter-pixel positions).
inline SpriteLayer sprites(const Video& v, unsigned width, int shift, bool hide_edges, int frame_left, int frame_right, int fine = 0,
                           bool adol = true, const Scenery* scenery = nullptr, int world_x0 = 0, int world_y0 = 0) {
    SpriteLayer layer{width, std::vector<std::uint16_t>(width * guest_height), std::vector<std::uint8_t>(width * guest_height)};
    // Kept scenery first (under every live sprite), only outside the original picture's columns.
    if (scenery)
        for (const auto& s : scenery->items) {
            if (!s.kept) continue;
            const int x = s.wx - world_x0, y = s.wy - world_y0 + int(play_top);
            draw_sprite(layer, v, x, y, s.pattern, s.attr, shift, frame_left, shift + int(edge));
            draw_sprite(layer, v, x, y, s.pattern, s.attr, shift, shift + int(guest_width - edge), frame_right);
        }
    for (int i = 63; i >= 0; --i) {
        const std::uint16_t* e = v.satb + 4 * i;
        const int y = int(e[0] & 0x3FF) - 64, x = int(e[1] & 0x3FF) - 32;
        const unsigned attr = e[3], cgx = attr >> 8 & 1, cgy = attr >> 12 & 3;
        const int w = 16 * int(cgx + 1), h = 16 * (cgy == 0 ? 1 : cgy == 1 ? 2 : 4);
        if (!adol && (attr & 15) == 13) continue;
        // Frame posts (palette 15, 16 px wide, entirely inside the guest's 16-px border columns) move to the frame box
        // edges. Scenery passing through those columns stays in the world: matching by place alone pulled the bridge
        // railing's 16-px pieces to the frame edges as Adol walked (owner playtest B127, bridge before Redmont).
        int place = (attr & 15) == 13 ? shift + fine : shift;
        const bool post = hide_edges && is_post(attr, w);
        if (post && x >= 0 && x + w <= int(edge)) place = frame_left;
        else if (post && x >= int(guest_width - edge) && x + w <= int(guest_width)) place = frame_right - int(guest_width);
        unsigned p = e[2] >> 1 & 0x3FF;
        if (cgx) p &= ~1u;
        if (cgy == 1) p &= ~2u;
        if (cgy >= 2) p &= ~6u;
        for (int sy = 0; sy < h; ++sy) {
            const int line = y + sy;
            if (line < int(play_top) || line >= int(play_bottom)) continue;
            const int fy = attr & 0x8000 ? h - 1 - sy : sy;
            for (int sx = 0; sx < w; ++sx) {
                const int ox = place + x + sx;
                if (ox < 0 || ox >= int(width)) continue;
                const int fx = attr & 0x800 ? w - 1 - sx : sx;
                const unsigned cell = p + unsigned(fx >> 4) + unsigned(fy >> 4) * 2, a = cell * 64 + unsigned(fy & 15), bit = 15 - unsigned(fx & 15);
                const unsigned ci = (v.vram[a & 0x7FFF] >> bit & 1) | (v.vram[(a + 16) & 0x7FFF] >> bit & 1) << 1 |
                                    (v.vram[(a + 32) & 0x7FFF] >> bit & 1) << 2 | (v.vram[(a + 48) & 0x7FFF] >> bit & 1) << 3;
                if (!ci) continue;
                const auto at = unsigned(line) * width + unsigned(ox);
                layer.index[at] = std::uint16_t(256 + (attr & 15) * 16 + ci);
                layer.front[at] = attr & 0x80 ? 1 : 0;
            }
        }
    }
    return layer;
}

// The displayed window: BAT buffer rows and tile camera, matched against the room map.
struct Window { unsigned buffer_row = 0; int tx = 0, ty = 0, world_x0 = 0, world_y0 = 0; unsigned matched = 0; };
constexpr unsigned window_cells = 16 * 31;

inline std::optional<Window> displayed_window(Room& room, const Video& v) {
    const unsigned y = v.scroll_y[play_top] & 0x1FF, x = v.scroll_x[play_top] & 0x3FF;
    if (x >= 16) return std::nullopt;                         // window always starts at BAT column 2
    Window best;
    best.buffer_row = y >> 3 & 63;   // the game shows BAT rows from here (second buffer starts at row 18)
    // The shown buffer was built one logic pass earlier, so the animation counter may be one step behind.
    int best_ctr = room.ctr;
    std::array<unsigned, 25> at{};   // best match per camera position (over the counter candidates)
    for (int dc = 0; dc >= -1; --dc)
        for (int dty = -2; dty <= 2; ++dty)
            for (int dtx = -2; dtx <= 2; ++dtx) {
                const int tx = (room.cam_x >> 3) + dtx, ty = (room.cam_y >> 3) + dty;
                room.tx_ref = tx; room.ctr_ref = room.ctr + dc;
                unsigned ok = 0;
                for (int r = 0; r < 16; ++r)
                    for (int j = 2; j < 33; ++j)
                        ok += room.bat(tx + j, ty + r, j - 2, ty) == v.vram[((best.buffer_row + unsigned(r)) & 63) * 64 + unsigned(j)];
                auto& slot = at[unsigned((dty + 2) * 5 + dtx + 2)];
                slot = std::max(slot, ok);
                if (ok > best.matched) { best.matched = ok; best.tx = tx; best.ty = ty; best_ctr = room.ctr_ref; }
            }
    // Animated scenes (waves, falling light) rewrite a share of cells every pass and often repeat, so no position
    // reaches 85% and neighbours score alike. Then trust the game's own camera: its position must match half the
    // cells and come within 2% of the best. The exact check that follows compares the guest pixels themselves.
    if (best.matched * 100 < window_cells * 85) {
        const unsigned own = at[12];   // d(0,0)
        if (own * 2 < window_cells || (best.matched - own) * 50 > window_cells) return std::nullopt;   // not a room scene we model
        best.matched = own; best.tx = room.cam_x >> 3; best.ty = room.cam_y >> 3;
        // keep best_ctr: the counter that scored best at any position also builds this one
    }
    room.tx_ref = best.tx; room.ctr_ref = best_ctr;
    best.world_x0 = best.tx * 8 + int(x);
    best.world_y0 = best.ty * 8 + int(y & 7);
    return best;
}

// Quarter-pixel in-between frames: how far (in quarter pixels, positive = the content moves left, i.e. a pixel is
// taken from that many quarters to its right) each layer of an image drawn at the whole fine offset `d` must still
// move to show the fine offset d + rest/4. It follows compose exactly: a layer at x shows coarse place
// x + view_left - fine + plane(fine), with view_left = world_x0 + fine - side (clamped at room ends, where the wide
// view stops and the game's window moves inside it) and plane = the layer's share of fine (all of it for the
// foreground, rate/8 for a plane, whole pixels truncated as plane_shift does). Adol sits at window + fine.
struct QuarterShift { std::array<int, 3> layer{}; int adol_x = 0; };
inline QuarterShift quarter_shifts(const Room& room, int world_x0, unsigned width, int d, int rest) {
    const int side = (int(width) - int(guest_width)) / 2;
    const bool clamp = room.right + 2 * int(edge) >= int(width);
    auto view = [&](double f) {
        const double v = world_x0 + f - side;
        return clamp ? std::clamp(v, double(-int(edge)), double(room.right + int(edge) - int(width))) : v;
    };
    const auto [rate_b, rate_s] = room.plane_rates();
    const double real = d + rest / 4.0;
    auto offset = [&](double f, int rate, bool whole) {   // fv - plane(fv) - view_left: the layer's screen offset
        // fv: the camera the view stands for (the game's own fine offset, except at a room end, where the view stops
        // and the planes stop with it; compose draws them from the same camera)
        const double fv = view(f) - world_x0 + side;
        const double plane = rate == 8 ? fv : rate == 0 ? 0.0 : whole ? double(int(std::floor(fv)) / 2) : fv / 2.0;
        return fv - plane - view(f);
    };
    QuarterShift q;
    const int rates[3] = {8, rate_b, rate_s};
    for (int i = 0; i < 3; ++i) q.layer[i] = int(std::lround(4.0 * (offset(d, rates[i], true) - offset(real, rates[i], false))));
    q.adol_x = int(std::lround(4.0 * ((real - view(real)) - (d - view(d)))));
    return q;
}

constexpr std::uint16_t black = 0xFFFF;   // outside the frame box (not a VCE entry)
// layer: per pixel, what drew it (for quarter-pixel in-between frames): 0 foreground cell, world sprite or nothing,
// 1 layer B, 2 strip, 3 Adol.
struct Output { unsigned width = 0; std::vector<std::uint16_t> index; int frame_left = 0, frame_right = 0; std::vector<std::uint8_t> layer; };

// Index image (0..511, VCE entries) of width `width`. Lines outside the playfield are left to the
// caller (bands come from the guest frame). Returns guest x=0's output column via `shift_out`.
// `smooth`: draw the view at the game's own camera instead of the coarse window the game drew (it steps the
// foreground 8 px every 4 frames while its camera and Adol move 2 px every frame). fine = camera - window, which
// is 0 whenever the camera rests, so a still frame is the original picture.
// `camera` (display-paced presents): a camera between this frame's and the next one's, used instead of the frame's own.
inline std::optional<Output> compose(Room& room, const Video& v, unsigned width, int& shift_out, bool exact_only = false,
                                     bool smooth = false, std::optional<int> camera = std::nullopt, bool adol = true,
                                     const Scenery* scenery = nullptr) {
    const auto win = displayed_window(room, v);
    if (!win) return std::nullopt;
    int fine = smooth && !exact_only ? camera.value_or(room.cam_x) - win->world_x0 : 0;
    // Measured: -2..8 at a frame, up to 2 more between frames. Anything else is not the scroll relation we measured:
    // draw the window as the game did.
    if (fine < -16 || fine > 16) fine = 0;
    // Runtime substitutions (animated cells): rule word -> shown word, learned from the window.
    std::unordered_map<std::uint16_t, std::uint16_t> subst;
    for (int r = 0; r < 16; ++r)
        for (int j = 2; j < 33; ++j) {
            const auto rule = room.bat(win->tx + j, win->ty + r, j - 2, win->ty);
            const auto shown = v.vram[((win->buffer_row + unsigned(r)) & 63) * 64 + unsigned(j)];
            if (rule != shown) subst.emplace(rule, shown);
        }
    const int side = (int(width) - int(guest_width)) / 2;
    const int free_left = win->world_x0 + fine - side;
    int view_left = free_left;
    // At a room end the view stops one post-width past the scenery, as the original frame does: the post covers
    // the empty margin, never a column the original shows.
    if (!exact_only && room.right + 2 * int(edge) >= int(width))
        view_left = std::clamp(view_left, -int(edge), room.right + int(edge) - int(width));
    // The planes behind the foreground (layer B, the strip) are drawn for the camera the view stands for. Away from
    // room ends that is the game's own (tile tx, fine offset). At a room end the view stops while the game's camera
    // goes on; planes keyed to the game's camera then slid 8 px with every tile step while the scenery stood still
    // (owner playtest B127: town, bridge and plain backgrounds bouncing even with every setting off).
    const int stop = view_left - free_left;
    const int camera_px = 8 * win->tx + fine + stop;
    const int ptx = (camera_px >= 0 ? camera_px : camera_px - 7) / 8, pfine = camera_px - 8 * ptx;
    // Half-step plane offsets (plane_shift) belong to smooth scrolling only. A coarse picture shows the planes where
    // the game drew them: the half-speed layer adds 4 px on odd tiles only for the smooth camera, so adding it to a
    // coarse frame shook that layer 4 px back and forth every tile and failed the exactness check on every other step.
    const int base_tx = room.tx_ref;
    room.tx_ref = ptx;
    const auto [plane_b, plane_s] = smooth && !exact_only ? room.plane_shift(pfine) : std::pair<int, int>{0, 0};
    room.tx_ref = base_tx;
    // shift: output column of guest x = 0 in the game's (coarse) window, where every sprite but Adol is placed.
    const int shift = win->world_x0 - view_left;
    shift_out = shift;
    // Frame box: the scenery that exists (room columns) plus the 16-px posts, never narrower than the
    // original 288-px frame. Wide rooms fill the output; one-screen rooms keep their original box.
    const int content_left = -view_left, content_right = room.right - view_left;
    const int frame_left = std::clamp(std::min(shift, content_left - int(edge)), 0, int(width));
    const int frame_right = std::clamp(std::max(shift + int(guest_width), content_right + int(edge)), frame_left, int(width));
    Output out{width, std::vector<std::uint16_t>(width * guest_height), frame_left, frame_right,
               std::vector<std::uint8_t>(exact_only ? 0 : width * guest_height)};
    const auto spr = sprites(v, width, shift, !exact_only, frame_left, frame_right, fine, adol, exact_only ? nullptr : scenery,
                             win->world_x0, win->world_y0);
    // Wide pictures always take the layered path (cells in front, planes behind sampled on their own), so screen-locked
    // planes mirror past their 32 columns with smooth off too; the reference check keeps the game's own cell rule.
    const bool layered = !exact_only || fine || plane_b || plane_s || stop;
    auto shown = [&](int wxx, int row, std::uint16_t& word) {   // the game's own cell, inside the displayed window
        const int j = (wxx >> 3) - win->tx, r = row - win->ty;
        if (j < 2 || j >= 33 || r < 0 || r >= 16) return false;
        word = v.vram[((win->buffer_row + unsigned(r)) & 63) * 64 + unsigned(j)];
        return true;
    };
    auto foreground = [](std::uint16_t word) { const unsigned n = word >> 12; return n == 0 || n == 14; };
    auto substituted = [&](std::uint16_t word) { const auto it = subst.find(word); return it == subst.end() ? word : it->second; };
    for (unsigned line = play_top; line < play_bottom; ++line) {
        const int wy = win->world_y0 + int(line - play_top);
        for (unsigned x = 0; x < width; ++x) {
            const int wx = view_left + int(x);
            // Displayed cells come from the shown buffer even past the declared room size (some scenes scroll
            // through a wrapping map); the declared size only limits the modelled extension.
            unsigned bg = 0;
            const int col = wx >> 3, row = wy >> 3;
            const bool in_room = wx >= 0 && wx < room.right && wy >= 0 && wy < room.bottom;
            std::uint16_t word = 0;
            std::uint8_t cls = 0;
            auto plane = [](std::uint16_t w) { const unsigned n = w >> 12; return std::uint8_t(n == 1 ? 1 : n == 2 ? 2 : 0); };
            if (!layered) {
                if (shown(wx, row, word)) { bg = bg_index(v.vram, word, unsigned(wx & 7), unsigned(wy & 7)); cls = plane(word); }
                else if (in_room) {
                    word = substituted(room.bat(col, row, col - win->tx - 2, win->ty));
                    bg = bg_index(v.vram, word, unsigned(wx & 7), unsigned(wy & 7)); cls = plane(word);
                }
            } else {
                // Foreground cells at the fine camera; where a cell shows the planes behind, sample them at their
                // own place (the game's coarse place, moved by their share of the fine offset).
                bool behind = false;
                if (shown(wx, row, word)) {
                    if (foreground(word)) bg = bg_index(v.vram, word, unsigned(wx & 7), unsigned(wy & 7));
                    else behind = true;
                } else if (in_room) {
                    if (room.a_cell(col, row)) bg = bg_index(v.vram, substituted(room.bat(col, row, col - win->tx - 2, win->ty)), unsigned(wx & 7), unsigned(wy & 7));
                    else behind = true;
                }
                if (behind) {
                    const int coarse = wx - pfine, wb = coarse + plane_b, ws = coarse + plane_s;
                    // The game's own cell is the plane only while the view's tile is the window's tile. Past a tile
                    // (fine 8 or below 0) the window cell is one tile off, and a screen-locked sky took it for one
                    // frame in eight: an 8 px jump and back while walking (owner playtest B128, mountain plain).
                    if (!stop && ptx == win->tx && !plane_b && !plane_s && shown(coarse, row, word) && !foreground(word)) {
                        bg = bg_index(v.vram, word, unsigned(coarse & 7), unsigned(wy & 7)); cls = plane(word);
                    } else {
                        bool strip = false;
                        int sb = (wb >> 3) - ptx - 2, ss = (ws >> 3) - ptx - 2, pb = wb & 7, ps = ws & 7;
                        auto mirror = [](int& sc, int& px) {
                            if (sc < 0) { sc = -1 - sc; px = 7 - px; }
                            else if (sc > 31) { sc = 63 - sc; px = 7 - px; }
                        };
                        if (room.b_locked() && (sb < 0 || sb > 31)) mirror(sb, pb);
                        if (room.s_locked() && (ss < 0 || ss > 31)) mirror(ss, ps);
                        room.tx_ref = ptx;
                        word = substituted(room.under(row, win->ty, sb, ss, strip));
                        room.tx_ref = base_tx;
                        bg = bg_index(v.vram, word, unsigned(strip ? ps : pb), unsigned(wy & 7)); cls = strip ? 2 : 1;
                    }
                }
            }
            const auto at = line * width + x;
            const auto s = spr.index[at];
            const bool sprite = s && (spr.front[at] || !bg);
            out.index[at] = !exact_only && (int(x) < frame_left || int(x) >= frame_right) ? black : std::uint16_t(sprite ? s : bg);
            if (!exact_only) out.layer[at] = std::uint8_t(sprite ? (((s - 256) >> 4) == 13 ? 3 : 0) : cls);
        }
    }
    return out;
}

// Final RGB frame: playfield from `wide`, bands from the guest frame. Ornate frame rows (dense across the
// guest width) span the frame box with their 16-px caps at its ends and the 256-px art centred in it,
// continued mirrored; every other band row is the guest row centred on black.
template <class Rgb>
void present(const std::uint8_t* guest_rgb, const Output& wide, Rgb&& rgb, std::vector<std::uint8_t>& out) {
    const unsigned width = wide.width;
    out.assign(std::size_t(width) * guest_height * 3, 0);
    const int side = (int(width) - int(guest_width)) / 2;
    const int box_left = wide.frame_left, box_right = wide.frame_right, art_left = (box_left + box_right) / 2 - 128;
    auto copy = [&](unsigned gx, unsigned line, std::uint8_t* to) {
        const auto* p = guest_rgb + (std::size_t(line) * guest_width + gx) * 3;
        to[0] = p[0]; to[1] = p[1]; to[2] = p[2];
    };
    for (unsigned line = 0; line < guest_height; ++line) {
        auto* row = &out[std::size_t(line) * width * 3];
        const auto* g = guest_rgb + std::size_t(line) * guest_width * 3;
        auto lit = [&](unsigned x) { return (g[3 * x] | g[3 * x + 1] | g[3 * x + 2]) != 0; };
        if (line >= play_top && line < play_bottom) {
            for (unsigned x = 0; x < width; ++x) {
                const auto c = rgb(wide.index[line * width + x]);
                row[3 * x] = c[0]; row[3 * x + 1] = c[1]; row[3 * x + 2] = c[2];
            }
            continue;
        }
        // Frame rows exist only just above and just below the playfield (lines 8..23 and 151..162): HUD rows
        // can be just as dense (a full enemy bar) and must never be mirrored.
        unsigned dense = 0;
        for (unsigned x = 0; x < guest_width; ++x) dense += lit(x);
        const bool frame_band = (line >= 8 && line < play_top) || (line >= play_bottom && line < play_bottom + 12);
        if (frame_band && lit(2) && dense * 10 > guest_width * 8) {
            for (int x = box_left; x < box_right; ++x) {
                unsigned gx;
                if (x < box_left + int(edge)) gx = unsigned(x - box_left);
                else if (x >= box_right - int(edge)) gx = guest_width - unsigned(box_right - x);
                else {
                    const int a = ((x - art_left) % 512 + 512) % 512;
                    gx = edge + unsigned(a < 256 ? a : 511 - a);
                }
                copy(gx, line, row + 3 * unsigned(x));
            }
        } else {
            for (unsigned gx = 0; gx < guest_width; ++gx)
                if (side + int(gx) >= 0 && side + int(gx) < int(width)) copy(gx, line, row + 3 * unsigned(side + int(gx)));
        }
    }
}

// One-screen rooms: the guest frame already holds every column the room has, so the wide view is the guest frame
// centred in its original 288-px box. Outside the box, on the frame and playfield rows (8..162), an ambient glow:
// each line's average colour of the 32 playfield columns nearest that side, blurred vertically and dimmed with
// distance and eased out above and below the frame, so the gold frame stays the border and the sides only echo
// the scene. HUD rows stay black.
inline void ambient_one_screen(const std::uint8_t* guest_rgb, unsigned width, std::vector<std::uint8_t>& out) {
    out.assign(std::size_t(width) * guest_height * 3, 0);
    const int box = (int(width) - int(guest_width)) / 2;
    for (unsigned line = 0; line < guest_height; ++line)
        std::memcpy(&out[(std::size_t(line) * width + unsigned(box)) * 3], guest_rgb + std::size_t(line) * guest_width * 3, guest_width * 3);
    if (box <= 0) return;
    constexpr unsigned top = 0, bottom = play_bottom + 24, strip = 32, radius = 12, soft = 20;   // soft: vertical fade-out rows
    std::array<std::array<float, 3>, guest_height> left{}, right{};
    auto strip_avg = [&](unsigned line, unsigned from) {
        std::array<float, 3> c{};
        for (unsigned x = from; x < from + strip; ++x)
            for (unsigned k = 0; k < 3; ++k) c[k] += guest_rgb[(std::size_t(line) * guest_width + x) * 3 + k];
        for (auto& v : c) v /= float(strip);
        return c;
    };
    std::array<std::array<float, 3>, guest_height> l0{}, r0{};
    for (unsigned line = play_top; line < play_bottom; ++line) { l0[line] = strip_avg(line, edge); r0[line] = strip_avg(line, guest_width - edge - strip); }
    for (unsigned line = top; line < bottom; ++line) {
        std::array<float, 3> a{}, b{}; unsigned n = 0;
        for (int d = -int(radius); d <= int(radius); ++d) {
            const int s = std::clamp(int(line) + d, int(play_top), int(play_bottom) - 1);   // frame rows borrow the nearest playfield rows
            for (unsigned k = 0; k < 3; ++k) { a[k] += l0[unsigned(s)][k]; b[k] += r0[unsigned(s)][k]; }
            ++n;
        }
        for (unsigned k = 0; k < 3; ++k) { left[line][k] = a[k] / float(n); right[line][k] = b[k] / float(n); }
    }
    for (unsigned line = top; line < bottom; ++line) {
        // Full strength beside the framed playfield (lines 8..162), easing out above and below it.
        const float above = line < 8 ? float(8 - line) / float(soft) : 0.0f, below = line >= play_bottom + 12 ? float(line - (play_bottom + 12) + 1) / float(soft) : 0.0f;
        const float v = std::clamp(1.0f - std::max(above, below), 0.0f, 1.0f), vertical = v * v * (3.0f - 2.0f * v);
        for (int i = 0; i < box; ++i) {
            const float t = 1.0f - float(i) / float(box);   // 1 at the frame, 0 at the screen edge
            const float fade = vertical * (0.05f + 0.55f * t * std::sqrt(t));
            auto* lp = &out[(std::size_t(line) * width + unsigned(box - 1 - i)) * 3];
            auto* rp = &out[(std::size_t(line) * width + unsigned(box + int(guest_width) + i)) * 3];
            for (unsigned k = 0; k < 3; ++k) {
                lp[k] = std::uint8_t(std::min(255.0f, left[line][k] * fade));
                rp[k] = std::uint8_t(std::min(255.0f, right[line][k] * fade));
            }
        }
    }
}
} // namespace ys3
