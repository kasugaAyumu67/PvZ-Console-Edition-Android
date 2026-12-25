// Speed-up, as in PvZ Replanted: while a level is being played, the board runs extra logic ticks per frame, so the
// zombies, the sun and the timers go faster. The picture is still drawn once per frame. Menus have no board, so the
// speed does nothing there; a paused level is left alone.
#include "speed_up.h"

#include "guest_layout.h"

#include <rex/hook.h>
#include <rex/ppc/func.h>

#include <algorithm>
#include <atomic>
#include <chrono>

using namespace pvz::layout;

namespace pvz::speed {
namespace {

std::atomic<int> g_level{0};
std::atomic<int64_t> g_last_play_ms{0};
// Extra ticks per frame for each level. The fraction is kept as debt, so 1.5x is one extra tick every other frame.
constexpr float kExtraPerFrame[] = {0.0f, 0.5f, 1.0f, 1.5f};
float g_debt = 0.0f;

int64_t NowMs() {
  return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch())
      .count();
}

}  // namespace

void SetLevel(int level) { g_level.store(std::clamp(level, 0, 3)); }

bool IsPlaying() { return NowMs() - g_last_play_ms.load() < 300; }

// How many extra Board::Update calls this frame runs. Called once per Board::Update from the hook below.
int ExtraTicks(uint8_t* base, uint32_t board) {
  // The hook also runs while a level is being built, so only a board whose vtable is the Board's is read at all:
  // anything else is left alone (the same check the mouse code makes).
  if (!board || pvz::guest::Read(base, board) != kBoard) {
    g_debt = 0.0f;
    return 0;
  }
  const uint32_t app = pvz::guest::Read(base, board + 0xF4);
  const bool in_level = app && GameScene(base, app) == kScenePlaying;
  if (in_level) g_last_play_ms.store(NowMs());  // the speed button reads this, so it is kept at 1.0x too
  const int level = g_level.load();
  if (!in_level || level == 0 || BoardPaused(base, board)) {
    g_debt = 0.0f;
    return 0;
  }
  g_debt += kExtraPerFrame[level];
  const int extra = static_cast<int>(g_debt);
  g_debt -= static_cast<float>(extra);
  return extra;
}

}  // namespace pvz::speed

// Board::Update (xbox 8213E3B0). The normal tick runs first; the extra ticks for the speed follow with the same board.
REX_EXTERN(__imp__sub_8213E3B0);
REX_HOOK_RAW(sub_8213E3B0) {
  const uint32_t board = ctx.r3.u32;
  __imp__sub_8213E3B0(ctx, base);
  const int extra = pvz::speed::ExtraTicks(base, board);
  for (int i = 0; i < extra; ++i) {
    ctx.r3.u64 = board;
    __imp__sub_8213E3B0(ctx, base);
  }
}
