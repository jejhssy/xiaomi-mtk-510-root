#include "common.h"
#include "offsets.h"

/*
 * Profile for Redmi K50 (rubens) MIUI 13 / Android 12
 * 5.10.101-android12-9-00001-gf4c0e37dbcde-ab8596533
 * (built 2022-05-16). Link base from extracted vmlinux:
 * 0xffffffc008000000.
 *
 * Verified by disassembly against k50-vmlinux.elf:
 *   remove_waiter: still uses current (SP_EL0) -> pi_lock 0x86c,
 *                  pi_blocked_on 0x898  (CVE-2026-43499 vulnerable)
 *   __set_task_comm: x23=SP_EL0, x20=task, comm 0x790
 *   commit_creds/prepare_creds: cred 0x780, real_cred 0x778, mm 0x518
 *   security_sid_to_context_core: initialized = state+2 bit0
 *   panic buf[1024]: 0xffffffc00abc11d0 (inside __log_buf block 0xabc5d50..)
 */
static const struct gl_offsets k_profile_101 = {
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

    .sym_remove_waiter = 0xffffffc0081eb878ULL,
    .sym_rt_mutex_adjust_prio_chain = 0xffffffc0081ebf30ULL,
    .sym_chain_precheck = 0, /* inlined in this build */
    .sym_task_blocks_on_rt_mutex = 0xffffffc0081eb0f4ULL,
    .sym_try_to_take_rt_mutex = 0xffffffc0081ead60ULL,
    .sym_mark_wakeup_next_waiter = 0xffffffc0081ea97cULL,
    .sym_futex_lock_pi = 0xffffffc008297364ULL,
    .sym_futex_unlock_pi = 0xffffffc008297fbcULL,
    .sym_futex_wait_requeue_pi = 0xffffffc008298afcULL,
    .sym_do_futex = 0xffffffc008294828ULL,
    .sym___arm64_sys_futex = 0xffffffc00829da54ULL,
    .sym___set_task_comm = 0xffffffc00856e80cULL,
    .sym_init_cred = 0xffffffc00a9e0870ULL,
    .sym_init_task = 0xffffffc00a9cbf00ULL,

    .sym_zero_page = 0xffffffc00abbf000ULL, /* empty_zero_page */
    .sym_panic_buf = 0xffffffc00abc11d0ULL, /* panic.buf (1KB scratch) */

    .sym_saved_command_line = 0,
    .sym_binder_devices_param = 0,
    .sym_modprobe_path = 0,
    .sym_core_pattern = 0,
    .sym_selinux_enforcing = 0,
    .sym_selinux_state = 0xffffffc00ac73b58ULL,
    .sym_sysctl_bootid = 0,
    .sym_nfulnl_logger = 0,
    .sym_init_user_ns = 0,
    .sym_ptmx_fops = 0,
};

const struct gl_offsets *gl_profile(void)
{
    return &k_profile_101;
}
