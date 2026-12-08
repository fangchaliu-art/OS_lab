#include <defs.h>
#include <list.h>
#include <proc.h>
#include <assert.h>
#include <default_sched.h>
#include <stdio.h>

//lab6 function3 YOUR CODE

//lab6 function3 2410826
#define BIG_STRIDE 0x7FFFFFFF

// proc_stride_comp_f - compare two procs by lab6_stride for the skew heap
// Returns -1 if a is more eligible, 0 if equal, 1 if b is more eligible.
// The signed difference keeps the comparison correct across uint32_t wrap-around.
static int
proc_stride_comp_f(void *a, void *b)
{
    struct proc_struct *p = le2proc(a, lab6_run_pool);
    struct proc_struct *q = le2proc(b, lab6_run_pool);
    int32_t c = (int32_t)(p->lab6_stride - q->lab6_stride);
    if (c > 0)
    {
        return 1;
    }
    else if (c < 0)
    {
        return -1;
    }
    else
    {
        return 0;
    }
}

// stride_init - initialize the stride run queue
static void
stride_init(struct run_queue *rq)
{
    list_init(&(rq->run_list));
    rq->lab6_run_pool = NULL;
    rq->proc_num = 0;
}

// stride_enqueue - insert proc into the skew-heap run pool
static void
stride_enqueue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(proc != NULL && rq != NULL);
    assert(proc->rq == NULL);

    /* refill only an invalid or oversized slice; keep a valid remainder */
    if (proc->time_slice <= 0 || proc->time_slice > rq->max_time_slice)
    {
        proc->time_slice = rq->max_time_slice;
    }

    rq->lab6_run_pool = skew_heap_insert(rq->lab6_run_pool,
                                         &(proc->lab6_run_pool),
                                         proc_stride_comp_f);
    proc->rq = rq;
    rq->proc_num++;
}

// stride_dequeue - remove proc from the skew-heap run pool
static void
stride_dequeue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(proc != NULL && rq != NULL);
    if (proc->rq != rq || rq->proc_num == 0)
    {
        return;
    }

    rq->lab6_run_pool = skew_heap_remove(rq->lab6_run_pool,
                                         &(proc->lab6_run_pool),
                                         proc_stride_comp_f);
    proc->rq = NULL;
    rq->proc_num--;
}

// stride_pick_next - return the proc with the smallest stride, charging it its pass
static struct proc_struct *
stride_pick_next(struct run_queue *rq)
{
    if (rq->lab6_run_pool == NULL)
    {
        return NULL;
    }

    struct proc_struct *proc = le2proc(rq->lab6_run_pool, lab6_run_pool);
    if (proc->lab6_priority == 0)
    {
        proc->lab6_priority = 1;
    }
    proc->lab6_stride += BIG_STRIDE / proc->lab6_priority;
    return proc;
}

// stride_proc_tick - consume one tick and request rescheduling when exhausted
static void
stride_proc_tick(struct run_queue *rq, struct proc_struct *proc)
{
    (void)rq;
    if (proc->time_slice > 0)
    {
        proc->time_slice--;
    }
    if (proc->time_slice <= 0)
    {
        proc->need_resched = 1;
    }
}

struct sched_class stride_sched_class = {
    .name = "stride_scheduler",
    .init = stride_init,
    .enqueue = stride_enqueue,
    .dequeue = stride_dequeue,
    .pick_next = stride_pick_next,
    .proc_tick = stride_proc_tick,
};
