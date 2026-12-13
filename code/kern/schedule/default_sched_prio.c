#include <defs.h>
#include <list.h>
#include <proc.h>
#include <assert.h>
#include <default_sched.h>

//lab6 challenge1 2410439
// 非抢占式优先级调度类。
// 运行队列使用 run_list 维护，入队进入队尾；pick_next() 遍历链表，
// 选择 lab6_priority 最大的进程。优先级数值越大，优先级越高。
// 优先级为 0 时按 1 处理，避免非法的零优先级影响比较结果。
// 优先级相同时保留链表中先出现的进程，保证同级任务按 FIFO 顺序服务。
// 本算法是非抢占式的：更高优先级的新进程只入队，不会打断当前进程。

// prio_init - 初始化优先级调度运行队列
// 参数 rq：待初始化的运行队列。
static void
prio_init(struct run_queue *rq)
{
    list_init(&(rq->run_list));
    rq->proc_num = 0;
    rq->max_time_slice = MAX_TIME_SLICE;
}

// prio_enqueue - 把进程加入优先级调度候选队列
// 参数 rq：目标运行队列；proc：待入队的进程。
// 与 SJF 类似，入队时不排序，真正的选择发生在 pick_next()。
static void
prio_enqueue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(rq != NULL && proc != NULL);
    /* 进程不能已经属于某个运行队列，链表节点也必须处于独立状态。 */
    assert(proc->rq == NULL);
    assert(proc->run_link.prev == &(proc->run_link) &&
           proc->run_link.next == &(proc->run_link));

    if (proc->time_slice <= 0 || proc->time_slice > rq->max_time_slice)
    {
        proc->time_slice = rq->max_time_slice;
    }

    list_add_before(&(rq->run_list), &(proc->run_link));
    proc->rq = rq;
    rq->proc_num++;
}

// prio_dequeue - 从优先级调度队列中删除进程
// 参数 rq：目标运行队列；proc：待出队的进程。
static void
prio_dequeue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(rq != NULL && proc != NULL);
    assert(proc->rq == rq);
    assert(rq->proc_num > 0);

    list_del_init(&(proc->run_link));
    proc->rq = NULL;
    rq->proc_num--;
}

// prio_pick_next - 选择优先级最高的进程
// 空队列返回 NULL；优先级相同则保留链表中先出现的进程。
static struct proc_struct *
prio_pick_next(struct run_queue *rq)
{
    struct proc_struct *best = NULL;
    uint32_t best_priority = 0;
    list_entry_t *le;

    if (list_empty(&(rq->run_list)))
    {
        return NULL;
    }

    /* 从队首遍历到队尾，寻找最高有效优先级。 */
    for (le = list_next(&(rq->run_list)); le != &(rq->run_list); le = list_next(le))
    {
        struct proc_struct *proc = le2proc(le, run_link);
        /* 0 优先级按 1 处理，确保比较结果落在合法范围内。 */
        uint32_t priority = (proc->lab6_priority == 0) ? 1 : proc->lab6_priority;

        if (best == NULL || priority > best_priority)
        {
            best = proc;
            best_priority = priority;
        }
    }

    return best;
}

// prio_proc_tick - 优先级调度的时钟节拍处理
// 本算法是非抢占式算法，时间片耗尽也不请求重新调度。
static void
prio_proc_tick(struct run_queue *rq, struct proc_struct *proc)
{
    (void)rq;
    (void)proc;
    /* 故意留空：不在时钟节拍中抢占当前进程。 */
}

struct sched_class prio_sched_class = {
    .name = "PRIO_scheduler",
    .init = prio_init,
    .enqueue = prio_enqueue,
    .dequeue = prio_dequeue,
    .pick_next = prio_pick_next,
    .proc_tick = prio_proc_tick,
};
