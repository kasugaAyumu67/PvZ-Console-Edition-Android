// Adventure: reject a stale saved board before the level is loaded (PC 0.8.0, fix #8).
// A leftover save from another level could leave Adventure stuck (for example in 5-5 after Dr. Zomboss).
// The PC version of this hook lives in pc_game_fixes.cpp; this file keeps it separate for the Android port.
#include "guest_layout.h"
#include "guest_memory.h"
#include "io/adventure_save.h"

#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/ppc/func.h>

namespace {
using pvz::guest::Read;
using pvz::guest::Write;
}  // namespace

// LawnLoadGame otherwise merges the higher level into both objects *after*
// loading the saved terrain, waves and conveyor. Reject a stale board before
// SyncBoard. The original caller (821A1FE8) then constructs a fresh level.
REX_EXTERN(__imp__sub_82205890);
REX_HOOK_RAW(sub_82205890) {
  const auto board = ctx.r3.u32, buffer = ctx.r4.u32;
  const auto app = board ? pvz::layout::BoardApp(base, board) : 0;
  if (app && buffer && pvz::layout::GameMode(base, app) <= 1 && base[buffer + 41] && !Read(base, buffer + 32)) {
    const auto profile = Read(base, app + 0x9FC);
    const auto begin = Read(base, buffer + 16), end = Read(base, buffer + 20);
    if (profile && begin && end > begin) {
      const auto saved = pvz::io::SavedAdventureLevel({base + begin, end - begin});
      const auto current = Read(base, profile + 0x21C);
      if (pvz::io::StaleAdventureBoard(current, Read(base, profile + 0x218), saved)) {
        // LawnApp::Update tests the storage result independently of the
        // loader return value. Use "not found" to skip the Continue dialog.
        if (const auto storage = Read(base, app + 0xA54)) Write(base, storage + 0xC5C, 1);
        REXLOG_INFO("PvZ Adventure skipping stale board level {} for profile level {}", saved, current);
        ctx.r3.u64 = 0;
        return;
      }
    }
  }
  __imp__sub_82205890(ctx, base);
}
