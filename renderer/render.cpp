// Ys III port renderer (authored). The original 4:3 picture, with optional smooth scrolling and HD frame art.
//
// The game lists sprites only inside its 256-px window and creates actors only on screen, so nothing outside the
// original picture can be shown truthfully (owner playtest B129: kept sprites cloned NPCs; YsRecomp dropped its
// widescreen for the same reason). The picture is therefore always the game's own 288 x 240.
// 1. Published as the guest frame (exact), unless smooth scrolling moves it.
// 2. Smooth (setting smooth): the game steps its foreground 8 px every 4 frames while its camera moves 2 px a frame.
//    In rooms where the rebuilt playfield (displayed BAT, VRAM, VCE, SAT) equals the guest frame exactly, the
//    playfield is drawn at the game's own camera instead (ys3::compose); any other frame is the guest frame.
// 3. Optional HD layer (ys3_hd.hpp): the published frame redrawn at 4x with HD frame/HUD art.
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
// The frame box of the last published frame (always the full guest width now).
struct LastBox { unsigned width = 0; int left = 0, right = 0; };
LastBox last_box;

// Display-paced presents: draw `input` with the camera and sprites moved part of the way to the next frame.
struct Between { int camera; const std::uint16_t* satb; bool adol = true; std::vector<std::uint8_t>* layer = nullptr; };

bool render_wide(const pce::DesktopFrameInput& input, pce::VideoFrame& output, const Between* between = nullptr) {
    const auto* state = input.video_state();
    const auto& guest = input.guest;
    if (!state || guest.width != ys3::guest_width || guest.height != ys3::guest_height) return false;
    constexpr unsigned width = ys3::guest_width;
    // The guest frame as drawn (so the HD layer can still redraw its frame and HUD).
    auto as_drawn = [&] {
        if (between) return false;   // nothing moves between frames
        output.width = width;
        output.height = ys3::guest_height;
        output.rgb.assign(guest.rgb.begin(), guest.rgb.end());
        last_box = {width, 0, int(width)};
        return true;
    };
    const bool smooth = input.setting("smooth").value_or(1) != 0;
    auto room = ys3::read_room([&](std::uint32_t at) { return input.peek(at); });
    if (!smooth || !room || room->right <= int(ys3::guest_width - 2 * ys3::edge)) return as_drawn();
    // Toolkit #117/#118: vram, palette and satb as the frame's first displayed line saw them.
    const ys3::Video video{state->vram.data(), state->palette.data(), state->satb.data(),
                           state->line_scroll_x.data(), state->line_scroll_y.data()};
    auto rgb = [&](std::uint16_t index) {
        return index == ys3::black ? std::array<std::uint8_t, 3>{} : pce::vce_rgb(state->palette[index], state->vce_control);
    };
    // Smooth only where the model is exact: the playfield rebuilt at the frame's own window must equal the guest
    // frame (text boxes, effects and cells changed during display all fall back to the guest frame). The check
    // depends only on the frame, so the in-between renderer reuses the result its publication stored.
    struct Checked { std::uint64_t sequence = ~0ull; bool ok = false; };
    static std::array<Checked, 4> checked;
    int shift = 0;
    const auto known = std::find_if(checked.begin(), checked.end(), [&](const Checked& c) { return c.sequence == input.sequence; });
    bool ok = false;
    if (known != checked.end()) ok = known->ok;
    else {
        const auto reference = ys3::compose(*room, video, width, shift, true);
        // Up to 64 px may differ: a small sprite whose colour the game changes during display (the town's sky).
        // Refusing those sent every other town frame back to the coarse picture, which shook (B130 harness).
        unsigned differ = 0;
        ok = reference && shift == 0;
        for (unsigned line = ys3::play_top; ok && line < ys3::play_bottom; ++line)
            for (unsigned x = ys3::edge; ok && x < ys3::guest_width - ys3::edge; ++x) {
                const auto c = rgb(reference->index[line * width + x]);
                const auto* g = &guest.rgb[(line * guest.width + x) * 3];
                differ += c[0] != g[0] || c[1] != g[1] || c[2] != g[2];
                ok = differ <= 64;
            }
        checked[input.sequence % checked.size()] = {input.sequence, ok};
    }
    if (!ok) return as_drawn();
    const ys3::Video moved{video.vram, video.palette, between ? between->satb : video.satb, video.scroll_x, video.scroll_y};
    const auto view = ys3::compose(*room, moved, width, shift, false, true,
                                   between ? std::optional<int>(between->camera) : std::nullopt, !between || between->adol);
    if (!view) return false;
    if (between && between->layer) *between->layer = view->layer;
    output.width = width;
    output.height = ys3::guest_height;
    ys3::present(guest.rgb.data(), *view, rgb, output.rgb);
    last_box = {width, view->frame_left, view->frame_right};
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