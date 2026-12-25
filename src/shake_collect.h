// Shake or tilt collects every sun, coin and seed packet on the board, as in the Vita version.
#pragma once

#include <rex/ppc/context.h>

#include <cstdint>

namespace pvz::collect {

// Asks for the next Board update to collect the board's items. Safe to call from any thread.
void Request();

// Called from the Board::Update hook on the guest thread, after the normal tick. Does nothing without a request.
void RunPending(const PPCContext& ctx, uint8_t* base, uint32_t board);

}  // namespace pvz::collect
