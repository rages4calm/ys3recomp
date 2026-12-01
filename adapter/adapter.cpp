// Ys III reward boost (authored title adapter). Optional EXP and gold multipliers, 1x to 16x.
//
// The game adds every earned EXP and gold amount through two routines in bank $82, mapped at $6000:
// $6C5A adds the 16-bit amount in zero page $00/$01 to EXP, and $6C74 adds it to gold. Both start with
// LDA $00 and saturate the total at $FFFF. Spending and save loading do not use them. This adapter runs
// after that LDA retires and scales the amount (and A, which already holds its low byte) before the add,
// so only earned rewards change and the game's own cap and HUD update still apply.
#include "pce/title_adapter.hpp"
#include <algorithm>
#include <cstdint>

namespace pce::consumer {

void title_adapter_after(TitleAdapterContext& context) {
    const auto& name = context.event().name;
    const char* setting = name == "earned_exp" ? "exp" : name == "earned_gold" ? "gold" : nullptr;
    if (!setting) throw Fault("Unexpected Ys III adapter event");
    const auto factor = context.setting(setting);
    if (factor <= 1) return;
    constexpr std::uint32_t amount_address = 0x1F0000;   // zero page $00/$01 (work RAM bank $F8)
    const std::uint16_t amount = context.read_ram_u16(amount_address);
    if (context.after().a != std::uint8_t(amount)) throw Fault("Ys III reward amount is not in A");
    const auto scaled = std::uint16_t(std::min<std::uint32_t>(0xFFFF, std::uint32_t(amount) * std::uint32_t(factor)));
    context.write_ram_u16(amount_address, amount, scaled);
    context.set_a(std::uint8_t(amount), std::uint8_t(scaled));
}

}  // namespace pce::consumer
