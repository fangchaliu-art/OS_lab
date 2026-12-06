#include <defs.h>
#include <list.h>
#include <proc.h>
#include <assert.h>
#include <default_sched.h>

//lab6 function2 YOUR CODE

//lab6 function2 2412084
// RR_init - initialize the RR run queue
static void
RR_init(struct run_queue *rq)
{
    list_init(&(rq->run_list));
    rq->proc_num = 0;
    rq->max_time_slice = MAX_TIME_SLICE;
}

// RR_enqueue - append proc to the tail of the run queue
static void
RR_enqueue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(rq->max_time_slice > 0);
    /* the node must be detached and the proc must not belong to a queue */
    assert(proc->rq == NULL);
    assert(proc->run_link.prev == &(proc->run_link) &&
           proc->run_link.next == &(proc->run_link));

    /* refill only invalid or oversized slices; keep a valid remainder */
    if (proc->time_slice <= 0 || proc->time_slice > rq->max_time_slice)
    {
        proc->time_slice = rq->max_time_slice;
    }

    /* insert before the head, i.e. at the tail of the FIFO queue */
    list_add_before(&(rq->run_list), &(proc->run_link));
    proc->rq = rq;
    rq->proc_num++;
}

// RR_dequeue - remove proc from the run queue
static void
RR_dequeue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(proc->rq == rq);
    assert(rq->proc_num > 0);

    list_del_init(&(proc->run_link));
    proc->rq = NULL;
    rq->proc_num--;
}

// RR_pick_next - return the head of the run queue without removing it
static struct proc_struct *
RR_pick_next(struct run_queue *rq)
{
    if (list_empty(&(rq->run_list)))
    {
        return NULL;
    }
    return le2proc(list_next(&(rq->run_list)), run_link);
}

// RR_proc_tick - consume one tick and request rescheduling when exhausted
static void
RR_proc_tick(struct run_queue *rq, struct proc_struct *proc)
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

struct sched_class default_sched_class = {
    .name = "RR_scheduler",
    .init = RR_init,
    .enqueue = RR_enqueue,
    .dequeue = RR_dequeue,
    .pick_next = RR_pick_next,
    .proc_tick = RR_proc_tick,
};
