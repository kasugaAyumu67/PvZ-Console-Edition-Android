// Collects the items of the board in one go (shake or tilt). It calls the game's own Coin::Collect (sub_8216EF50,
// the same routine a click uses; see mouse_bridge.cpp) for every live sun (1-7 money / sun types), dropped seed packet
// (type 16) on the board, whatever its distance. Brains of Versus are left alone.
#include "shake_collect.h"

#include "guest_call.h"
#include "guest_layout.h"
#include "guest_memory.h"

#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/ppc/func.h>

#include <atomic>
#include <cstdint>

REX_EXTERN(sub_8216EF50);  // Coin::Collect(Coin*, user)

using namespace pvz::layout;

namespace pvz::collect {
namespace {
std::atomic<bool> g_pending{false};
constexpr uint32_t kBoardCoins = 0x14C;     // Board::coins, a DataArray (block, max_used, ...)
constexpr uint32_t kCoinSlotStride = 0xC8;  // CoinSlot: the Coin object at offset 0, its allocation ID at 0xC4
constexpr uint32_t kCoinId = 0xC4;
constexpr uint32_t kCoinType = 0x80;
constexpr uint32_t kCoinMotion = 0x84;
constexpr uint32_t kCoinDead = 0x5C;
constexpr uint32_t kMotionCollected = 7;
constexpr uint32_t kMaxSlots = 4096;
}  // namespace

void Request() { g_pending.store(true); }

void RunPending(const PPCContext& ctx, uint8_t* base, uint32_t board) {
  if (!g_pending.exchange(false)) return;
  if (!board || pvz::guest::Read(base, board) != kBoard) return;
  const uint32_t app = pvz::guest::Read(base, board + 0xF4);
  if (!app || GameScene(base, app) != kScenePlaying || BoardPaused(base, board)) return;

  const uint32_t block = pvz::guest::Read(base, board + kBoardCoins);
  const uint32_t used = pvz::guest::Read(base, board + kBoardCoins + 4);
  if (!block) return;

  int collected = 0;
  for (uint32_t i = 0; i < used && i < kMaxSlots; ++i) {
    const uint32_t coin = block + i * kCoinSlotStride;
    // A free slot has no allocation ID; skip it before reading anything else from it.
    if (!pvz::guest::Read(base, coin + kCoinId)) continue;
    const uint32_t type = pvz::guest::Read(base, coin + kCoinType);
    if (!((type >= 1 && type <= 7) || type == 16)) continue;
    if (base[coin + kCoinDead] || pvz::guest::Read(base, coin + kCoinMotion) == kMotionCollected) continue;
    pvz::GuestCall(ctx, base, sub_8216EF50, coin, 0);
    ++collected;
  }
  REXLOG_INFO("PvZ shake collect: {} items on the board (slots {})", collected, used);
}

}  // namespace pvz::collect
