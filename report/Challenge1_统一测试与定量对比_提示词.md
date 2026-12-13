# Lab6 Challenge 1：统一调度对比测试提示词

**负责人：** 2410439-吴佳璐。

**前置条件：** 当前工程已包含 RR、Stride，以及 `Challenge1_扩展调度算法_提示词.md` 生成的 FIFO、SJF、优先级三个调度类。本提示词只新增测试代码和一处受宏控制的调用，不修改任何算法实现。


[PROMPT]

**任务：** 在当前 RISC-V ucore Lab6 工程中新增一个内核级、确定性的调度对比测试模块 `code/kern/schedule/sched_bench.c` 与 `sched_bench.h`。该模块使用统一的模拟负载，直接调用五个真实调度类（FIFO、SJF、优先级、RR、Stride）的 `init`、`enqueue`、`dequeue`、`pick_next`、`proc_tick` 回调，逐时钟节拍模拟进程到达、运行、时间片耗尽和完成，输出每个算法的等待时间、周转时间、响应时间、最大等待时间、调度切换次数、固定观测窗口内的 CPU 分配以及执行轨迹。测试由 `sched_init()` 末尾的 `#ifdef LAB6_SCHED_BENCH` 控制，默认构建不运行、不影响现有启动流程和评分。

**操作要求：** 在明确要求执行本提示词时，必须修改工程中的实际文件，不能只输出示例代码。先读取当前代码及下列依赖，再修改。

1. 新建 `code/kern/schedule/sched_bench.h`：
   - 只声明 `void sched_bench_run(void);`，不暴露任何内部结构体或全局变量。
   - 不新增其他公开接口。
2. 新建 `code/kern/schedule/sched_bench.c`：
   - 顶部写 `//lab6 challenge1 2410439` 和中文模块说明。
   - 所有测试数据、任务结构体、工作负载表、算法表、模拟函数都保持 `static`，只导出 `sched_bench_run()`。
   - 不动态分配内存，不使用 `kmalloc`，不创建真实进程，不调用 `schedule()`、`proc_run()`、`wakeup_proc()`，不访问 `current`、`idleproc`、`proc_list`、全局 `rq`、中断或锁。
   - 使用局部 `struct run_queue` 和栈/静态数组中的 mock `struct proc_struct`。
3. 在 `code/kern/schedule/sched.c` 中：
   - 增加 `#include <sched_bench.h>`。
   - 只在 `sched_init()` 末尾、`cprintf("sched class: %s\n", sched_class->name);` 之后增加：
     ```c
     #ifdef LAB6_SCHED_BENCH
         sched_bench_run();
     #endif
     ```
   - 不改变 `sched_class` 的选择（仍为 `stride_sched_class`），不改变 `timer_list`、`__rq`、`max_time_slice`、`init()` 的调用顺序。
   - 用固定格式的注释块包围新增代码：
     ```c
     // ==================== 吴佳璐新增：说明 ====================
     ...
     // ==================== 吴佳璐新增结束 ====================
     ```
4. 不修改 FIFO/SJF/优先级/RR/Stride 的实现，不修改 `sched.h`、`proc.[ch]`、`trap.c`、`tools/test_lab6.c`、`tools/inject.py`、`tools/grade.sh`、`Makefile`、构建配置。不提交或推送 Git。
5. 不使用浮点格式（内核 `cprintf` 不支持 `%f`），不使用动态内存，不输出到用户进程，不新增系统调用。测试结果只通过 `cprintf()` 输出。

**输出要求：** 说明模拟模型、负载设计、指标定义与输出格式；报告实际执行过的编译与运行结果，区分“单文件编译”“完整链接”“带宏的 QEMU 运行”“默认构建”“make grade”。必须证明：
- 默认构建（不定义 `LAB6_SCHED_BENCH`）没有 bench 输出，启动流程与修改前一致；
- 定义 `LAB6_SCHED_BENCH` 后能打印五类算法在三个负载上的完整结果；
- 未修改评分测试与评分脚本；
- 未执行或被依赖阻塞的检查如实说明，不得伪造 PASS 或添加空桩。


[RELY]

先读取 `code/kern/schedule/sched.h`、`default_sched.h`、`default_sched.c`、`default_sched_stride.c`、`default_sched_fifo.c`、`default_sched_sjf.c`、`default_sched_prio.c`、`sched.c`、`code/kern/process/proc.h`、`code/libs/list.h`、`skew_heap.h`、`assert.h`、`stdio.h`、`string.h`，以及 `code/tools/test_lab6.c`、`inject.py`、`grade.sh`。以下内容以真实定义为准。

## 1. 调度类对象

`default_sched.h` 提供以下外部声明：

```c
extern struct sched_class default_sched_class;   /* RR */
extern struct sched_class stride_sched_class;    /* Stride */
extern struct sched_class fifo_sched_class;      /* FIFO */
extern struct sched_class sjf_sched_class;       /* SJF */
extern struct sched_class prio_sched_class;      /* 优先级 */
```

五个调度类的 `name` 分别为：

```text
"FIFO_scheduler"
"SJF_scheduler"
"PRIO_scheduler"
"RR_scheduler"
"stride_scheduler"
```

## 2. 调度类接口与运行队列

```c
struct sched_class {
    const char *name;
    void (*init)(struct run_queue *rq);
    void (*enqueue)(struct run_queue *rq, struct proc_struct *proc);
    void (*dequeue)(struct run_queue *rq, struct proc_struct *proc);
    struct proc_struct *(*pick_next)(struct run_queue *rq);
    void (*proc_tick)(struct run_queue *rq, struct proc_struct *proc);
};

struct run_queue {
    list_entry_t run_list;
    unsigned int proc_num;
    int max_time_slice;
    skew_heap_entry_t *lab6_run_pool;
};
```

`MAX_TIME_SLICE` 当前为 5。FIFO/SJF/优先级使用 `run_list`；RR 使用 `run_list`；Stride 使用 `lab6_run_pool`。测试必须只通过五个回调操作队列，不能针对某个算法直接改链表或斜堆。

## 3. mock 进程需要初始化的字段

`struct proc_struct` 中与本测试相关的字段：

```c
enum proc_state state;
int pid;
volatile bool need_resched;
struct run_queue *rq;
list_entry_t run_link;
int time_slice;
skew_heap_entry_t lab6_run_pool;
uint32_t lab6_stride;
uint32_t lab6_priority;
uint32_t lab6_burst;
```

每个 mock 进程必须：

```c
memset(&proc, 0, sizeof(struct proc_struct));
list_init(&proc.run_link);
skew_heap_init(&proc.lab6_run_pool);
proc.pid = <pid>;
proc.state = PROC_RUNNABLE;
proc.rq = NULL;
proc.time_slice = 0;
proc.need_resched = 0;
proc.lab6_stride = 0;
proc.lab6_priority = <priority>;
proc.lab6_burst = <burst>;
```

不对 `proc.mm`、`proc.tf`、`proc.kstack` 等字段做额外初始化，也不使用它们。

## 4. 运行队列初始化

对每个算法、每个工作负载，重新声明并初始化一个局部队列：

```c
struct run_queue rq;
memset(&rq, 0, sizeof(rq));
rq.max_time_slice = MAX_TIME_SLICE;
class->init(&rq);
```

`rq.max_time_slice` 必须在 `init()` 之前设置为 `MAX_TIME_SLICE`，不能依赖某个算法的 `init()` 设置它；`init()` 之后应满足 `rq.proc_num == 0`。对 Stride，`rq.lab6_run_pool == NULL`；对链表算法，`list_empty(&rq.run_list)` 为真。

## 5. 测试执行的时机

`sched_init()` 在 `proc_init()` 之前调用，此时 `current`、`idleproc`、`initproc` 均未建立，不能使用任何依赖真实进程的接口。bench 只操作局部队列和 mock 进程，不做上下文切换，因此必须完全避开 `current`、`proc_run()` 和 `schedule()`。

## 6. 输出与格式限制

内核 `cprintf()` 支持 `%d`、`%u`、`%s`、`%x` 等整数/字符串格式，不支持 `%f`。测试中的平均值必须用“乘以 10 的整数”表示，例如平均等待 3.2 个节拍输出为 `avg_wait_x10=32`，由报告端除以 10。不要使用 `printf`、`sprintf` 或浮点运算。

## 7. 评分测试的注入方式

`inject.py` 会在 `sched_init()` 函数体末尾追加：

```c
test_lab6_rr_scheduler();
test_lab6_stride_scheduler();
```

本提示词新增的 `#ifdef LAB6_SCHED_BENCH` 块也位于 `sched_init()` 末尾；默认评分构建不定义该宏，因此不会执行 bench。不要修改注入点、测试文件或评分脚本。


[GUARANTEE]

## 1. 新文件

- `code/kern/schedule/sched_bench.h`：
  ```c
  #ifndef __KERN_SCHEDULE_SCHED_BENCH_H__
  #define __KERN_SCHEDULE_SCHED_BENCH_H__
  void sched_bench_run(void);
  #endif
  ```
- `code/kern/schedule/sched_bench.c`：实现 `void sched_bench_run(void);`，内部全部为 `static`。

## 2. 内部数据结构

至少包含：

```c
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
```

`BENCH_TASKS` 固定为 5；`bench_job.proc` 是 mock 进程本体，`bench_job` 中的统计字段只用于测试，不写回 `proc`。

## 3. 工作负载

必须实现以下三个工作负载，任务编号、到达时间、执行长度、优先级必须完全一致：

```text
W1_mixed（同时到达、长短混合、不同优先级）：
  pid 1: arrival 0, burst 8,  priority 1
  pid 2: arrival 0, burst 4,  priority 2
  pid 3: arrival 0, burst 9,  priority 3
  pid 4: arrival 0, burst 5,  priority 4
  pid 5: arrival 0, burst 2,  priority 5

W2_staggered（陆续到达、优先级相同）：
  pid 1: arrival 0, burst 6,  priority 1
  pid 2: arrival 2, burst 3,  priority 1
  pid 3: arrival 4, burst 8,  priority 1
  pid 4: arrival 6, burst 2,  priority 1
  pid 5: arrival 8, burst 4,  priority 1

W3_priority（同时到达、执行长度相同且较长、优先级递增）：
  pid 1: arrival 0, burst 100, priority 1
  pid 2: arrival 0, burst 100, priority 2
  pid 3: arrival 0, burst 100, priority 3
  pid 4: arrival 0, burst 100, priority 4
  pid 5: arrival 0, burst 100, priority 5
```

## 4. 算法执行顺序

每个工作负载依次运行以下五个算法，顺序固定：

```text
FIFO_scheduler
SJF_scheduler
PRIO_scheduler
RR_scheduler
stride_scheduler
```

每个算法使用独立的 `struct run_queue` 和独立的 `struct bench_job jobs[BENCH_TASKS]`，不能复用上一个算法的队列或统计值。


[SPECIFICATION]

## 1. 单次模拟流程

对每个“工作负载 × 算法”执行：

```text
1. 重置 5 个 bench_job：
   - proc 按 [RELY] 第 3 节初始化；
   - remaining = burst；
   - start = 0xFFFFFFFF；
   - finish = wait = turn = response = window_cpu = 0；
   - queued = done = 0；
   - 看门狗保险：burst 必须大于 0。
2. 初始化局部 rq，调用 class->init(&rq)。
3. now = 0；completed = 0；current = NULL；switches = 0。
4. while (completed < BENCH_TASKS && now < BENCH_MAX_TICKS)：
   a. 到达处理：对所有 arrival == now 且 !queued 的任务，调用
      class->enqueue(&rq, &job->proc)，置 queued = 1。
   b. 如果 current == NULL：
      - next = class->pick_next(&rq)；
      - 若 next != NULL：class->dequeue(&rq, next)；current = next；
        switches++；若该任务 start == 0xFFFFFFFF，置 start = now；
      - 若 next == NULL：now++ 后继续下一轮（若已完成则退出）。
   c. 运行一个节拍：
      - 找到 current 对应的 bench_job（可用 pid 匹配或指针反推）；
      - job->remaining--；
      - 如果 now < BENCH_WINDOW，job->window_cpu++；
      - 如果 now < BENCH_TRACE_MAX，trace[now] = '0' + (job->pid % 10)；
      - 调用 class->proc_tick(&rq, current)；
      - now++。
   d. 完成判断：若 job->remaining == 0：
      - job->finish = now；
      - job->done = 1；completed++；current = NULL；
      - 不把该任务重新入队；继续下一轮（下一轮会立即 pick_next，不再额外 now++）。
   e. 时间片判断：若 current != NULL 且 current->need_resched 为真：
      - current->need_resched = 0；
      - class->enqueue(&rq, current)（仍然可运行，remaining > 0）；
      - next = class->pick_next(&rq)；
      - class->dequeue(&rq, next)；
      - 若 next != current，switches++；
      - current = next；若其 start == 0xFFFFFFFF，置 start = now。
5. 结束后断言：
   - completed == BENCH_TASKS；
   - rq.proc_num == 0；
   - 对链表算法 list_empty(&rq.run_list) 为真；
   - 对 Stride，rq.lab6_run_pool == NULL。
   若 now 达到 BENCH_MAX_TICKS 仍未完成，输出 [bench] ERROR 行并返回，不得死循环。
6. 计算统计量并输出。
```

**关键约束：**

- `pick_next()` 只返回候选者；模拟器必须显式调用 `dequeue()`，不能假设 `pick_next()` 已经把进程摘除。
- 非抢占算法（FIFO/SJF/优先级）的 `proc_tick()` 不会设置 `need_resched`，因此 current 会一直运行到 `remaining == 0`；这是预期行为，不能由模拟器额外强制时间片轮转。
- RR/Stride 的 `proc_tick()` 在时间片耗尽后设置 `need_resched`；模拟器必须按第 4.e 步重新入队并选择下一进程。
- 只有当前进程不在队列中；入队前它的 `proc->rq` 必须为 `NULL`。
- 一个节拍只运行一个任务，不模拟多核。
- 不修改 mock 进程的 `lab6_burst`、`lab6_priority` 或 `lab6_stride`，除了调度类自身的合法更新（Stride 在 `pick_next()` 中更新 stride）。
- `trace` 数组长度为 `BENCH_TRACE_LEN`，初始化为 `'\0'`；只为前 `BENCH_TRACE_MAX` 个执行节拍写字符，避免长负载输出过长；最终按 C 字符串输出。

## 2. 指标定义

对每个任务：

```text
wait_i     = finish_i - arrival_i - burst_i
turn_i     = finish_i - arrival_i
response_i = start_i - arrival_i
```

其中 `start_i` 是首次被 `pick_next()` 选中并开始运行的时刻；若任务从未运行，说明模拟失败。

汇总指标：

```text
avg_wait_x10   = (sum(wait_i)     * 10) / BENCH_TASKS
avg_turn_x10   = (sum(turn_i)     * 10) / BENCH_TASKS
avg_resp_x10   = (sum(response_i) * 10) / BENCH_TASKS
max_wait       = max(wait_i)
switches       = 第 1 节中累计的调度切换次数
window_cpu[j]  = 每个任务在 [0, BENCH_WINDOW) 内运行的节拍数
trace          = 从 now=0 开始、最多 BENCH_TRACE_MAX 个节拍的 pid 序列
```

`switches` 的计数规则：

- 第一次把某个任务装入 `current` 时计 1；
- 每次装入的 `current` 与上一个不同计 1；
- 同一任务在“只有一个可运行任务”的情况下被重新选中，不计为新的切换；
- 任务完成后装入下一个任务计 1。

## 3. 输出格式

每个工作负载先打印一行标题，然后每个算法打印：

```text
[bench] ===== workload W1_mixed =====
[bench] algo=FIFO_scheduler avg_wait_x10=134 avg_turn_x10=190 avg_resp_x10=134 max_wait=26 switches=5
[bench]   cpu50=[8,4,9,5,2]
[bench]   job pid=1 arr=0 burst=8 prio=1 start=0 finish=8 wait=0 turn=8
[bench]   job pid=2 arr=0 burst=4 prio=2 start=8 finish=12 wait=8 turn=12
[bench]   job pid=3 arr=0 burst=9 prio=3 start=12 finish=21 wait=12 turn=21
[bench]   job pid=4 arr=0 burst=5 prio=4 start=21 finish=26 wait=21 turn=26
[bench]   job pid=5 arr=0 burst=2 prio=5 start=26 finish=28 wait=26 turn=28
[bench]   trace=1111111122223333333334444455
```

格式要求：

- 算法名必须直接取 `class->name`，不要手写别名。
- `cpu50` 按 pid 1..5 的顺序输出，逗号分隔，不加空格。
- 每个 `job` 行的字段顺序固定为 `pid arr burst prio start finish wait turn`。
- `trace` 只包含 pid 的个位数字，长度等于 `min(实际模拟节拍数, BENCH_TRACE_MAX)`。
- 每组结果之间不需要空行；一行一个 `[bench]` 前缀，便于 `grep '^\[bench\]'` 提取。
- 不输出浮点数，不输出未定义的统计值。

## 4. 输出中的可验证现象

实现完成后，结果应至少表现出下列定性特征；如果不符合，应检查模拟流程而不是修改算法去迎合测试：

- `W1_mixed`：FIFO 按 pid 1→2→3→4→5 顺序执行，长任务形成明显等待；SJF 先执行 burst 最小的 pid 5，再依次执行 pid 2、pid 4、pid 1、pid 3，平均等待显著低于 FIFO；优先级调度按优先级 5→4→3→2→1 执行。
- `W2_staggered`：SJF 为非抢占，pid 1 已在运行时不会被后来到达的短任务打断；pid 1 完成后才从队列中选择最短者。
- `W3_priority`：FIFO 与 SJF 在长度相同时按 pid 1→5 的入队顺序执行，`cpu50` 中 pid 1 占满 50 个节拍；优先级调度按 pid 5→1 执行，`cpu50` 中 pid 5 占满 50 个节拍；RR 每个任务在 50 个节拍内各获得约 10 个节拍；Stride 在 `[0,50)` 窗口内应让高优先级任务获得更多节拍，长期比例接近 1:2:3:4:5。由于任务在 100 个节拍后才完成，窗口不会覆盖全部任务，因此可以观察调度份额而不是“每个任务最终都跑完自己的 burst”。
- RR 与 FIFO 在 `W1_mixed` 上不应给出完全相同的轨迹：RR 每 5 个节拍切换一次，FIFO 一直运行到任务完成。

这些现象用于人工核对；不要把它们写成 `assert` 的硬编码预期，以免算法细节变化时误报。只对队列不变量和“全部任务完成”做断言。

## 5. 与默认构建、评分的关系

- 默认构建不定义 `LAB6_SCHED_BENCH`，`sched_bench.c` 仍会参与编译，但 `sched_bench_run()` 不被调用；启动输出中不应出现 `[bench]`。
- 评分构建由 `inject.py` 注入 RR/Stride 测试，未定义 `LAB6_SCHED_BENCH`，因此 bench 不会执行，不影响 `[Test RR Scheduler] PASS` 与 `[Test Stride Scheduler] PASS`。
- 不得为了运行 bench 修改 `sched_init()` 的默认调度类，也不得删除或注释注入测试。

## 6. 验证要求

1. **单文件编译：**
   ```
   make -B obj/kern/schedule/sched_bench.o
   ```
   记录真实输出；随后完整构建，确认 `sched.c` 的 include 与 `#ifdef` 块没有破坏默认链接。
2. **默认构建：**
   ```
   make clean
   make
   ```
   确认编译成功，且不定义宏时没有 `[bench]` 输出。
3. **带宏运行：**
   ```
   make clean
   make DEFS+=-DLAB6_SCHED_BENCH
   make QEMU="$QEMU411" DEFS+=-DLAB6_SCHED_BENCH qemu
   ```
   或在一次命令中完成构建与运行：
   ```
   make QEMU="$QEMU411" DEFS+=-DLAB6_SCHED_BENCH qemu
   ```
   记录 `sched class: stride_scheduler` 之后的全部 `[bench]` 输出；QEMU 不会自动退出，可在看到三组工作负载输出后按 `Ctrl-A X` 退出，或使用 `timeout` 限制运行时间。
4. **结果完整性检查：**
   - 输出应包含 `W1_mixed`、`W2_staggered`、`W3_priority` 三组；
   - 每组应包含 `FIFO_scheduler`、`SJF_scheduler`、`PRIO_scheduler`、`RR_scheduler`、`stride_scheduler` 五个算法；
   - 每组 5 条 `job` 行；
   - 每个算法的 `cpu50` 总和为 `min(BENCH_WINDOW, 该负载的完成时刻)`；W1、W2 在 50 个节拍内全部完成，总和分别为 28、23；W3 的总和为 50；
   - 不出现 `[bench] ERROR`。
5. **`make grade`：** 保留真实输出，确认 bench 代码未改变 RR/Stride 的测试结果。如果 `make grade` 存在与本次改动无关的既有错误，应如实记录，不得修改测试、评分脚本或注入逻辑。
6. **区分结论：** “单文件编译通过”“完整链接通过”“带宏 QEMU 运行输出完整”“默认构建无 bench 输出”“评分通过”是不同层次的结论，未执行的项目不得写成通过。
