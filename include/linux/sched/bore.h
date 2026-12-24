/* SPDX-License-Identifier: GPL-2.0 */
/*
 * include/linux/sched/bore.h - BORE (Burst-Oriented Response Enhancer)
 *
 * Upstream: firelzrd/bore-scheduler 7.0.6 (stable 84da188d86), Masahito Suzuki.
 *
 * GKI adaptation map — the ONLY tree divergence.  Upstream adds
 * `struct bore_ctx bore` (40B) to task_struct, which would break the GKI
 * KMI.  Instead the per-task state is hosted in existing ANDROID_KABI
 * slots (byte layout identical to r278):
 *
 *   sched_entity slot 1  burst_time
 *   sched_entity slot 2  prev/curr/burst penalty + burst_score
 *   sched_entity slot 3  min_slice      (EEVDF backport, NOT BORE — kept)
 *   sched_entity slot 4  custom_slice   (EEVDF backport, NOT BORE — kept)
 *   task_struct   slot 2  credit_sleep
 *   task_struct   slot 3  stop_update + futex_waiting (packed bools)
 *   task_struct   slot 4  burst cache "subtree" (union bore_bc, as u64)
 *   task_struct   slot 5  burst cache "group"   (union bore_bc, as u64)
 *
 * (slots 3/4 of sched_entity hold the EEVDF min_slice backport instead of
 * upstream's burst caches; the caches moved to task_struct slots 4/5.)
 *
 * union bore_bc itself lives in kernel/sched/bore.c (sched.h gains no new
 * types).  With CONFIG_SCHED_BORE off every slot stays RESERVE'd, so the
 * KMI is untouched either way.
 */
#ifndef _LINUX_SCHED_BORE_H
#define _LINUX_SCHED_BORE_H

#include <linux/sched.h>
#include <linux/jump_label.h>

#define SCHED_BORE_AUTHOR   "Masahito Suzuki"
#define SCHED_BORE_PROGNAME "BORE CPU Scheduler modification"

#define SCHED_BORE_VERSION  "7.0.6"

extern u8   __read_mostly sched_bore;
extern u8   __read_mostly sched_burst_inherit_type;
extern u8   __read_mostly sched_burst_protect_slice_lv;
extern u8   __read_mostly sched_burst_smoothness;
extern u8   __read_mostly sched_burst_penalty_offset;
extern uint __read_mostly sched_burst_penalty_scale;
extern uint __read_mostly sched_burst_cache_lifetime;
extern uint __read_mostly sched_credit_cap_us;

/*
 * Static keys gate the hot paths so a booted kernel can disable BORE
 * entirely at runtime without recompiling (defined in bore.c).
 */
DECLARE_STATIC_KEY_TRUE(sched_bore_key);
DECLARE_STATIC_KEY_TRUE(sched_burst_inherit_key);
DECLARE_STATIC_KEY_TRUE(sched_burst_ancestor_key);
DECLARE_STATIC_KEY_TRUE(sched_burst_protect_slice_cond_key);
DECLARE_STATIC_KEY_FALSE(sched_burst_protect_slice_prefer_key);
DECLARE_STATIC_KEY_FALSE(sched_credit_key);

/* Upstream: static inline u8 bore_score(p) { return p->bore.penalty >> 8; } */
static inline u8 bore_score(struct task_struct *p)
{ return p->se.burst_penalty >> 8; }

extern void bore_note_sleep(struct task_struct *p, u64 now);
extern u64  bore_credit_ns(struct task_struct *p);

extern u8   effective_prio_bore(struct task_struct *p);
extern void load_weight_of_prio_bore(int prio, struct load_weight *lw);
extern void update_curr_bore(struct task_struct *p, u64 delta_exec);
extern void restart_burst_bore(struct task_struct *p);
extern void restart_burst_rescale_deadline_bore(struct task_struct *p);
extern void task_fork_bore(struct task_struct *p,
			   struct task_struct *parent,
			   u64 clone_flags, u64 now);
extern void reset_task_bore(struct task_struct *p);
extern void sched_init_bore(void);
extern void reweight_task_by_prio(struct task_struct *p, int prio);

extern int  sched_bore_update_handler(struct ctl_table *table,
		int write, void __user *buffer, size_t *lenp, loff_t *ppos);
extern int  sched_burst_inherit_type_update_handler(struct ctl_table *table,
		int write, void __user *buffer, size_t *lenp, loff_t *ppos);
extern int  sched_burst_protect_slice_lv_update_handler(struct ctl_table *table,
		int write, void __user *buffer, size_t *lenp, loff_t *ppos);
extern int  sched_credit_cap_us_update_handler(struct ctl_table *table,
		int write, void __user *buffer, size_t *lenp, loff_t *ppos);

#endif /* _LINUX_SCHED_BORE_H */
