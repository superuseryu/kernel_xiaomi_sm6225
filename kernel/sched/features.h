/* SPDX-License-Identifier: GPL-2.0 */
/*
 * EEVDF: Preserve lag across sleeps — entity wakes with the same
 * fairness debt/credit it had when it went to sleep.
 */
SCHED_FEAT(PLACE_LAG, true)

/*
 * EEVDF: Give newly forked/execed tasks only half a slice worth of
 * deadline, so they do not immediately preempt long-running tasks.
 */
SCHED_FEAT(PLACE_DEADLINE_INITIAL, true)

/*
 * EEVDF: Preserve relative virtual deadline on 'migration' — the deadline
 * is kept relative to vruntime while off-rq and re-based on wake.
 */
SCHED_FEAT(PLACE_REL_DEADLINE, true)

/*
 * EEVDF: Let the current task keep running at tick time if it hasn't
 * exhausted its slice yet — __pick_eevdf() returns curr immediately
 * instead of doing an O(log n) tree walk, saving ~50 cycles per tick
 * on lightly loaded cores.
 *
 * This does NOT block wakeup preemption: check_preempt_wakeup() fires
 * before pick_next_entity() and grants preemption via deadline
 * comparison + vruntime sleeper assist.  RUN_TO_PARITY only skips the
 * tick-driven re-evaluation, which matters for CPU-bound background
 * tasks — exactly the workload where fewer context switches save power
 * without affecting UI latency.
 */
SCHED_FEAT(RUN_TO_PARITY, true)
/*
 * Allow wakeup of tasks with a shorter slice to cancel RESPECT_SLICE for
 * current.
 */
SCHED_FEAT(PREEMPT_SHORT, true)

/*
 * Prefer to schedule the task we woke last (assuming it failed
 * wakeup-preemption), since its likely going to consume data we
 * touched, increases cache locality.
 */
SCHED_FEAT(NEXT_BUDDY, false)

/*
 * Allow completely ignoring cfs_rq->next; which can be set from various
 * places:
 *   - NEXT_BUDDY (wakeup preemption)
 *   - yield_to_task()
 *   - cgroup dequeue / pick
 */
SCHED_FEAT(PICK_BUDDY, true)

/*
 * Prefer to schedule the task that ran last (when we did
 * wake-preempt) as that likely will touch the same data, increases
 * cache locality.
 */

/*
 * Consider buddies to be cache hot, decreases the likeliness of a
 * cache buddy being migrated away, increases cache locality.
 */
SCHED_FEAT(CACHE_HOT_BUDDY, true)

/*
 * Allow wakeup-time preemption of the current task:
 */
SCHED_FEAT(WAKEUP_PREEMPTION, true)

SCHED_FEAT(HRTICK, false)
SCHED_FEAT(HRTICK_DL, false)
SCHED_FEAT(DOUBLE_TICK, false)

/*
 * Decrement CPU capacity based on time not spent running tasks
 */
SCHED_FEAT(NONTASK_CAPACITY, true)

/*
 * Queue remote wakeups on the target CPU and process them
 * using the scheduler IPI. Reduces rq->lock contention/bounces.
 */
SCHED_FEAT(TTWU_QUEUE, false)

/*
 * When doing wakeups, attempt to limit superfluous scans of the LLC domain.
 */
SCHED_FEAT(SIS_AVG_CPU, false)
SCHED_FEAT(SIS_PROP, true)

/*
 * Bound the LLC idle-CPU scan by the domain's aggregated utilization instead
 * of the avg_scan_cost heuristic: nr_idle_scan is computed in
 * update_idle_cpu_scan() and read here. Fewer wasted scans under load ->
 * lower wakeup latency and slightly less power. Supersedes SIS_PROP.
 */
SCHED_FEAT(SIS_UTIL, true)

/*
 * Issue a WARN when we do multiple update_rq_clock() calls
 * in a single rq->lock section. Default disabled because the
 * annotations are not complete.
 */
SCHED_FEAT(WARN_DOUBLE_CLOCK, false)

#ifdef HAVE_RT_PUSH_IPI
/*
 * In order to avoid a thundering herd attack of CPUs that are
 * lowering their priorities at the same time, and there being
 * a single CPU that has an RT task that can migrate and is waiting
 * to run, where the other CPUs will try to take that CPUs
 * rq lock and possibly create a large contention, sending an
 * IPI to that CPU and let that CPU push the RT task to where
 * it should go may be a better scenario.
 *
 * This is best for PREEMPT_RT, but for non-RT it can cause issues
 * when preemption is disabled for long periods of time. Have
 * it only default enabled for PREEMPT_RT.
 */
# ifdef CONFIG_PREEMPT_RT
SCHED_FEAT(RT_PUSH_IPI, true)
# else
SCHED_FEAT(RT_PUSH_IPI, false)
# endif
#endif

SCHED_FEAT(RT_RUNTIME_SHARE, false)
SCHED_FEAT(LB_MIN, false)
SCHED_FEAT(ATTACH_AGE_LOAD, true)

/*
 * Advance detach_tasks()' scan window by rotating the examined block to the
 * head of cfs_tasks, instead of moving each rejected task there one by one.
 *
 * Both schemes give the same coverage -- a later balance pass resumes where
 * the previous one stopped -- but the per-reject move costs one list
 * operation per rejected task under rq_lock, where a block rotation costs
 * one per scan.  It also keeps the list order independent of migration
 * outcome, which the per-reject move does not.
 *
 * Turn off to get the upstream per-reject list_move() behaviour.
 */
SCHED_FEAT(LB_ROTATE_BLOCK, true)

/*
 * Compare a migration candidate's cost against the remaining imbalance budget
 * directly, instead of relaxing the comparison by sd->nr_balance_failed.
 *
 * The upstream relaxation halves the candidate's apparent cost once per
 * recorded balance failure, so a task larger than the budget is eventually
 * let through.  nr_balance_failed is reset on *any* successful migration at
 * that domain, so a steady supply of cheap-to-move tasks keeps resetting it
 * and the relaxation never reaches the expensive ones: they are considered
 * only once nothing cheaper is left.
 *
 * That relaxation is also the only way an over-budget task ever moves under
 * migrate_load/migrate_util, since imbalanced_active_balance() escalates for
 * migrate_task only.  So dropping it alone would leave a task larger than the
 * imbalance permanently unmovable; detach_tasks() replaces the guarantee with
 * an explicit one -- a scan that admits nothing concedes to the smallest
 * overshoot it saw.  That asks the candidates actually present instead of a
 * domain counter, so no other task's success can defer it, and it acts on the
 * first scan that admits nothing rather than once enough failures have been
 * recorded.
 *
 * The concession is limited to overshoots that still shrink the imbalance,
 * cost < 2 * imbalance.  A larger one would flip the imbalance and let the
 * reverse balance pull a task straight back.  That matters most for newidle
 * balance, which runs whenever a CPU goes idle and which upstream never
 * relaxes at all (it does not count towards nr_balance_failed).
 *
 * Applies only when the balance pulls into an idle CPU (env->idle !=
 * CPU_NOT_IDLE).  Handing an idle CPU work is worth an overshoot; for a busy
 * destination an overshoot can flip the imbalance and bounce the task back,
 * so it keeps the upstream relaxation.
 *
 * Turn off to get the upstream shr_bound() relaxation everywhere.
 */
SCHED_FEAT(LB_CONCEDE_CHEAPEST, true)

SCHED_FEAT(WA_IDLE, true)
SCHED_FEAT(WA_WEIGHT, true)
SCHED_FEAT(WA_BIAS, true)

/*
 * UtilEstimation. Use estimated CPU utilization.
 */
SCHED_FEAT(UTIL_EST, true)
SCHED_FEAT(UTIL_EST_FASTUP, true)

SCHED_FEAT(LATENCY_WARN, false)

SCHED_FEAT(ALT_PERIOD, true)
SCHED_FEAT(BASE_SLICE, true)

/*
 * Delayed dequeue:
 *
 * Delayed dequeue is the practice of leaving an entity on the runqueue
 * until it has positive lag — it competes for a little time to burn off
 * its negative lag. Entities that are dequeued with negative lag stay
 * queued (sched_delayed) and get dequeued for real once their lag turns
 * positive or they are picked again.
 *
 * DELAY_ZERO clips the lag on dequeue (or wakeup) to 0.
 */
/*
 * Delayed dequeue is fully plumbed but kept off by default: SM6225 KMI
 * contract with vendor ROM modules means a live behavioral switch goes
 * through the debugfs knob first (soak on-device) before flipping the
 * default. DELAY_ZERO clips the lag on dequeue (or wakeup) to 0 and only
 * matters while DELAY_DEQUEUE is enabled.
 */
SCHED_FEAT(DELAY_DEQUEUE, false)
SCHED_FEAT(DELAY_ZERO, false)

/*
 * Do newidle balancing proportional to its success rate using randomization.
 */
SCHED_FEAT(NI_RANDOM, true)
