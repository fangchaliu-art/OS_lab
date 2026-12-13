#include <defs.h>
#include <list.h>
#include <proc.h>
#include <assert.h>
#include <default_sched.h>

//lab6 challenge1 2410439
// 非抢占式短作业优先（SJF）调度类。
// 运行队列使用 run_list 维护，入队进入队尾；pick_next() 遍历链表，
// 选择 lab6_burst 最小的进程。lab6_burst 为 0 表示进程没有声明执行长度，
// 此时按最长任务（0xFFFFFFFFu）处理，避免未声明任务被错误地优先调度。
// 本算法是非抢占式的：新到达的短任务只入队，不会打断当前正在运行的进程。

// sjf_init - 初始化 SJF 运行队列
// 参数 rq：待初始化的运行队列。
static void
sjf_init(struct run_queue *rq)
{
    list_init(&(rq->run_list));
    rq->proc_num = 0;
    rq->max_time_slice = MAX_TIME_SLICE;
}

// sjf_enqueue - 把进程加入 SJF 候选队列
// 参数 rq：目标运行队列；proc：待入队的进程。
// SJF 在入队时不排序，真正的选择发生在 pick_next()。
static void
sjf_enqueue(struct run_queue *rq, struct proc_struct *proc)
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

// sjf_dequeue - 从 SJF 队列中删除进程
// 参数 rq：目标运行队列；proc：待出队的进程。
static void
sjf_dequeue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(rq != NULL && proc != NULL);
    assert(proc->rq == rq);
    assert(rq->proc_num > 0);

    list_del_init(&(proc->run_link));
    proc->rq = NULL;
    rq->proc_num--;
}

// sjf_pick_next - 选择预计执行长度最短的进程
// 空队列返回 NULL；长度相同则保留链表中先出现的进程，保证同级 FIFO 顺序。
static struct proc_struct *
sjf_pick_next(struct run_queue *rq)
{
    struct proc_struct *best = NULL;
    uint32_t best_burst = 0xFFFFFFFFu;
    list_entry_t *le;

    if (list_empty(&(rq->run_list)))
    {
        return NULL;
    }

    /* 从队首遍历到队尾，寻找最小有效 burst。 */
    for (le = list_next(&(rq->run_list)); le != &(rq->run_list); le = list_next(le))
    {
        struct proc_struct *proc = le2proc(le, run_link);
        /* 0 表示未声明，按最长任务处理；非 0 才是有效预计长度。 */
        uint32_t burst = (proc->lab6_burst == 0) ? 0xFFFFFFFFu : proc->lab6_burst;

        if (best == NULL || burst < best_burst)
        {
            best = proc;
            best_burst = burst;
        }
    }

    return best;
}

// sjf_proc_tick - SJF 的时钟节拍处理
// SJF 是非抢占式算法，时间片耗尽也不请求重新调度。
static void
sjf_proc_tick(struct run_queue *rq, struct proc_struct *proc)
{
    (void)rq;
    (void)proc;
    /* 故意留空：不在时钟节拍中抢占当前进程。 */
}

struct sched_class sjf_sched_class = {
    .name = "SJF_scheduler",
    .init = sjf_init,
    .enqueue = sjf_enqueue,
    .dequeue = sjf_dequeue,
    .pick_next = sjf_pick_next,
    .proc_tick = sjf_proc_tick,
};
