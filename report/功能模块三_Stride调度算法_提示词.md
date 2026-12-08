# Lab6 功能模块三：Stride Scheduling 调度算法提示词

**负责人：** 2410826-马伊汀。


[PROMPT]

**任务：** 在当前 RISC-V ucore Lab6 工程的 `D:/OS_lab/OS_lab/code/kern/schedule/default_sched_stride.c` 中实现完整的 Stride Scheduling 调度模块。使用 `libs/skew_heap.h` 提供的斜堆作为优先队列，按进程的 `lab6_stride` 选择最小者运行，并按进程优先级 `lab6_priority` 计算步长更新 `lab6_stride`，使长期获得的 CPU 时间与优先级成正比。完成六个算法函数，并定义 `stride_sched_class` 接入现有统一调度框架；随后在 `code/kern/schedule/sched.c` 的 `sched_init()` 中把当前调度类切换为 `stride_sched_class`。

**操作要求：** 在明确要求执行本提示词时，必须修改工程中的实际文件，不能只输出示例代码。先读取当前代码及下列依赖，再修改。

1. 在 `code/kern/schedule/default_sched_stride.c` 的 `//lab6 function3 YOUR CODE` 标记之后补充本模块实现。
   - 保留该框架补充提示注释，不删除、不改写、不移动；在新增代码上方另加一行 `//lab6 function3 2410826` 标明归属。
   - 六个算法函数保持 `static`；`stride_sched_class` 作为非 `static` 的外部对象定义。
   - 在本文件内定义 `BIG_STRIDE`（取值 `0x7FFFFFFF`），不要放到头文件，也不要新增其他全局变量。
2. 在 `code/kern/schedule/sched.c` 的 `sched_init()` 中，仅把
   `sched_class = &default_sched_class;`
   改为
   `sched_class = &stride_sched_class;`
   并在该行上方保留/新增 `//lab6 function3 2410826` 注释。`sched_init()` 的其他语句、顺序、`default_sched_class` 的定义都必须保持不变。
3. 不修改 `sched.h`、`default_sched.h`、`default_sched.c`（RR）、`proc.[ch]`、`trap.c`、`tools/` 下的测试与评分脚本、构建配置，不提交或推送 Git。`default_sched.h` 已声明 `extern struct sched_class stride_sched_class;`，不要重复声明或修改头文件。
4. 不实现 RR、多核负载均衡、优先级队列分级或新系统调用；不新增本文件之外的辅助函数、全局状态或动态内存分配。

**输出要求：** 依据下列 `[RELY]`、`[GUARANTEE]`、`[SPECIFICATION]`，以工程真实定义为准实现。修改完成后说明：`BIG_STRIDE` 的取值理由、无符号 stride 溢出的比较方式、零优先级处理、斜堆入队/出队/选择的过程、时间片维护、`rq`/`proc_num`/`lab6_run_pool` 的一致性，以及 `sched_init()` 的切换位置。报告实际执行过的编译与运行结果，区分“单文件编译”“完整链接”“QEMU 运行”“make grade”；未执行或被依赖阻塞的检查必须如实说明，不得修改测试、伪造 PASS 信息或添加空桩绕过依赖。

[RELY]

先读取 `code/kern/schedule/default_sched_stride.c`、`default_sched.h`、`sched.h`、`sched.c`、`code/kern/process/proc.h`、`proc.c`、`code/libs/skew_heap.h`、`assert.h` 和 `code/tools/test_lab6.c`、`grade.sh`。以下内容以真实定义为准。

## 1. 调度类与运行队列

`sched.h` 中：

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
    skew_heap_entry_t *lab6_run_pool;   // 斜堆根节点
};
```

Stride 使用 `lab6_run_pool` 组织斜堆，不使用 `run_list` 选择进程（可在 `init` 中初始化 `run_list`，但不得依赖它）。

## 2. 进程字段与链表/斜堆接口

`proc_struct` 中与本任务相关：

```c
struct run_queue *rq;
list_entry_t run_link;
int time_slice;
volatile bool need_resched;
skew_heap_entry_t lab6_run_pool;
uint32_t lab6_stride;
uint32_t lab6_priority;
```

- `alloc_proc()` 已初始化：`rq = NULL`、`run_link` 自指、`time_slice = 0`、`lab6_run_pool` 经 `skew_heap_init`、`lab6_stride = 0`、`lab6_priority = 1`。
- `lab6_set_priority()` 会把传入的 0 修正为 1，但仍需在除法前防御 `lab6_priority == 0`。
- `le2proc(le, member)` 可由 `skew_heap_entry_t *` 反推出 `struct proc_struct *`，成员名为 `lab6_run_pool`。

`skew_heap.h` 的接口：

```c
typedef int (*compare_f)(void *a, void *b);

static inline void skew_heap_init(skew_heap_entry_t *a);
static inline skew_heap_entry_t *
skew_heap_insert(skew_heap_entry_t *a, skew_heap_entry_t *b, compare_f comp);
static inline skew_heap_entry_t *
skew_heap_remove(skew_heap_entry_t *a, skew_heap_entry_t *b, compare_f comp);
```

语义要点：
- `compare_f` 的返回值约定与 `skew_heap_merge` 一致：`comp(a, b) == -1` 表示 `a` 优先（成为根），`0` 相等，`1` 表示 `b` 优先。
- `skew_heap_insert()` 会先对 `b` 执行 `skew_heap_init()`，再合并；插入后必须用返回值更新 `rq->lab6_run_pool`。
- `skew_heap_remove()` 返回删除后的新根，必须用返回值更新 `rq->lab6_run_pool`；删除不改变被删节点的其他进程字段。
- 优先队列为空时根为 `NULL`。

## 3. 框架调用约定

- 当前正在运行的普通进程不在运行队列中。`wakeup_proc()` 把非当前进程入队；`schedule()` 在必要时把仍可运行的当前进程重新入队，然后调用一次 `pick_next()`，再对选中进程调用 `dequeue()`。
- `pick_next()` 只返回候选进程，**不得**在本函数中把进程移出斜堆；出队由框架随后调用 `dequeue()` 完成。
- 框架在入队前过滤 idle，并在 `pick_next()` 返回 `NULL` 时回退到 idle；Stride 不得把 idle 入队或在空队列时返回 idle。
- 时钟中断已逐节拍调用 `sched_class_proc_tick(current)`，由框架转交给当前调度类的 `proc_tick()`。该接口只消耗时间片、设置 `need_resched`，不直接切换进程。
- 运行中的进程已从队列取出，因此 `proc_tick()` 不得要求 `proc->rq == rq` 或要求其仍在斜堆中。
- 单核下队列操作由框架关中断保护；Stride 不新增中断开关、锁或 `schedule()` 调用。
- `sched_init()` 在调用 `init()` 之前已设置 `rq->max_time_slice = MAX_TIME_SLICE`（当前为 5）。

## 4. 评分测试的实际约束（必须兼容）

`tools/test_lab6.c` 中的 `test_lab6_stride_scheduler()` 会在 `sched_init()` 末尾被注入执行，行为如下：

1. 校验 `stride_sched_class.name` 与字符串 `"stride_scheduler"` **完全相等**（小写），五个函数指针均非空。
2. 对 `memset` 清零后的栈上 `struct run_queue test_rq` 直接调用 `init()`，随后断言 `proc_num == 0`、`lab6_run_pool == NULL`。此时 `test_rq.max_time_slice == 0`。
3. 用 `memset` 清零并仅调用 `skew_heap_init(&proc->lab6_run_pool)` 构造两个 mock 进程：`pid=101, priority=1, stride=0` 和 `pid=102, priority=2, stride=100`。它们的 `state` 为 0（`PROC_UNINIT`），`run_link` 未初始化，`rq` 为 `NULL`。
4. 依次 `enqueue` 两个进程，断言 `proc_num` 递增、`lab6_run_pool` 非空。
5. 调用 `pick_next()`，断言返回 `pid == 101`（stride 最小），且此后 `mock_proc1.lab6_stride > 0`。
6. 手动把 `mock_proc1.time_slice = 1`、`need_resched = 0` 后调用 `proc_tick()`，断言 `time_slice == 0` 且 `need_resched == 1`。
7. 依次 `dequeue` 两个进程，断言 `proc_num` 归零、`lab6_run_pool == NULL`。

因此，实现必须满足：
- 调度类名严格为 `"stride_scheduler"`。
- `init()` 能在 `max_time_slice == 0` 的队列上正常工作。
- `enqueue()` 不得断言 `rq->max_time_slice > 0`，不得断言 `proc->state == PROC_RUNNABLE`，不得断言 `run_link` 已 `list_init`（mock 的 `run_link` 是清零的）。可以断言 `proc != NULL && rq != NULL`；`assert(proc->rq == NULL)` 在 mock 上成立，但非必需。
- `dequeue()` 只用斜堆删除，不依赖 `run_link`。
- 不得识别测试 PID、按测试对象特判或绕过通用规则。

## 5. Stride 规则与溢出

- 每个进程维护 `lab6_stride`（当前调度权）和步长 `pass = BIG_STRIDE / priority`。
- 调度时选择斜堆中 `stride` 最小的进程；选中后执行 `proc->lab6_stride += pass`，再返回该进程。
- `lab6_stride` 是 `uint32_t`，理论值不断增大，会回绕。若当前队列中最大、最小 stride 之差不超过最大步长，而最大步长又不超过 `BIG_STRIDE`，则 `(int32_t)(a->stride - b->stride)` 能给出正确的相对大小。因此 `BIG_STRIDE` 取 `0x7FFFFFFF`（2^31−1），并用有符号差值比较，而不是直接比较两个无符号值。
- `BIG_STRIDE` 在工程中未定义，必须在本文件内定义。

[GUARANTEE]

实现以下五个内部接口（`static`，签名与调度类成员一致）与一个比较函数：

```c
static int proc_stride_comp_f(void *a, void *b);
static void stride_init(struct run_queue *rq);
static void stride_enqueue(struct run_queue *rq, struct proc_struct *proc);
static void stride_dequeue(struct run_queue *rq, struct proc_struct *proc);
static struct proc_struct *stride_pick_next(struct run_queue *rq);
static void stride_proc_tick(struct run_queue *rq, struct proc_struct *proc);
```

定义以下外部调度类对象：

```c
struct sched_class stride_sched_class;
```

其 `name` 为 `"stride_scheduler"`，`init`、`enqueue`、`dequeue`、`pick_next`、`proc_tick` 分别绑定上述函数。不新增其他公开接口，不重复定义已有结构体或接口。

[SPECIFICATION]

## 1. proc_stride_comp_f

**Pre-Condition：** `a`、`b` 指向有效的 `skew_heap_entry_t`，且分别是某个有效 `proc_struct` 的 `lab6_run_pool` 成员。

**Post-Condition：** 返回 `-1` 表示 `a` 对应进程的 stride 更小（更优先），`1` 表示 `b` 更小，`0` 表示两者相等。函数不修改任何进程或队列状态。

**Case 1：无符号回绕。** 用 `int32_t c = (int32_t)(p->lab6_stride - q->lab6_stride);` 比较，不能写成 `p->lab6_stride > q->lab6_stride`。

**Requirements：** 使用 `le2proc(a, lab6_run_pool)` 取回进程；返回值的 `-1/0/1` 约定必须与 `skew_heap_merge` 的语义一致（`-1` 表示 `a` 成为根）。

## 2. stride_init

**Pre-Condition：** `rq` 指向有效的运行队列对象，可以是刚清零的局部队列，当前无并发访问。

**Post-Condition：** `rq->lab6_run_pool == NULL`；`rq->proc_num == 0`；`run_list` 可选地通过 `list_init()` 初始化为空链表。不改变 `max_time_slice`，不依赖其取值，不创建进程、不分配内存。

**Requirements：** 必须显式设置 `lab6_run_pool` 和 `proc_num`，不能假设调用前内存已清零；不得断言 `max_time_slice > 0`。

## 3. stride_enqueue

**Pre-Condition：** `rq` 已初始化；`proc` 为有效进程，且当前不在任何运行队列中（`proc->rq == NULL`）；调用方保证无并发修改。

**Post-Condition：** 进程通过 `skew_heap_insert(rq->lab6_run_pool, &proc->lab6_run_pool, proc_stride_comp_f)` 插入运行队列，并用返回值更新 `rq->lab6_run_pool`；`proc->rq = rq`；`rq->proc_num` 恰好增加一次；时间片规则如下。

**Case 1：时间片无效。** 若 `proc->time_slice <= 0`，将其设为 `rq->max_time_slice`。
**Case 2：时间片超过上限。** 若 `proc->time_slice > rq->max_time_slice`，将其重置为 `rq->max_time_slice`。
**Case 3：时间片仍有有效剩余。** 保留 `0 < time_slice <= max_time_slice` 的值，不因入队重新补满。
**Case 4：`max_time_slice == 0`（评分单测场景）。** 上述规则应正常执行且不报错，不得断言其为正。

**Requirements：** 插入顺序不影响正确性（斜堆按 stride 排序）；不清除或额外设置 `need_resched`；不改变进程状态、优先级或 stride；不调用 `skew_heap_init` 之外的方式手工挂接节点（`skew_heap_insert` 已会初始化节点）。

## 4. stride_dequeue

**Pre-Condition：** `proc` 已在由 `rq` 维护的斜堆中，`rq->proc_num > 0`，调用方保证无并发修改。

**Post-Condition：** 通过 `skew_heap_remove(rq->lab6_run_pool, &proc->lab6_run_pool, proc_stride_comp_f)` 删除节点，并用返回值更新 `rq->lab6_run_pool`；`proc->rq = NULL`；`rq->proc_num` 恰好减少一次。删除最后一个进程后 `lab6_run_pool == NULL`。

**Case 1：删除根节点。** 以合并后的子树作为新根。
**Case 2：删除非根节点。** `skew_heap_remove` 返回原根，必须原样更新 `rq->lab6_run_pool`。
**Case 3：重复出队或计数为 0。** 不使无符号计数下溢，不做重复删除。

**Requirements：** 不重置 `time_slice`、`lab6_stride` 或 `lab6_priority`；不释放进程控制块；不调用调度器；不依赖 `run_link`。

## 5. stride_pick_next

**Pre-Condition：** `rq` 已初始化，`lab6_run_pool` 与 `proc_num` 一致，无并发修改。

**Post-Condition：** 空队列时返回 `NULL`；非空时返回 `lab6_run_pool` 根节点对应的进程，并在返回前按 `pass = BIG_STRIDE / priority` 更新其 `lab6_stride`。不得从斜堆中移除该进程，不得修改 `proc_num`。

**Case 1：空队列。** 直接返回 `NULL`，不返回 idle。
**Case 2：优先级为 0。** 除数为 0 属于未定义行为，必须先把有效优先级取为 1（可临时修正 `proc->lab6_priority = 1`，或在计算中按 1 处理）。
**Case 3：正常选择。** 更新后的 `lab6_stride` 必须严格增大（在测试中的 `priority = 1`、`stride = 0` 情形下更新后应大于 0）。

**Requirements：** 每次调用只更新一次 stride；不改变其他进程；不操作 `run_link`；不提前出队（框架随后会调用 `dequeue()`）。

## 6. stride_proc_tick

**Pre-Condition：** `rq` 为有效队列，`proc` 为当前收到时钟节拍的有效普通进程（运行中已出队）。

**Post-Condition：** 若 `proc->time_slice > 0`，减少一次；当 `proc->time_slice <= 0` 时设置 `proc->need_resched = 1`。不修改斜堆、`proc_num`、`rq` 归属、stride、优先级或进程状态。

**Case 1：剩余时间片大于 1。** 减一，不新增调度请求。
**Case 2：剩余时间片恰为 1。** 减至 0 并设置 `need_resched = 1`。
**Case 3：已为 0 或负数。** 不再递减，直接设置 `need_resched = 1`。

**Requirements：** 不补时间片、不移动进程、不调用 `schedule()` 或 `proc_run()`；`rq` 未使用时可用 `(void)rq;` 消除告警。

## 7. 调度类注册与 sched_init 切换

**Post-Condition：** `stride_sched_class` 的名称严格为 `"stride_scheduler"`，五个回调全部有效；`sched_init()` 中的 `sched_class` 指向 `stride_sched_class`，`default_sched_class` 的定义保留（评分测试仍直接使用它）。系统启动时打印的调度类名为 `stride_scheduler`。

**Requirements：** 只修改 `sched_init()` 中赋值那一行及归属注释；不改动 `timer_list`、`__rq`、`max_time_slice` 设置和 `init()` 调用顺序；不改变 `default_sched.c` 中的 `default_sched_class`。

## 8. 验证要求

1. 静态核对：六个函数的签名、调度类名称与回调绑定、斜堆插入/删除的返回值是否用于更新 `rq->lab6_run_pool`、`proc_num` 与 `proc->rq` 是否同步、零优先级与空队列分支、溢出比较方式；确认 `//lab6 function3 YOUR CODE` 注释保留、`//lab6 function3 2410826` 已添加。
2. 在 WSL 的工程 `code` 目录、工具链环境已配置的条件下执行：
   `make -B obj/kern/schedule/default_sched_stride.o`
   记录真实的编译结果与诊断信息。
3. 完成模块一、模块二的前置代码后，构建并运行 `priority` 程序：先 `make build-priority`，再 `make QEMU="$QEMU411" qemu`。确认输出中出现 `sched class: stride_scheduler`、`set priority to 5` 到 `set priority to 1`、`main: wait pids over`、`init check memory pass.`，并记录各 `child pid ... acc ...` 与 `sched result:` 行。各子进程累计计算量应大致随优先级递增（例如 `sched result: 1 1 2 2 3` 量级），不能要求完全精确。
4. 执行 `make grade`，保留真实输出，确认 `[Test RR Scheduler] PASS` 与 `[Test Stride Scheduler] PASS` 同时出现，且 `priority` 的检查项通过。不得删除、修改或绕过注入的测试代码来取得 PASS。
5. 区分“单文件编译通过”“完整构建通过”“QEMU 行为符合预期”“评分通过”，未执行的项目不得写成通过。
