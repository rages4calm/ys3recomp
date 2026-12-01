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
    ys3::Output box{width, std::vector<std::uint16_t>(std::size_t(width) * ys3::guest_height, ys3::black), last_box.left, last_box.right};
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

bool render_wide(const pce::DesktopFrameInput& input, pce::VideoFrame& output) {
    const auto* state = input.video_state();
    const auto& guest = input.guest;
    if (!state || guest.width != ys3::guest_width || guest.height != ys3::guest_height) return false;
    const unsigned width = input.camera_width(ys3::guest_height, ys3::guest_width, 512);
    if (width == ys3::guest_width) return false;   // nothing to add: publish the guest frame itself
    auto room = ys3::read_room([&](std::uint32_t at) { return input.peek(at); });
    if (!room) return hold_box(guest, width, output);
    // Toolkit #117/#118: vram, palette and satb as the frame's first displayed line saw them.
    const ys3::Video video{state->vram.data(), state->palette.data(), state->satb.data(),
                           state->line_scroll_x.data(), state->line_scroll_y.data()};
    auto rgb = [&](std::uint16_t index) {
        return index == ys3::black ? std::array<std::uint8_t, 3>{} : pce::vce_rgb(state->palette[index], state->vce_control);
    };

    // One screen wide: the guest frame already shows every column the room has, so publish it as drawn (exact by
    // construction) in its original box, with an ambient glow outside. The displayed window confirms a room scene.
    if (room->right <= int(ys3::guest_width - 2 * ys3::edge)) {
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

    // Check at original geometry. Exact frames are published as drawn; a frame that differs only locally
    // (a glyph typed or a tile changed during display: at most 2% of the playfield) is published with the
    // guest's own middle, so only the side extension comes from the model for that frame.
    int shift = 0;
    const auto reference = ys3::compose(*room, video, ys3::guest_width, shift, true);
    if (!reference || shift != 0) return hold_box(guest, width, output);
    unsigned differ = 0;
    constexpr unsigned playfield = (ys3::play_bottom - ys3::play_top) * (ys3::guest_width - 2 * ys3::edge);
    for (unsigned line = ys3::play_top; line < ys3::play_bottom; ++line)
        for (unsigned x = ys3::edge; x < ys3::guest_width - ys3::edge; ++x) {
            const auto c = rgb(reference->index[line * ys3::guest_width + x]);
            const auto* g = &guest.rgb[(line * guest.width + x) * 3];
            differ += c[0] != g[0] || c[1] != g[1] || c[2] != g[2];
        }
    if (differ * 50 > playfield) return hold_box(guest, width, output);

    // Smooth scrolling (YS3_SMOOTH=1, ys3_view.hpp compose): not on a near-miss frame, whose middle is the guest's
    // own (coarse) pixels.
    static const bool smooth = ys3hd::environment("YS3_SMOOTH").value_or("") == "1";
    const auto wide = ys3::compose(*room, video, width, shift, false, smooth && !differ);
    if (!wide) return false;
    output.width = width;
    output.height = ys3::guest_height;
    ys3::present(guest.rgb.data(), *wide, rgb, output.rgb);
    if (differ) overlay_guest(guest, shift, output);
    last_box = {width, wide->frame_left, wide->frame_right};
    return true;
}
}   // namespace

bool pce::render_desktop_frame(const pce::DesktopFrameInput& input, pce::VideoFrame& output) {
    if (!render_wide(input, output)) return false;
    if (const auto* art = ys3hd::art())
        if (const auto* state = input.video_state(); state && output.height == ys3::guest_height && last_box.width == output.width)
            ys3hd::enhance(*art, *state, input.guest, last_box.left, last_box.right, output);
    return true;
}
