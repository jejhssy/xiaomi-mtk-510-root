#include "common.h"
#include "offsets.h"

/*
 * Profile for Redmi K50 (rubens) MIUI 13 / Android 12
 * 5.10.66-android12-9-00001-gd262b276948e-ab8291727
 * (built 2022-03-11). Link base from extracted vmlinux:
 * 0xffffffc008000000.
 *
 * Verified by disassembly against k50-066-vmlinux.elf:
 *   remove_waiter: still uses current (SP_EL0) -> pi_lock 0x86c,
 *                  pi_blocked_on 0x898  (CVE-2026-43499 vulnerable)
 *   __set_task_comm: x24=SP_EL0, x19=task, comm 0x790
 *   commit_creds: cred 0x780, real_cred 0x778
 *   task_blocks_on_rt_mutex: prio 0x84, dl_deadline 0x360
 *   security_sid_to_context_core: initialized = state+2 bit0
 *   panic buf[1024]: 0xffffffc00abc11b8 (inside __log_buf block 0xabc5d10..)
 *   stack depths same as 5.10.101: sys_pselect6 0xa0 + core_sys_select 0x1c0
 *   (bits=sp+0x50), sys_futex 0x90 + do_futex 0x20 + futex_wait_requeue_pi
 *   0x1a0 (waiter=sp+0x90) -> waiter sits at bits+0x50 (same K50 fdset layout)
 */
static const struct gl_offsets k_profile_066 = {
    .kernel_base = KIMAGE_TEXT_BASE,

    .waiter_off_task = GL_WAITER_TASK,
    .waiter_off_lock = GL_WAITER_LOCK,
    .waiter_off_prio = GL_WAITER_PRIO,
    .waiter_off_deadline = GL_WAITER_DEADLINE,
    .waiter_size = GL_WAITER_SIZE,

    .rtmutex_off_wait_lock = GL_RTMUTEX_WAIT_LOCK,
    .rtmutex_off_waiters_rb_node = GL_RTMUTEX_WAITERS_RB_NODE,
    .rtmutex_off_waiters_leftmost = GL_RTMUTEX_WAITERS_LEFTMOST,
    .rtmutex_off_owner = GL_RTMUTEX_OWNER,

    .task_off_prio = GL_TASK_PRIO,
    .task_off_dl_deadline = GL_TASK_DL_DEADLINE,
    .task_off_pi_lock = GL_TASK_PI_LOCK,
    .task_off_pi_waiters_rb_node = GL_TASK_PI_WAITERS_RB_NODE,
    .task_off_pi_waiters_leftmost = GL_TASK_PI_WAITERS_LEFTMOST,
    .task_off_pi_top_task = GL_TASK_PI_TOP_TASK,
    .task_off_pi_blocked_on = GL_TASK_PI_BLOCKED_ON,

    .task_off_cred = 0x780,
    .task_off_real_cred = 0x778,
    .task_off_comm = 0x790,
    .task_off_tasks = 0x448,
    .task_off_pid = 0x470,
    .task_off_tgid = 0x474,
    .task_off_mm = 0x518,

    .cred_off_uid = 0x04,
    .cred_off_gid = 0x08,
    .cred_off_euid = 0x14,
    .cred_off_egid = 0x18,
    .cred_off_suid = 0x0c,
    .cred_off_sgid = 0x10,
    .cred_off_fsuid = 0x1c,
    .cred_off_fsgid = 0x20,
    .cred_off_cap_inheritable = 0x28,
    .cred_off_cap_permitted = 0x30,
    .cred_off_cap_effective = 0x38,
    .cred_off_cap_bset = 0x40,
    .cred_off_cap_ambient = 0x48,
    .cred_off_security = 0x78,
    .cred_off_user_ns = 0x80,

    .sym_remove_waiter = 0xffffffc0081e84b8ULL,
    .sym_rt_mutex_adjust_prio_chain = 0xffffffc0081e8b70ULL,
    .sym_chain_precheck = 0, /* inlined in this build */
    .sym_task_blocks_on_rt_mutex = 0xffffffc0081e7d34ULL,
    .sym_try_to_take_rt_mutex = 0xffffffc0081e79a0ULL,
    .sym_mark_wakeup_next_waiter = 0xffffffc0081e75bcULL,
    .sym_futex_lock_pi = 0xffffffc008292edcULL,
    .sym_futex_unlock_pi = 0xffffffc008293b34ULL,
    .sym_futex_wait_requeue_pi = 0xffffffc008294674ULL,
    .sym_do_futex = 0xffffffc0082903a0ULL,
    .sym___arm64_sys_futex = 0xffffffc0082995ccULL,
    .sym___set_task_comm = 0xffffffc00856c384ULL,
    .sym_init_cred = 0xffffffc00a9e0770ULL,
    .sym_init_task = 0xffffffc00a9cbe40ULL,

    .sym_zero_page = 0xffffffc00abbf000ULL, /* empty_zero_page */
    .sym_panic_buf = 0xffffffc00abc11b8ULL, /* panic.buf (1KB scratch) */

    .sym_saved_command_line = 0,
    .sym_binder_devices_param = 0,
    .sym_modprobe_path = 0,
    .sym_core_pattern = 0,
    .sym_selinux_enforcing = 0,
    .sym_selinux_state = 0xffffffc00ac73b18ULL,
    .sym_sysctl_bootid = 0,
    .sym_nfulnl_logger = 0,
    .sym_init_user_ns = 0,
    .sym_ptmx_fops = 0,
};

const struct gl_offsets *gl_profile(void)
{
    return &k_profile_066;
}
