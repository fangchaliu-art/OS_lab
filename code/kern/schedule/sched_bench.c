#include <defs.h>
#include <list.h>
#include <skew_heap.h>
#include <proc.h>
#include <sched.h>
#include <default_sched.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>

//lab6 challenge1 2410439
// 调度算法统一对比测试模块。
// 本模块不创建真实进程，也不进行上下文切换，而是在局部运行队列上
// 直接调用五个真实调度类的回调，逐时钟节拍模拟任务的到达、运行、
// 时间片耗尽和完成，从而在同一组负载下比较不同算法的调度效果。
// 默认构建不会调用本模块；只有定义 LAB6_SCHED_BENCH 时才在
// sched_init() 末尾执行一次。

#define BENCH_TASKS        5
#define BENCH_WINDOW       50
#define BENCH_MAX_TICKS    1024
#define BENCH_TRACE_MAX    120
#define BENCH_TRACE_LEN    (BENCH_TRACE_MAX + 1)

struct bench_job {
    int pid;
    uint32_t arrival;
    uint32_t burst;
    uint32_t priority;

    uint32_t remaining;     /* 剩余执行节拍 */
    uint32_t start;         /* 首次开始运行时刻，0xFFFFFFFF 表示尚未运行 */
    uint32_t finish;        /* 完成时刻 */
    uint32_t wait;          /* finish - arrival - burst */
    uint32_t turn;          /* finish - arrival */
    uint32_t response;      /* start - arrival */
    uint32_t window_cpu;    /* [0, BENCH_WINDOW) 内实际运行的节拍数 */
    int queued;             /* 是否已经入队过，0/1 */
    int done;               /* 是否已完成，0/1 */
    struct proc_struct proc;
};

struct bench_workload {
    const char *name;
    struct {
        int pid;
        uint32_t arrival;
        uint32_t burst;
        uint32_t priority;
    } jobs[BENCH_TASKS];
};

/* 三组统一负载：同时到达的长短任务、陆续到达的任务、长任务优先级对比。 */
static const struct bench_workload bench_workloads[] = {
    {
        "W1_mixed",
        {
            {1, 0, 8, 1},
            {2, 0, 4, 2},
            {3, 0, 9, 3},
            {4, 0, 5, 4},
            {5, 0, 2, 5},
        },
    },
    {
        "W2_staggered",
        {
            {1, 0, 6, 1},
            {2, 2, 3, 1},
            {3, 4, 8, 1},
            {4, 6, 2, 1},
            {5, 8, 4, 1},
        },
    },
    {
        "W3_priority",
        {
            {1, 0, 100, 1},
            {2, 0, 100, 2},
            {3, 0, 100, 3},
            {4, 0, 100, 4},
            {5, 0, 100, 5},
        },
    },
};

/* 固定算法顺序：新增算法在前，RR 与 Stride 在后。 */
static struct sched_class *const bench_algorithms[] = {
    &fifo_sched_class,
    &sjf_sched_class,
    &prio_sched_class,
    &default_sched_class,
    &stride_sched_class,
};

// bench_job_init - 初始化一个模拟任务及其 mock 进程
static void
bench_job_init(struct bench_job *job, int pid, uint32_t arrival, uint32_t burst, uint32_t priority)
{
    memset(job, 0, sizeof(*job));
    job->pid = pid;
    job->arrival = arrival;
    job->burst = burst;
    job->priority = priority;
    job->remaining = burst;
    job->start = 0xFFFFFFFFu;

    /* mock 进程只初始化调度需要的字段，不涉及真实地址空间和 trapframe。 */
    list_init(&(job->proc.run_link));
    skew_heap_init(&(job->proc.lab6_run_pool));
    job->proc.pid = pid;
    job->proc.state = PROC_RUNNABLE;
    job->proc.rq = NULL;
    job->proc.time_slice = 0;
    job->proc.need_resched = 0;
    job->proc.lab6_stride = 0;
    job->proc.lab6_priority = priority;
    job->proc.lab6_burst = burst;
}

// bench_find_job - 根据当前运行的进程指针找到对应的模拟任务
static struct bench_job *
bench_find_job(struct bench_job jobs[], struct proc_struct *proc)
{
    int i;
    for (i = 0; i < BENCH_TASKS; i++)
    {
        if (&(jobs[i].proc) == proc)
        {
            return &jobs[i];
        }
    }
    return NULL;
}

// bench_print_result - 输出一个算法在一组负载下的统计结果
static void
bench_print_result(struct sched_class *class, struct bench_job jobs[],
                   const char *trace, uint32_t switches)
{
    uint32_t sum_wait = 0;
    uint32_t sum_turn = 0;
    uint32_t sum_resp = 0;
    uint32_t max_wait = 0;
    int i;

    for (i = 0; i < BENCH_TASKS; i++)
    {
        sum_wait += jobs[i].wait;
        sum_turn += jobs[i].turn;
        sum_resp += jobs[i].response;
        if (jobs[i].wait > max_wait)
        {
            max_wait = jobs[i].wait;
        }
    }

    cprintf("[bench] algo=%s avg_wait_x10=%u avg_turn_x10=%u avg_resp_x10=%u max_wait=%u switches=%u\n",
            class->name,
            (sum_wait * 10) / BENCH_TASKS,
            (sum_turn * 10) / BENCH_TASKS,
            (sum_resp * 10) / BENCH_TASKS,
            max_wait,
            switches);

    /* 下面补充固定窗口 CPU 分配与逐任务明细。 */
    cprintf("[bench]   cpu50=[");
    for (i = 0; i < BENCH_TASKS; i++)
    {
        if (i != 0)
        {
            cprintf(",");
        }
        cprintf("%u", jobs[i].window_cpu);
    }
    cprintf("]\n");

    for (i = 0; i < BENCH_TASKS; i++)
    {
        cprintf("[bench]   job pid=%d arr=%u burst=%u prio=%u start=%u finish=%u wait=%u turn=%u\n",
                jobs[i].pid, jobs[i].arrival, jobs[i].burst, jobs[i].priority,
                jobs[i].start, jobs[i].finish, jobs[i].wait, jobs[i].turn);
    }

    cprintf("[bench]   trace=%s\n", trace);
}

// bench_run_one - 用指定算法模拟一组负载
static void
bench_run_one(const struct bench_workload *workload, struct sched_class *class)
{
    static struct bench_job jobs[BENCH_TASKS];
    struct run_queue rq;
    struct proc_struct *current = NULL;
    struct bench_job *curjob = NULL;
    char trace[BENCH_TRACE_LEN];
    uint32_t now = 0;
    uint32_t switches = 0;
    int completed = 0;
    int i;

    memset(&rq, 0, sizeof(rq));
    rq.max_time_slice = MAX_TIME_SLICE;
    class->init(&rq);
    assert(rq.proc_num == 0);
    memset(trace, 0, sizeof(trace));

    for (i = 0; i < BENCH_TASKS; i++)
    {
        bench_job_init(&jobs[i], workload->jobs[i].pid, workload->jobs[i].arrival,
                       workload->jobs[i].burst, workload->jobs[i].priority);
        assert(jobs[i].burst > 0);
    }

    while (completed < BENCH_TASKS && now < BENCH_MAX_TICKS)
    {
        /* 1. 处理当前时刻到达的任务。 */
        for (i = 0; i < BENCH_TASKS; i++)
        {
            if (!jobs[i].queued && jobs[i].arrival == now)
            {
                class->enqueue(&rq, &(jobs[i].proc));
                jobs[i].queued = 1;
            }
        }

        /* 2. 没有当前进程时，从队列中选择一个并出队。 */
        if (current == NULL)
        {
            struct proc_struct *next = class->pick_next(&rq);
            if (next == NULL)
            {
                now++;
                continue;
            }

            class->dequeue(&rq, next);
            current = next;
            switches++;
            curjob = bench_find_job(jobs, current);
            assert(curjob != NULL);
            if (curjob->start == 0xFFFFFFFFu)
            {
                curjob->start = now;
            }
        }

        /* 3. 当前进程运行一个时钟节拍。 */
        assert(curjob != NULL);
        curjob->remaining--;
        if (now < BENCH_WINDOW)
        {
            curjob->window_cpu++;
        }
        if (now < BENCH_TRACE_MAX)
        {
            trace[now] = (char)('0' + (curjob->pid % 10));
        }
        class->proc_tick(&rq, current);
        now++;

        /* 4. 任务完成：不再入队，下一轮直接选择下一个任务。 */
        if (curjob->remaining == 0)
        {
            curjob->finish = now;
            curjob->done = 1;
            completed++;
            current = NULL;
            curjob = NULL;
            continue;
        }

        /* 5. 时间片耗尽：把当前进程放回队列并重新选择。 */
        if (current->need_resched)
        {
            struct proc_struct *next;
            current->need_resched = 0;
            class->enqueue(&rq, current);
            next = class->pick_next(&rq);
            assert(next != NULL);
            class->dequeue(&rq, next);
            if (next != current)
            {
                switches++;
            }
            current = next;
            curjob = bench_find_job(jobs, current);
            assert(curjob != NULL);
            if (curjob->start == 0xFFFFFFFFu)
            {
                curjob->start = now;
            }
        }
    }

    if (completed != BENCH_TASKS)
    {
        cprintf("[bench] ERROR workload=%s algo=%s completed=%d now=%u\n",
                workload->name, class->name, completed, now);
        return;
    }

    /* 全部任务完成后，队列必须为空。 */
    assert(rq.proc_num == 0);
    if (class == &stride_sched_class)
    {
        assert(rq.lab6_run_pool == NULL);
    }
    else
    {
        assert(list_empty(&(rq.run_list)));
    }

    /* 计算每个任务的指标。 */
    for (i = 0; i < BENCH_TASKS; i++)
    {
        assert(jobs[i].start != 0xFFFFFFFFu);
        jobs[i].wait = jobs[i].finish - jobs[i].arrival - jobs[i].burst;
        jobs[i].turn = jobs[i].finish - jobs[i].arrival;
        jobs[i].response = jobs[i].start - jobs[i].arrival;
    }

    bench_print_result(class, jobs, trace, switches);
}

// sched_bench_run - 依次运行三组负载和五个算法
void
sched_bench_run(void)
{
    int w;
    int a;

    for (w = 0; w < (int)(sizeof(bench_workloads) / sizeof(bench_workloads[0])); w++)
    {
        cprintf("[bench] ===== workload %s =====\n", bench_workloads[w].name);
        for (a = 0; a < (int)(sizeof(bench_algorithms) / sizeof(bench_algorithms[0])); a++)
        {
            bench_run_one(&bench_workloads[w], bench_algorithms[a]);
        }
    }
}
