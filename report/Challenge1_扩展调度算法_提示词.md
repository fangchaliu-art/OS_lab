# Lab6 Challenge 1：扩展基本调度算法提示词（FIFO / SJF / 优先级）

**负责人：** 2410439-吴佳璐。

**前置版本：** 乙（2410826-马伊汀）已完成 RR 与 Stride 的版本。本提示词只在其基础上新增算法，不重写、不替换 RR 与 Stride。


[PROMPT]

**任务：** 在当前 RISC-V ucore Lab6 工程的 `code/kern/schedule/` 下新增三个相互独立的调度类：先来先服务 FIFO/FCFS、非抢占式短作业优先 SJF、非抢占式优先级调度。三个算法都实现现有的五项 `sched_class` 回调，并分别定义外部调度类对象。为 SJF 增加作业长度字段 `lab6_burst` 以及用户态设置接口 `lab6_setburst()`，使进程可以声明预计执行长度。`sched_init()` 仍保持选择 `stride_sched_class`，本提示词不改变系统默认调度算法，也不要求新增算法在系统启动时接管全局调度。

**操作要求：** 在明确要求执行本提示词时，必须修改工程中的实际文件，不能只输出示例代码。先读取当前代码及下列依赖，再修改。

1. 新建 `code/kern/schedule/default_sched_fifo.c`、`default_sched_sjf.c`、`default_sched_prio.c`，分别实现 FIFO、SJF、优先级三个调度类。
   - 每个新文件顶部先写一行 `//lab6 challenge1 2410439`，再写本模块的中文说明注释。
   - 所有算法函数保持 `static`；三个调度类对象 `fifo_sched_class`、`sjf_sched_class`、`prio_sched_class` 作为非 `static` 的外部对象定义。
   - 三个算法都只使用 `run_queue.run_list` 组织可运行进程，不使用 `lab6_run_pool`，不修改斜堆。
2. 在 `code/kern/schedule/default_sched.h` 中补充三个外部声明，放在已有 `default_sched_class`、`stride_sched_class` 声明之后：
   ```c
   extern struct sched_class fifo_sched_class;
   extern struct sched_class sjf_sched_class;
   extern struct sched_class prio_sched_class;
   ```
   只增加声明，不改动已有声明和头文件保护宏。
3. 在 `code/kern/process/proc.h` 的 `struct proc_struct` 中，在 `lab6_priority` 之后增加：
   ```c
   uint32_t lab6_burst;
   ```
   并在 `code/kern/process/proc.c` 的 `alloc_proc()` 中、已有 `lab6_priority = 1;` 之后增加 `proc->lab6_burst = 0;`。`0` 表示“未声明预计执行长度”，由 SJF 按最长任务处理，不能让未声明任务因为取值为 0 而被错误地优先调度。
4. 增加用户态设置作业长度的系统调用：
   - 在 `code/libs/unistd.h` 中增加 `#define SYS_lab6_set_burst 254`，不要移动或修改已有的 `SYS_lab6_set_priority 255`。
   - 在 `code/kern/syscall/syscall.c` 中增加 `sys_lab6_set_burst()` 的声明、`syscalls[]` 表项和函数实现，调用 `lab6_set_burst((uint32_t)arg[0])`，返回 0，不打印任何内容。
   - 在 `code/kern/process/proc.h` 中声明 `void lab6_set_burst(uint32_t burst);`，在 `proc.c` 中实现：把 `current->lab6_burst` 设置为传入值，不做打印、不做除零运算、不修改其他字段。
   - 在 `code/user/libs/syscall.h`、`code/user/libs/syscall.c`、`code/user/libs/ulib.h`、`code/user/libs/ulib.c` 中按现有 `lab6_set_priority` 的写法补充 `sys_lab6_set_burst()` 与 `lab6_setburst()` 封装。
5. 对已有文件的修改，用固定格式的注释块包围新增代码：
   ```c
   // ==================== 吴佳璐新增：说明 ====================
   ...
   // ==================== 吴佳璐新增结束 ====================
   ```
   原有英文注释保留；新增注释使用中文。
6. 不修改 `default_sched.c`（RR）、`default_sched_stride.c`（Stride）、`sched.c` 的调度类选择、`sched.h` 的调度类接口、`trap.c`、`proc.c` 中除 `alloc_proc()` 和新增 `lab6_set_burst()` 之外的其他函数、`tools/` 下的测试与评分脚本、`Makefile`、构建配置。不提交或推送 Git。
7. 不实现抢占式 FIFO、抢占式 SJF、抢占式优先级、多级反馈队列、多核负载均衡或运行时切换调度类；不新增动态内存分配、全局运行队列或其他全局状态。三个算法都只处理框架交付的普通进程，不把 idle 入队，不在空队列时返回 idle。

**输出要求：** 依据下列 `[RELY]`、`[GUARANTEE]`、`[SPECIFICATION]`，以工程真实定义为准实现。修改完成后说明：三种算法的选择规则与差异、FIFO/SJF/优先级为什么采用非抢占语义、`lab6_burst` 的默认值与 0 值处理、优先级相同与优先级为 0 的处理、时间片在三个算法中的作用、`run_link`/`rq`/`proc_num` 的一致性，以及新增系统调用的编号与调用链。报告实际执行过的编译与运行结果，区分“单文件编译”“完整链接”“QEMU 运行”“make grade”；未执行或被依赖阻塞的检查必须如实说明，不得修改测试、伪造 PASS 信息或添加空桩绕过依赖。`make grade` 如存在与本次改动无关的既有错误，应保留原始输出并说明，不得为了让评分通过而修改注入测试或评分脚本。


[RELY]

先读取 `code/kern/schedule/default_sched.c`、`default_sched_stride.c`、`default_sched.h`、`sched.h`、`sched.c`、`code/kern/process/proc.h`、`proc.c`、`code/libs/list.h`、`assert.h`、`code/kern/syscall/syscall.c`、`code/libs/unistd.h`、`code/user/libs/syscall.h`、`syscall.c`、`ulib.h`、`ulib.c`，以及 `code/tools/test_lab6.c`、`inject.py`、`grade.sh`。以下内容以真实定义为准。

## 1. 调度类与运行队列

`sched.h` 中已有：

```c
#define MAX_TIME_SLICE 5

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

三个新算法都使用 `run_list`，不操作 `lab6_run_pool`。`proc_num` 必须与链表中实际挂接的进程数一致，`proc->rq` 必须与所在队列一致。

`default_sched.h` 当前已有：

```c
extern struct sched_class default_sched_class;
extern struct sched_class stride_sched_class;
```

## 2. 进程字段与链表接口

`proc_struct` 中与本任务直接相关的字段为：

```c
struct run_queue *rq;
list_entry_t run_link;
int time_slice;
volatile bool need_resched;
skew_heap_entry_t lab6_run_pool;
uint32_t lab6_stride;
uint32_t lab6_priority;
```

本任务新增 `uint32_t lab6_burst;`，表示进程声明的预计执行长度（以时钟节拍计）。`0` 表示未声明，SJF 把它当作最长任务处理；正值才是有效长度。

`alloc_proc()` 当前已经初始化：`rq = NULL`、`run_link` 自指、`time_slice = 0`、`lab6_run_pool` 经 `skew_heap_init`、`lab6_stride = 0`、`lab6_priority = 1`。本任务只追加 `lab6_burst = 0`。

链表接口语义：

- `list_init()` 使节点前后指向自身。
- `list_empty()` 判断头节点是否只指向自身。
- `list_add_before(&rq->run_list, &proc->run_link)` 在头节点之前插入，即插入队尾。
- `list_next(&rq->run_list)` 得到队首节点。
- `list_del_init()` 删除节点并重新初始化为独立节点。
- `le2proc(le, run_link)` 由链表节点反推 `struct proc_struct *`。
- 空队列时不能把头节点转换成进程。

## 3. 框架调用约定

- 当前正在运行的普通进程不在运行队列中。`wakeup_proc()` 把非当前进程入队；`schedule()` 在必要时把仍可运行的当前进程重新入队，调用一次 `pick_next()`，再对选中进程调用 `dequeue()`。
- `pick_next()` 只返回候选进程，不得在本函数中把进程移出链表或修改 `proc_num`；出队由框架随后调用 `dequeue()` 完成。
- 框架在入队前过滤 idle，并在 `pick_next()` 返回 `NULL` 时回退到 idle；新算法不得把 idle 入队，也不得在空队列时返回 idle。
- 时钟中断已逐节拍调用 `sched_class_proc_tick(current)`，由框架转交给当前调度类的 `proc_tick()`。该接口只处理时间片和调度请求，不直接切换进程。
- 运行中的进程已从队列取出，因此 `proc_tick()` 不得要求 `proc->rq == rq` 或要求其仍在链表中。
- 单核下队列操作由框架关中断保护；新算法不新增中断开关、锁或 `schedule()` 调用。
- `sched_init()` 在调用 `init()` 之前已设置 `rq->max_time_slice = MAX_TIME_SLICE`，当前 `MAX_TIME_SLICE` 为 5。

## 4. 现有评分测试的实际约束（必须兼容）

`tools/test_lab6.c` 只直接测试 `default_sched_class` 与 `stride_sched_class`，要求名称分别为 `"RR_scheduler"` 与 `"stride_scheduler"`，并检查五个回调非空。本次新增算法不会替换这两个类，因此不得修改这两个名称、不得修改 RR/Stride 的实现、不得修改 `sched_init()` 当前对 `stride_sched_class` 的选择。

`inject.py` 会把 RR/Stride 测试追加到 `sched_init()` 末尾。新增代码不能引入与 `test_lab6_rr_scheduler`、`test_lab6_stride_scheduler` 同名的符号，也不能修改 `tools/` 下的文件。

## 5. 现有系统调用写法

`code/kern/syscall/syscall.c` 中已有：

```c
static int sys_lab6_set_priority(uint64_t arg[]){
    uint64_t priority = (uint64_t)arg[0];
    lab6_set_priority(priority);
    return 0;
}
static int (*syscalls[])(uint64_t arg[]) = {
    ...
    [SYS_lab6_set_priority]  sys_lab6_set_priority,
};
```

`code/libs/unistd.h` 已有：

```c
#define SYS_lab6_set_priority 255
```

`code/user/libs/syscall.c` 与 `ulib.c` 已有对应的用户态封装。新增系统调用应完全沿用这一结构，编号使用 254，避免与 255 冲突，也避免扩大 `syscalls[]` 的隐式长度。

## 6. 编译与测试环境

- `kern/schedule` 已在 `Makefile` 的 `KSRCDIR` 中，新增的 `.c` 文件会被自动编译，不需要修改 `Makefile`。
- 内核使用 `cprintf()`，支持 `%d`、`%u`、`%s`、`%x`，不支持浮点格式；新增代码不要使用 `%f`。
- `make grade` 目前可能存在与本次扩展无关的既有错误；本任务不得通过修改 `tools/test_lab6.c`、`inject.py`、`grade.sh` 来规避。


[GUARANTEE]

## 1. FIFO 调度类（`default_sched_fifo.c`）

实现以下内部函数与外部对象：

```c
static void fifo_init(struct run_queue *rq);
static void fifo_enqueue(struct run_queue *rq, struct proc_struct *proc);
static void fifo_dequeue(struct run_queue *rq, struct proc_struct *proc);
static struct proc_struct *fifo_pick_next(struct run_queue *rq);
static void fifo_proc_tick(struct run_queue *rq, struct proc_struct *proc);

struct sched_class fifo_sched_class;
```

`name` 为 `"FIFO_scheduler"`，五个回调分别绑定上述函数。

## 2. SJF 调度类（`default_sched_sjf.c`）

实现以下内部函数与外部对象：

```c
static void sjf_init(struct run_queue *rq);
static void sjf_enqueue(struct run_queue *rq, struct proc_struct *proc);
static void sjf_dequeue(struct run_queue *rq, struct proc_struct *proc);
static struct proc_struct *sjf_pick_next(struct run_queue *rq);
static void sjf_proc_tick(struct run_queue *rq, struct proc_struct *proc);

struct sched_class sjf_sched_class;
```

`name` 为 `"SJF_scheduler"`，五个回调分别绑定上述函数。

## 3. 优先级调度类（`default_sched_prio.c`）

实现以下内部函数与外部对象：

```c
static void prio_init(struct run_queue *rq);
static void prio_enqueue(struct run_queue *rq, struct proc_struct *proc);
static void prio_dequeue(struct run_queue *rq, struct proc_struct *proc);
static struct proc_struct *prio_pick_next(struct run_queue *rq);
static void prio_proc_tick(struct run_queue *rq, struct proc_struct *proc);

struct sched_class prio_sched_class;
```

`name` 为 `"PRIO_scheduler"`，五个回调分别绑定上述函数。

## 4. 新增字段与系统调用

- `struct proc_struct` 增加 `uint32_t lab6_burst;`，`alloc_proc()` 初始化为 0。
- `void lab6_set_burst(uint32_t burst)` 把 `current->lab6_burst` 设为 `burst`，不打印、不修改 `lab6_priority`、`lab6_stride`、`time_slice` 或进程状态。
- `SYS_lab6_set_burst` 固定为 254；内核处理函数返回 0。
- 用户态封装 `lab6_setburst(uint32_t burst)` 只发起系统调用，不打印。

不新增其他公开接口，不重复定义已有结构体或接口，不新增全局运行队列。


[SPECIFICATION]

## 1. 三个算法共有的队列规则

**Pre-Condition：** `rq` 指向有效的运行队列；`proc` 是有效的普通进程；调用方保证入队/出队符合进程状态要求且无并发修改。

**Post-Condition：** 链表、`proc->rq`、`rq->proc_num` 三者保持一致；进程的 `run_link` 在入队前是独立节点，出队后重新成为独立节点。

**共同规则：**

1. `*_init(rq)`：`list_init(&rq->run_list); rq->proc_num = 0; rq->max_time_slice = MAX_TIME_SLICE;`。不初始化或修改 `lab6_run_pool`，不创建进程，不分配内存。
2. `*_enqueue(rq, proc)`：
   - 断言 `rq != NULL`、`proc != NULL`、`proc->rq == NULL`，并确认 `run_link` 未被其他队列挂接。
   - 若 `proc->time_slice <= 0` 或 `proc->time_slice > rq->max_time_slice`，把它重置为 `rq->max_time_slice`；否则保留有效剩余值。
   - 使用 `list_add_before(&rq->run_list, &proc->run_link)` 插入队尾。
   - 设置 `proc->rq = rq`，并使 `rq->proc_num` 恰好增加一次。
   - 不改变进程状态、优先级、`lab6_burst`、`lab6_stride`；不清除或额外设置 `need_resched`。
3. `*_dequeue(rq, proc)`：
   - 断言 `rq != NULL`、`proc != NULL`、`proc->rq == rq`、`rq->proc_num > 0`。
   - 使用 `list_del_init(&proc->run_link)` 删除节点。
   - 设置 `proc->rq = NULL`，并使 `rq->proc_num` 恰好减少一次。
   - 不重置时间片、`lab6_burst`、优先级或 stride；不释放进程控制块；不调用调度器。
4. `*_pick_next(rq)`：
   - 空队列返回 `NULL`，不返回 idle。
   - 只返回候选进程，不删除节点、不修改 `proc_num`、不修改进程字段。
   - 三个算法的选择规则见下。
5. `*_proc_tick(rq, proc)`：
   - 三个算法均为**非抢占式**，本函数不递减 `time_slice`、不设置 `need_resched`、不移动进程、不修改任何队列状态；可以用 `(void)rq;`、`(void)proc;` 消除未使用告警。
   - 这说明 FIFO/SJF/优先级只在进程主动让出 CPU、阻塞、退出等进入 `schedule()` 的时机切换，而不是在每个时间片结束时强制切换。新进程被唤醒时只入队，不抢占当前进程。FIFO 因此不会退化成 RR。

## 2. FIFO 的选择规则

`fifo_pick_next()` 在非空时返回队首节点对应的进程：

```c
return le2proc(list_next(&rq->run_list), run_link);
```

FIFO 按入队顺序服务，先入队的进程先运行。新到达进程排在队尾，不抢占当前进程。FIFO 与 RR 的区别只在于 `fifo_proc_tick()` 不提出重新调度请求。

## 3. SJF 的选择规则

`sjf_pick_next()` 从队首开始遍历 `run_list`，选择有效 `lab6_burst` 最小的进程：

- 有效长度的定义：`proc->lab6_burst == 0` 时按 `0xFFFFFFFFu`（未知/最长）处理；否则使用 `proc->lab6_burst`。
- 长度相同时保留链表中先出现的进程，保证同长度任务按 FIFO 顺序服务。
- 只返回指针，不删除节点。
- 不修改进程的 `lab6_burst`、优先级、时间片或 stride。
- 非抢占：如果当前进程正在运行，新到达的更短任务只入队，不会打断当前进程；等当前进程结束或被阻塞后，下一次 `pick_next()` 才选择最短者。

## 4. 优先级的选择规则

`prio_pick_next()` 从队首开始遍历 `run_list`，选择优先级最高的进程：

- 有效优先级：`proc->lab6_priority == 0` 时按 1 处理；否则使用 `proc->lab6_priority`。数值越大优先级越高。
- 优先级相同时保留链表中先出现的进程，保证同级任务按 FIFO 顺序服务。
- 只返回指针，不删除节点；不修改 `lab6_priority`、`lab6_burst`、`time_slice` 或 stride。
- 非抢占：当前进程运行期间，即使有更高优先级进程到达，也只入队，不打断当前进程；下一次调度时才按最高优先级选择。

## 5. 新增字段与系统调用的边界

**`lab6_burst`：**

- `alloc_proc()` 中初始为 0，表示“未声明”。
- `lab6_set_burst(burst)` 直接赋值，允许 0 表示未知；不把 0 改成 1，避免把“未声明”误当成“最短任务”。
- SJF 对 0 的处理固定为 `0xFFFFFFFFu`，不得直接拿 0 参与最小比较。
- fork 后子进程通过 `alloc_proc()` 重置为 0；子进程需要调用 `lab6_setburst()` 自行声明。不要假设子进程继承父进程的 `lab6_burst`。

**`lab6_priority`：**

- 保持 `lab6_set_priority()` 现有行为：传入 0 时内部改为 1，并打印 `set priority to ...`。
- 新增的优先级算法不得修改 `lab6_set_priority()` 的打印内容，否则会影响 `make grade` 对 `priority` 程序的检查。

**系统调用：**

- `SYS_lab6_set_burst` 使用 254；`SYS_lab6_set_priority` 保持 255。
- `syscalls[]` 中新表项必须指向真实函数，不能留空或使用占位桩。
- 用户态封装失败时返回的错误码由现有 `syscall()` 统一处理，不需要新增错误路径。

## 6. 调度类注册

- `default_sched.h` 增加三个 `extern` 声明，位置在已有声明之后。
- 三个新文件的调度类对象使用指定初始化器：
  ```c
  struct sched_class fifo_sched_class = {
      .name = "FIFO_scheduler",
      .init = fifo_init,
      .enqueue = fifo_enqueue,
      .dequeue = fifo_dequeue,
      .pick_next = fifo_pick_next,
      .proc_tick = fifo_proc_tick,
  };
  ```
  SJF 与优先级按同样方式绑定，名称分别为 `"SJF_scheduler"`、`"PRIO_scheduler"`。
- 本提示词不修改 `sched_init()`，系统启动时仍应打印 `sched class: stride_scheduler`。三个新类由后续统一测试直接调用，不接管默认调度。

## 7. 验证要求

1. **静态核对：**
   - 三个文件的函数签名、调度类名称、五个回调绑定是否正确。
   - `run_link`、`proc->rq`、`proc_num` 是否在入队/出队后一致。
   - FIFO/SJF/优先级是否都没有在 `proc_tick()` 中设置 `need_resched`。
   - SJF 是否把 0 当作 `0xFFFFFFFFu`，优先级是否把 0 当作 1。
   - 新增系统调用编号、表项、内核函数、用户态封装是否完整。
   - 新代码注释块与 `//lab6 challenge1 2410439` 标记是否存在。
2. **单文件编译：** 在 WSL 的工程 `code` 目录、工具链已配置的条件下执行：
   ```
   make -B obj/kern/schedule/default_sched_fifo.o
   make -B obj/kern/schedule/default_sched_sjf.o
   make -B obj/kern/schedule/default_sched_prio.o
   make -B obj/kern/syscall/syscall.o
   ```
   记录真实输出与诊断信息。
3. **完整构建与 QEMU 启动：** 执行完整 `make` 或 `make QEMU="$QEMU411" qemu`，确认系统仍能启动，输出中仍出现 `sched class: stride_scheduler`。本提示词没有让新算法接管调度，因此不要求用 `priority` 程序观察 FIFO/SJF/优先级的行为；不要在默认构建下运行会产生无限循环的 FIFO 全局调度测试。
4. **`make grade`：** 保留真实输出。RR/Stride 的测试结果应与修改前一致；如果存在本次改动无关的既有错误，应如实说明，不得修改 `tools/` 下的测试或评分脚本。
5. **区分结论：** “单文件编译通过”“完整链接通过”“QEMU 启动正常”“评分通过”是不同层次的结论，未执行的项目不得写成通过。
