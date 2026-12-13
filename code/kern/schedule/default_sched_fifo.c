#include <defs.h>
#include <list.h>
#include <proc.h>
#include <assert.h>
#include <default_sched.h>

//lab6 challenge1 2410439
// 先来先服务（FIFO/FCFS）调度类。
// 运行队列使用 run_list 维护，入队进入队尾，pick_next 选择队首。
// 本算法是非抢占式的：proc_tick() 不减少时间片，也不设置 need_resched，
// 因此当前进程会一直运行到主动让出 CPU、阻塞或退出。
// 这正是 FIFO 与 RR 的区别：RR 会在时间片耗尽时请求重新调度。

// fifo_init - 初始化 FIFO 运行队列
// 参数 rq：待初始化的运行队列。
// 只初始化链表、进程计数和时间片上限，不创建进程、不分配内存。
static void
fifo_init(struct run_queue *rq)
{
    list_init(&(rq->run_list));
    rq->proc_num = 0;
    rq->max_time_slice = MAX_TIME_SLICE;
}

// fifo_enqueue - 把进程加入 FIFO 队尾
// 参数 rq：目标运行队列；proc：待入队的进程。
// 入队后 proc->rq 指向 rq，proc_num 增加 1。
static void
fifo_enqueue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(rq != NULL && proc != NULL);
    /* 进程不能已经属于某个运行队列，链表节点也必须处于独立状态。 */
    assert(proc->rq == NULL);
    assert(proc->run_link.prev == &(proc->run_link) &&
           proc->run_link.next == &(proc->run_link));

    /* 时间片只用于记录，FIFO 不会因时间片耗尽而抢占当前进程。 */
    if (proc->time_slice <= 0 || proc->time_slice > rq->max_time_slice)
    {
        proc->time_slice = rq->max_time_slice;
    }

    /* 在头节点之前插入，即插入队尾，保持先来先服务顺序。 */
    list_add_before(&(rq->run_list), &(proc->run_link));
    proc->rq = rq;
    rq->proc_num++;
}

// fifo_dequeue - 从 FIFO 队列中删除进程
// 参数 rq：目标运行队列；proc：待出队的进程。
// 出队后节点重新独立，proc->rq 置空，proc_num 减少 1。
static void
fifo_dequeue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(rq != NULL && proc != NULL);
    assert(proc->rq == rq);
    assert(rq->proc_num > 0);

    list_del_init(&(proc->run_link));
    proc->rq = NULL;
    rq->proc_num--;
}

// fifo_pick_next - 选择 FIFO 队首进程
// 空队列返回 NULL；非空时只返回指针，不删除节点。
static struct proc_struct *
fifo_pick_next(struct run_queue *rq)
{
    if (list_empty(&(rq->run_list)))
    {
        return NULL;
    }
    return le2proc(list_next(&(rq->run_list)), run_link);
}

// fifo_proc_tick - FIFO 的时钟节拍处理
// FIFO 是非抢占式算法，时间片耗尽也不请求重新调度。
static void
fifo_proc_tick(struct run_queue *rq, struct proc_struct *proc)
{
    (void)rq;
    (void)proc;
    /* 故意留空：不在时钟节拍中抢占当前进程。 */
}

struct sched_class fifo_sched_class = {
    .name = "FIFO_scheduler",
    .init = fifo_init,
    .enqueue = fifo_enqueue,
    .dequeue = fifo_dequeue,
    .pick_next = fifo_pick_next,
    .proc_tick = fifo_proc_tick,
};
