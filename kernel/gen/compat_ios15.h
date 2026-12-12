// SPDX-License-Identifier: GPL-3.0-or-later

// iOS 15.1.1 (19B81) lacks these BSD syscalls, Mach traps and MIG routines that iDroid's
// dispatch code (written for iOS 27) names: XNU gained them after iOS 15, so iOS 15 user
// space never issues them. Define them as sentinels — values no real iOS 15 syscall number,
// Mach trap number or MIG msgh_id can take — so the dispatch `case`s compile and simply never
// match on this firmware. (Local iOS 15 port; kernel/gen is generated from xnu-8019.41.5,
// whose tables genuinely omit these. The one iOS 15 rename, host_get_io_main ->
// host_get_io_master, is handled in mig.cpp, not here, because that routine does exist.)
#pragma once
#include <cstdint>

namespace idroid::gen {

// BSD syscalls: the switch is on the syscall number (0..547 on iOS 15), so any value past the
// end of the table is unreachable. Each sentinel is distinct.
inline constexpr int B_openat_dprotected_np        = 0x7F000001;  // iOS 16+
inline constexpr int B_dup3                        = 0x7F000002;  // iOS 16+
inline constexpr int B_crossarch_trap              = 0x7F000003;  // newer (translated x86)
inline constexpr int B_debug_syscall_reject_config = 0x7F000004;  // iOS 17+
inline constexpr int B_objc_bp_assist_cfg_np       = 0x7F000005;  // newer
inline constexpr int B_pipe2                       = 0x7F000006;  // iOS 16+ (iOS 15 has pipe)

// Mach trap: the switch is on the trap number; sentinel past the end of the trap table.
inline constexpr int M_mach_msg2_trap              = 0x7F000007;  // iOS 15.4+ (15.1.1: mach_msg_trap)

// MIG routine: the switch is on the msgh_id; sentinel past any real subsystem id.
inline constexpr uint32_t MIG_mach_vm_range_create = 0xFFFF0001;  // iOS 17+

}  // namespace idroid::gen
