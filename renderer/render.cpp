// Ys III port renderer (authored). Wide square-pixel view with an exact-match fallback.
//
// 1. Rebuild the original 288-px playfield (lines 24..150) from the displayed BAT, VRAM, VCE and SAT,
//    and require every byte of columns 16..271 to equal the completed guest frame. Otherwise publish
//    the guest frame (menus, transitions, rooms with effects we do not model, the frame after a restore).
// 2. Draw the wide playfield from the room map with the game's own cell rule, sprites from the SAT,
//    and the frame-post sprites moved to the edges of the frame box (scenery + posts).
// 3. Bands (top band, HUD): see ys3::present. Outside the frame box is black.
// 4. Optional HD layer (ys3_hd.hpp): with YS3_HD set, a published frame is redrawn at 4x with HD frame/HUD art.
// 5. Optional smooth scrolling (YS3_SMOOTH=1): wide rooms drawn at the game's own camera (ys3::compose).
#include "pce/desktop_view.hpp"
#include "ys3_view.hpp"
#include "ys3_hd.hpp"
#include "ys3_menu.hpp"
#if __has_include("pce/desktop_menu.hpp")
#include "pce/desktop_menu.hpp"
#define YS3_HAS_MENU 1
#endif
#include <cstring>


namespace {
// The frame box of the last published wide frame, so a black room-change frame keeps the same box.
struct LastBox { unsigned width = 0; int left = 0, right = 0; };
LastBox last_box;

// Guest pixels of the original playfield (columns 16..271, lines 24..150) written over the wide frame at
// output column gx + shift: the middle of a published frame is then always exactly what the game drew.
void overlay_guest(const pce::VideoFrame& guest, int shift, pce::VideoFrame& output) {
    for (unsigned line = ys3::play_top; line < ys3::play_bottom; ++line)
        for (unsigned gx = ys3::edge; gx < ys3::guest_width - ys3::edge; ++gx) {
            const int x = int(gx) + shift;
            if (x < 0 || x >= int(output.width)) continue;
            std::memcpy(&output.rgb[(std::size_t(line) * output.width + unsigned(x)) * 3], &guest.rgb[(line * guest.width + gx) * 3], 3);
        }
}

// The ornate gold frame rows above and below the playfield (measured: lines 16..23 and 152..159; 17 and 158 are
// fully lit): lit at column 2 and across more than 80% of the frame, the same test ys3::present uses.
bool frame_row_visible(const pce::VideoFrame& guest) {
    auto dense_row = [&](unsigned line) {
        const auto* g = &guest.rgb[std::size_t(line) * guest.width * 3];
        auto lit = [&](unsigned x) { return (g[3 * x] | g[3 * x + 1] | g[3 * x + 2]) != 0; };
        unsigned dense = 0;
        for (unsigned x = 0; x < ys3::guest_width; ++x) dense += lit(x);
        return lit(2) && dense * 10 > ys3::guest_width * 8;
    };
    return dense_row(17) && dense_row(158);
}

bool black_playfield(const pce::VideoFrame& guest) {
    for (unsigned line = ys3::play_top; line < ys3::play_bottom; ++line)
        for (unsigned gx = ys3::edge; gx < ys3::guest_width - ys3::edge; ++gx) {
            const auto* g = &guest.rgb[(line * guest.width + gx) * 3];
            if (g[0] | g[1] | g[2]) return false;
        }
    return true;
}

// Room change: black playfield inside the previous box, the guest's bands and its border posts at the box edges.
bool hold_box(const pce::VideoFrame& guest, unsigned width, pce::VideoFrame& output) {
    if (last_box.width != width || !black_playfield(guest)) return false;
    ys3::Output box{width, std::vector<std::uint16_t>(std::size_t(width) * ys3::guest_height, ys3::black), last_box.left, last_box.right, {}};
    output.width = width;
    output.height = ys3::guest_height;
    ys3::present(guest.rgb.data(), box, [](std::uint16_t) { return std::array<std::uint8_t, 3>{}; }, output.rgb);
    for (unsigned line = ys3::play_top; line < ys3::play_bottom; ++line)
        for (unsigned i = 0; i < ys3::edge; ++i) {
            const auto row = std::size_t(line) * width;
            std::memcpy(&output.rgb[(row + unsigned(box.frame_left) + i) * 3], &guest.rgb[(line * guest.width + i) * 3], 3);
            std::memcpy(&output.rgb[(row + unsigned(box.frame_right) - ys3::edge + i) * 3],
                        &guest.rgb[(line * guest.width + ys3::guest_width - ys3::edge + i) * 3], 3);
        }
    return true;
}

// Display-paced presents: draw `input` with the camera and sprites moved part of the way to the next frame.
struct Between { int camera; const std::uint16_t* satb; bool adol = true; std::vector<std::uint8_t>* layer = nullptr; };

bool render_wide(const pce::DesktopFrameInput& input, pce::VideoFrame& output, const Between* between = nullptr) {
    const auto* state = input.video_state();
    const auto& guest = input.guest;
    if (!state || guest.width != ys3::guest_width || guest.height != ys3::guest_height) return false;
    const unsigned width = input.camera_width(ys3::guest_height, ys3::guest_width, 512);
    if (width == ys3::guest_width) return false;   // nothing to add: publish the guest frame itself
    auto room = ys3::read_room([&](std::uint32_t at) { return input.peek(at); });
    if (!room) return !between && hold_box(guest, width, output);
    // Toolkit #117/#118: vram, palette and satb as the frame's first displayed line saw them.
    const ys3::Video video{state->vram.data(), state->palette.data(), state->satb.data(),
                           state->line_scroll_x.data(), state->line_scroll_y.data()};
    auto rgb = [&](std::uint16_t index) {
        return index == ys3::black ? std::array<std::uint8_t, 3>{} : pce::vce_rgb(state->palette[index], state->vce_control);
    };

    // One screen wide: the guest frame already shows every column the room has, so publish it as drawn (exact by
    // construction) in its original box, with an ambient glow outside. The displayed window confirms a room scene.
    if (room->right <= int(ys3::guest_width - 2 * ys3::edge)) {
        if (between) return false;   // the guest image itself: nothing to move between frames
        // A gameplay room shows its displayed window, or at least the gold frame row above the playfield (animated
        // scenes such as the light-beam room can rewrite too many cells for the window search on some frames).
        auto probe = *room;
        if (!ys3::displayed_window(probe, video) && !frame_row_visible(guest)) return hold_box(guest, width, output);
        output.width = width;
        output.height = ys3::guest_height;
        ys3::ambient_one_screen(guest.rgb.data(), width, output.rgb);
        const int box = (int(width) - int(ys3::guest_width)) / 2;
        last_box = {width, box, box + int(ys3::guest_width)};
        return true;
    }

    // Check at original geometry. Exact frames are published as drawn; a frame that differs only partly
    // (text boxes, a tile changed during display, or columns the game left from an earlier scroll in a
    // half-speed parallax layer: up to 15% of the playfield) is published with the guest's own middle, so
    // only the side extension comes from the model for that frame. Falling back to the original picture on
    // such frames made the view flash between widescreen and 4:3 (owner playtest, Redmont town, B124).
    // The check depends only on the frame, so the in-between renderer reuses the result its publication stored.
    struct Checked { std::uint64_t sequence = ~0ull; bool ok = false; unsigned differ = 0; };
    static std::array<Checked, 4> checked;
    int shift = 0;
    unsigned differ = 0;
    constexpr unsigned playfield = (ys3::play_bottom - ys3::play_top) * (ys3::guest_width - 2 * ys3::edge);
    const auto known = std::find_if(checked.begin(), checked.end(), [&](const Checked& c) { return c.sequence == input.sequence; });
    if (between && known != checked.end()) {
        if (!known->ok) return false;
        differ = known->differ;
    } else {
        const auto reference = ys3::compose(*room, video, ys3::guest_width, shift, true);
        bool ok = reference && shift == 0;
        if (ok)
            for (unsigned line = ys3::play_top; line < ys3::play_bottom; ++line)
                for (unsigned x = ys3::edge; x < ys3::guest_width - ys3::edge; ++x) {
                    const auto c = rgb(reference->index[line * ys3::guest_width + x]);
                    const auto* g = &guest.rgb[(line * guest.width + x) * 3];
                    differ += c[0] != g[0] || c[1] != g[1] || c[2] != g[2];
                }
        ok = ok && differ * 100 <= playfield * 15;
        // A few dozen pixels (a letter typed into a text box mid-frame, a sprite-priority detail on the bridge) do not
        // make a near-miss: treating them as one switched smooth scrolling and in-between frames off for that frame
        // only, a visible hitch every time (owner playtest B128). Up to 64 px the model's picture is published as is.
        if (differ <= 64) differ = 0;
        checked[input.sequence % checked.size()] = {input.sequence, ok, differ};
        if (!ok) return !between && hold_box(guest, width, output);
    }
    if (between && differ) return false;   // a near-miss frame shows the guest's own middle: not moved

    // Smooth scrolling (setting smooth, ys3_view.hpp compose): not on a near-miss frame, whose middle is the guest's
    // own (coarse) pixels.
    const bool smooth = input.setting("smooth").value_or(1) != 0;
    // Sprite-built scenery kept past the window's edge (ys3::Scenery): learned once per game frame.
    static ys3::Scenery scenery;
    static std::uint64_t scenery_sequence = ~0ull;
    if (!between && input.sequence != scenery_sequence) {
        auto probe = *room;
        if (const auto w = ys3::displayed_window(probe, video))
            scenery.update(video, w->world_x0, w->world_y0,
                           std::uint32_t(room->tiles[0]) ^ std::uint32_t(room->tiles[1]) << 12 ^ std::uint32_t(room->right) << 20 ^ room->f54);
        scenery_sequence = input.sequence;
    }
    const ys3::Video wide_video{video.vram, video.palette, between ? between->satb : video.satb, video.scroll_x, video.scroll_y};
    const auto wide = ys3::compose(*room, wide_video, width, shift, false, smooth && !differ,
                                   between ? std::optional<int>(between->camera) : std::nullopt, !between || between->adol, &scenery);
    if (!wide) return false;
    if (between && between->layer) *between->layer = wide->layer;
    output.width = width;
    output.height = ys3::guest_height;
    ys3::present(guest.rgb.data(), *wide, rgb, output.rgb);
    if (differ) overlay_guest(guest, shift, output);
    last_box = {width, wide->frame_left, wide->frame_right};
    return true;
}

// Pixels per game pixel of a published image (toolkit #176): 4 when the HD layer drew, so the display shaders put
// scanlines and LCD cells on game pixels; toolkits without the field ignore it.
template <class F> void set_pixel_scale(F& frame) {
    if constexpr (requires { frame.pixel_scale; }) frame.pixel_scale = frame.height == ys3::guest_height * ys3hd::scale ? 4 : 1;
}

// The art pack last seen by the renderer, for the options menu (which gets no file settings of its own).
const ys3hd::Art* menu_art = nullptr;

// HD layer, when chosen and the pack loads.
void enhance(const pce::DesktopFrameInput& input, pce::VideoFrame& output, bool playfield_only = false) {
    const auto* art = ys3hd::art(input.file("hd_pack"));
    menu_art = art;   // the menu uses the art even while HD is off
    if (input.setting("hd").value_or(1) == 0) return;
    const auto* state = input.video_state();
    if (!art || !state || output.height != ys3::guest_height || last_box.width != output.width) return;
    const auto dedither = unsigned(std::clamp<std::int64_t>(input.setting("dedither").value_or(0), 0, 100));
    ys3hd::enhance(*art, dedither, *state, input.guest, last_box.left, last_box.right, output, playfield_only);
}

// Between `previous` and `current` (consecutive frames of one epoch, toolkit #154). Only what can be proven moves:
// the game's camera (the same room, at most 8 px apart) and sprites matched slot by slot (same palette and size,
// at most 16 px apart). Adol (palette 13) is placed from the camera, so his screen position is interpolated as
// is; every other sprite is placed from the coarse window, so it is interpolated in world terms. Anything else:
// return false and the previous frame's image is shown.
bool between(const pce::DesktopFrameInput& previous, const pce::DesktopFrameInput& current, double phase, pce::VideoFrame& output) {
    if (previous.setting("smooth").value_or(1) == 0) return false;
    const auto* sp = previous.video_state();
    const auto* sc = current.video_state();
    if (!sp || !sc) return false;
    auto rp = ys3::read_room([&](std::uint32_t at) { return previous.peek(at); });
    auto rc = ys3::read_room([&](std::uint32_t at) { return current.peek(at); });
    if (!rp || !rc || rp->right <= int(ys3::guest_width - 2 * ys3::edge)) return false;
    if (rp->f24 != rc->f24 || rp->f54 != rc->f54 || rp->f55 != rc->f55 || rp->right != rc->right || rp->bottom != rc->bottom ||
        rp->tiles != rc->tiles || rp->cam_y != rc->cam_y || std::abs(rc->cam_x - rp->cam_x) > 8)
        return false;
    const ys3::Video vp{sp->vram.data(), sp->palette.data(), sp->satb.data(), sp->line_scroll_x.data(), sp->line_scroll_y.data()};
    const ys3::Video vc{sc->vram.data(), sc->palette.data(), sc->satb.data(), sc->line_scroll_x.data(), sc->line_scroll_y.data()};
    auto pp = *rp, pc = *rc;
    const auto wp = ys3::displayed_window(pp, vp), wc = ys3::displayed_window(pc, vc);
    if (!wp || !wc) return false;
    const int window_move = wc->world_x0 - wp->world_x0;
    if (std::abs(window_move) > 16) return false;
    // Positions in quarter pixels. With the HD layer (4x) the remaining quarters are whole HD pixels: the world is
    // drawn with the camera at a whole guest pixel and the image moved by the rest, and Adol is laid over it at his
    // own quarter position (ys3hd::quarter_merge). Without it (1x output) positions round to whole pixels.
    auto quarters = [&](int a, int b) { return int(std::lround(4.0 * (double(a) + phase * double(b - a)))); };
    auto whole = [](int q4) { return q4 >= 0 ? q4 / 4 : -((-q4 + 3) / 4); };   // floor
    std::array<std::uint16_t, 256> sat{};
    std::copy(sp->satb.begin(), sp->satb.end(), sat.begin());
    int adol_fx = 0, adol_fy = 0;
    bool adol_seen = false;
    for (unsigned i = 0; i < 64; ++i) {
        const auto* a = &sp->satb[4 * i];
        const auto* b = &sc->satb[4 * i];
        if ((a[3] & 0x310F) != (b[3] & 0x310F)) continue;   // palette and size must agree
        // Frame posts (sprites wholly inside the guest's 16-px border columns in both frames) are fixed to the screen,
        // not the world: moving them by the window step took them out of the border columns, so compose drew them
        // where the original 4:3 frame has its posts, on every in-between image of a scroll (owner playtest, B125:
        // the picture flickered between widescreen and 4:3 while Adol followed Dogi into Redmont at 75 Hz).
        const int w = 16 * int((a[3] >> 8 & 1) + 1);
        auto in_border = [&](const std::uint16_t* e) {
            const int sx = int(e[1] & 0x3FF) - 32;
            return (sx >= 0 && sx + w <= int(ys3::edge)) || (sx >= int(ys3::guest_width - ys3::edge) && sx + w <= int(ys3::guest_width));
        };
        // Only the posts themselves (ys3::is_post): scenery pieces passing the border columns move with the world.
        if (ys3::is_post(a[3], w) && in_border(a) && in_border(b)) continue;   // kept where the previous frame has it
        const bool adol = (a[3] & 15) == 13;
        const int ax = int(a[1] & 0x3FF), ay = int(a[0] & 0x3FF);
        const int bx = int(b[1] & 0x3FF) + (adol ? 0 : window_move), by = int(b[0] & 0x3FF);
        // Slots are not objects: the game reshuffles which slot holds which piece of a sprite stack (the bridge gate's
        // pillars and railing are 16x16 pieces drawn over the characters). A piece that the next frame still has, with
        // the same pattern and attributes at the same place in the world, has not moved; pairing it with whatever the
        // slot holds next drew it half a piece away for one image (owner playtest, B125, bridge before Redmont).
        if (a[0] != b[0] || a[1] != b[1] || a[2] != b[2]) {
            bool still = false;
            for (unsigned j = 0; j < 64 && !still; ++j) {
                const auto* n = &sc->satb[4 * j];
                const int nx = int(n[1] & 0x3FF) + ((n[3] & 15) == 13 ? 0 : window_move);
                still = n[2] == a[2] && n[3] == a[3] && int(n[0] & 0x3FF) == ay && nx == ax;
            }
            if (still) continue;
        }
        if (std::abs(bx - ax) > 16 || std::abs(by - ay) > 16) continue;
        int x = whole(quarters(ax, bx) + 2), y = whole(quarters(ay, by) + 2);   // nearest whole pixel
        if (adol) {   // whole pixel here, the rest moves his HD pixels; all his pieces move together
            const int qx = quarters(ax, bx), qy = quarters(ay, by);
            x = whole(qx); y = whole(qy);
            if (!adol_seen) { adol_fx = qx - 4 * x; adol_fy = qy - 4 * y; adol_seen = true; }
        }
        sat[4 * i + 1] = std::uint16_t((a[1] & ~0x3FFu) | (unsigned(x) & 0x3FF));
        sat[4 * i] = std::uint16_t((a[0] & ~0x3FFu) | (unsigned(y) & 0x3FF));
    }
    const int camera_q = quarters(rp->cam_x, rc->cam_x), camera = whole(camera_q), camera_rest = camera_q - 4 * camera;
    // Nothing moves (camera and every sprite where the previous frame has them): the in-between image is that
    // frame's own image, so let the host keep it on screen instead of drawing and uploading it again.
    if (camera == rp->cam_x && !camera_rest && !adol_fx && !adol_fy && std::equal(sat.begin(), sat.end(), sp->satb.begin()))
        return false;
    const auto kept = last_box;   // the published frame's box belongs to render_desktop_frame
    const Between move{camera, sat.data(), true};
    bool drawn = render_wide(previous, output, &move);
    if (drawn) enhance(previous, output);
    const bool hd = drawn && output.height == ys3::guest_height * ys3hd::scale;
    if (drawn && !hd && (camera_rest >= 2 || adol_fx >= 2 || adol_fy >= 2)) {
        // 1x: round instead (camera and Adol to the nearest whole pixel)
        for (unsigned i = 0; i < 64; ++i)
            if ((sat[4 * i + 3] & 15) == 13) {
                sat[4 * i + 1] = std::uint16_t((sat[4 * i + 1] & ~0x3FFu) | (unsigned(int(sat[4 * i + 1] & 0x3FF) + (adol_fx >= 2)) & 0x3FF));
                sat[4 * i] = std::uint16_t((sat[4 * i] & ~0x3FFu) | (unsigned(int(sat[4 * i] & 0x3FF) + (adol_fy >= 2)) & 0x3FF));
            }
        const Between rounded_move{camera + (camera_rest >= 2), sat.data(), true};
        drawn = render_wide(previous, output, &rounded_move);
    } else if (hd && (camera_rest || adol_fx || adol_fy)) {
        pce::VideoFrame world;
        std::vector<std::uint8_t> layer;
        const Between no_adol{camera, sat.data(), false, &layer};
        const auto box = last_box;
        if (render_wide(previous, world, &no_adol)) {
            const unsigned layer_width = world.width;
            enhance(previous, world, true);
            // Each plane's remaining quarters: its ideal place (its rate times the camera's quarters past the drawn
            // window) minus the whole pixels compose already moved it (ys3::Room::plane_shift, d / 2 at half speed).
            const auto shifts = ys3::quarter_shifts(*rp, wp->world_x0, layer_width, camera - wp->world_x0, camera_rest);
            const int S = int(ys3hd::scale);
            ys3hd::quarter_merge(output, world, layer, layer_width, (box.left + int(ys3::edge)) * S, (box.right - int(ys3::edge)) * S,
                                 int(ys3::play_top) * S, int(ys3::play_bottom) * S, shifts.layer, shifts.adol_x + adol_fx, adol_fy);
        }
    }
    last_box = kept;
    if (drawn) set_pixel_scale(output);
    return drawn;
}
pce::RegisterDesktopBetween register_between(&between);

#ifdef YS3_HAS_MENU
// The in-game options menu (toolkit #172): the host owns opening, navigation and values; this draws it in the
// HD frame's own art and colours over the paused picture.
template <class V> ys3menu::Input menu_input(const V& view) {
    if constexpr (requires { view.input; }) return ys3menu::Input(static_cast<std::uint8_t>(view.input));
    else return ys3menu::Input::keyboard;
}
bool draw_menu(const pce::DesktopMenuView& view, pce::VideoFrame& output) {
    ys3menu::View v;
    v.background = &view.background;
    v.title = "YS III  OPTIONS";
    v.tick = view.refresh;
    // The player's device for button prompts (toolkit #174); toolkits without it keep keyboard prompts.
    v.input = menu_input(view);
    v.items.reserve(view.items.size());
    for (std::size_t i = 0; i < view.items.size(); ++i) {
        const auto& item = view.items[i];
        v.items.push_back({item.section, item.label, item.value_text(), item.help, i == view.selected, item.next_launch,
                           item.kind == pce::DesktopMenuItem::Kind::action});
    }
    if (!ys3menu::draw(v, menu_art, output)) return false;
    set_pixel_scale(output);
    return true;
}
pce::RegisterDesktopMenu register_menu(&draw_menu);
#endif
}   // namespace

bool pce::render_desktop_frame(const pce::DesktopFrameInput& input, pce::VideoFrame& output) {
    if (!render_wide(input, output)) return false;
    enhance(input, output);
    set_pixel_scale(output);
    return true;
}