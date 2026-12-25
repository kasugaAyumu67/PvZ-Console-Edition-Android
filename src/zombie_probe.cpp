// Diagnostic: logs the first spawn of each ZombieType through Board::AddZombieInRow (0x82135550).
// It changes nothing in the game. Its purpose is to read the real ZombieType numbers of this build
// (for example the flag zombie) from a play session. The log line starts with "PvZ zombie probe".
#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/ppc/func.h>

#include <cstdint>
#include <set>

namespace {
std::set<uint32_t> g_seen_types;  // guest thread only (AddZombieInRow runs there)
}

// Board::AddZombieInRow(ZombieType, int, int, bool): the board is r3, the type r4, then row, column and the bool.
REX_EXTERN(__imp__sub_82135550);
REX_HOOK_RAW(sub_82135550) {
  const uint32_t type = ctx.r4.u32;
  if (g_seen_types.insert(type).second) {
    REXLOG_INFO("PvZ zombie probe: first spawn of type {} (row {}, arg {}, flag {})", type, ctx.r5.u32, ctx.r6.u32,
                ctx.r7.u32 & 0xFF);
  }
  __imp__sub_82135550(ctx, base);
}
