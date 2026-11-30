// Ys III port renderer (authored). Wide square-pixel view with an exact-match fallback.
//
// 1. Rebuild the original 288-px playfield (lines 24..150) from the displayed BAT, VRAM, VCE and SAT,
//    and require every byte of columns 16..271 to equal the completed guest frame. Otherwise publish
//    the guest frame (menus, transitions, rooms with effects we do not model, the frame after a restore).
// 2. Draw the wide playfield from the room map with the game's own cell rule, sprites from the SAT,
//    and the frame-post sprites moved to the edges of the frame box (scenery + posts).
// 3. Bands (top band, HUD): see ys3::present. Outside the frame box is black.
#include "pce/desktop_view.hpp"
#include "ys3_view.hpp"


bool pce::render_desktop_frame(const pce::DesktopFrameInput& input, pce::VideoFrame& output) {
    const auto* state = input.video_state();
    const auto& guest = input.guest;
    if (!state || guest.width != ys3::guest_width || guest.height != ys3::guest_height) return false;
    auto room = ys3::read_room([&](std::uint32_t at) { return input.peek(at); });
    if (!room) return false;
    const auto r19 = state->vdc_registers[19];
    if (r19 != 0x0E00 && r19 != 0x0F00) return false;   // not the game's double-buffered SATB layout
    const auto satb = ys3::displayed_satb(state->vram.data(), r19);
    const ys3::Video video{state->vram.data(), state->palette.data(), satb.data(),
                           state->line_scroll_x.data(), state->line_scroll_y.data()};
    auto rgb = [&](std::uint16_t index) {
        return index == ys3::black ? std::array<std::uint8_t, 3>{} : pce::vce_rgb(state->palette[index], state->vce_control);
    };

    // Exact check at original geometry.
    int shift = 0;
    const auto reference = ys3::compose(*room, video, ys3::guest_width, shift, true);
    if (!reference || shift != 0) return false;
    for (unsigned line = ys3::play_top; line < ys3::play_bottom; ++line)
        for (unsigned x = ys3::edge; x < ys3::guest_width - ys3::edge; ++x) {
            const auto c = rgb(reference->index[line * ys3::guest_width + x]);
            const auto* g = &guest.rgb[(line * guest.width + x) * 3];
            if (c[0] != g[0] || c[1] != g[1] || c[2] != g[2]) return false;
        }

    const unsigned width = input.camera_width(ys3::guest_height, ys3::guest_width, 512);
    if (width == ys3::guest_width) return false;   // nothing to add: publish the guest frame itself
    const auto wide = ys3::compose(*room, video, width, shift);
    if (!wide) return false;
    output.width = width;
    output.height = ys3::guest_height;
    ys3::present(guest.rgb.data(), *wide, rgb, output.rgb);
    return true;
}
