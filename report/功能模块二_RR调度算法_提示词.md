# Lab6 功能模块二：Round Robin 调度算法提示词

**负责人：** 2412084-刘芳希。


[PROMPT]

**任务：** 在当前 RISC-V ucore Lab6 工程的 `D:/OS_lab/OS_lab/code/kern/schedule/default_sched.c` 中实现完整的 Round Robin（RR）调度模块。通过双向循环链表管理等待运行的进程，按照先入先出的顺序选择进程；当前进程的时间片耗尽后提出重新调度请求，再由已有框架组织后续调度。完成五项调度接口，并定义 `default_sched_class`，接入当前统一调度框架。

**操作要求：** 在明确要求执行本提示词时，必须修改工程中的实际文件，不能只展示代码。先核对当前代码及下列依赖，仅在 `default_sched.c` 的 `//lab6 function2 YOUR CODE` 标记下补充本模块实现。保留该框架补充提示注释及已有包含关系，不删除、改写或移动原标记；在新增代码上方另加 `//lab6 function2 2412084`。五个算法函数保持 `static`，调度类对象按已有头文件声明提供外部定义，不重复定义已有结构体或接口。

不修改 `sched.c`、`sched.h`、`default_sched.h`、`proc.c`、`proc.h`、时钟中断、Stride、构建配置或测试，不提交或推送 Git。本任务实现普通单核 RR，不增加优先级、多级队列、多核负载均衡或新的系统调用；需要的内部辅助函数仅限本文件内的 `static` 函数，能直接使用现有接口时不额外封装。

**输出要求：** 根据下列 `[RELY]`、`[GUARANTEE]`、`[SPECIFICATION]`，以工程真实定义为准实现。说明各接口、关键链表操作、队列计数、队列归属与时间片的维护方式，以及空队列、重复入队和时间片耗尽等边界处理。报告实际修改及验证结果，区分单文件编译、完整链接、QEMU 运行和 `make grade`；未执行或被其他模块阻塞的检查要明确说明，不得修改测试、输出伪造的 PASS 信息或添加空桩绕过依赖。

[RELY]

先读取 `code/kern/schedule/default_sched.c`、`default_sched.h`、`sched.h`、`sched.c`、`code/kern/process/proc.h`、`proc.c`、`code/libs/list.h`、`assert.h`，以及 `code/tools/test_lab6.c`、`inject.py`、`grade.sh`。只依赖与本任务直接相关的真实定义。

## 1. 调度类和运行队列

`sched.h` 定义了 `MAX_TIME_SLICE`，当前值为 5，以及以下接口和队列字段：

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

RR 使用 `run_list`，不操作 Stride 的斜堆。`default_sched.h` 已声明：

```c
extern struct sched_class default_sched_class;
```

当前 `sched_init()` 选择 `&default_sched_class`，再调用其 `init()`，因此本任务无需修改框架接入位置。

## 2. 进程相关字段和链表接口

`proc_struct` 中直接相关的字段为：

```c
struct run_queue *rq;
list_entry_t run_link;
int time_slice;
volatile bool need_resched;
```

任务一已使新进程的 `rq == NULL`、`run_link` 前后指向自身、`time_slice == 0`。`run_link` 是运行队列节点，不得误用全局进程链表的 `list_link` 或 PID 散列表的 `hash_link`。

已有接口包括 `list_init()`、`list_empty()`、`list_add_before()`、`list_del_init()`、`list_next()`、`le2proc(le, run_link)` 和 `assert()`。链表带有头节点，`list_add_before(&rq->run_list, ...)` 表示在队尾插入；`list_next(&rq->run_list)` 获取队首节点；`list_del_init()` 删除节点后使其重新指向自身。空队列的头节点不能转换为进程。

## 3. 框架调用约定

- 当前执行的普通进程不在运行队列中。`wakeup_proc()` 将非当前进程加入运行队列；`schedule()` 将仍可运行的当前进程重新入队，再调用 `pick_next()` 选择一次，随后调用 `dequeue()` 将选中进程移出队列。
- `pick_next()` 只返回候选者，不能提前摘除节点或减少计数，否则框架的后续出队会重复操作。
- 框架在入队时过滤 idle；时钟包装函数也为 idle 单独设置请求。RR 接口只处理框架交付的普通进程，不应将 idle 加入队列或在空队列时返回 idle，回退逻辑由 `schedule()` 完成。
- 正常运行中的队列操作由单核框架通过关闭中断保护。RR 不新增中断开关、锁或调度调用；初始化和独立接口测试应满足各自无并发访问的前提。这种保护不能直接用于多核。
- 时钟中断已经逐节拍调用 `sched_class_proc_tick(current)`，由包装函数转交当前类的 `proc_tick()`。该接口只消耗时间片和提出请求，不能直接切换进程。
- 运行中的进程已经出队，因此 `RR_proc_tick()` 不能要求 `proc->rq == rq` 或要求它仍挂在链表中；`rq` 参数由框架传入。

## 4. 现有评分接口的实际约束

`test_lab6.c` 通过调度类对象测试 RR，要求名称为 `RR_scheduler`，五个函数指针均有效。测试将局部运行队列清零后直接调用 `init()`，检查时间片参数等于 `MAX_TIME_SLICE`，因此 `RR_init()` 不能只依赖调用前框架已设置该参数。

测试进程通过清零和链表节点初始化构造，并未设置 `PROC_RUNNABLE` 状态。进程状态判断属于框架职责，RR 不应增加会拒绝该合法接口测试的状态断言；应重点检查节点是否重复挂接、队列归属与计数等自身不变量。实现不得识别测试 PID、按测试对象特判或绕过通用规则。

当前评分脚本同时注入 RR 和 Stride 测试。Stride 未实现时，即使 RR 本身正确，完整评分也可能在链接等阶段被阻塞；本任务不补写 Stride 或修改测试解决这一阻塞。

[GUARANTEE]

实现以下五个内部接口，签名与调度类成员一致：

```c
static void RR_init(struct run_queue *rq);
static void RR_enqueue(struct run_queue *rq, struct proc_struct *proc);
static void RR_dequeue(struct run_queue *rq, struct proc_struct *proc);
static struct proc_struct *RR_pick_next(struct run_queue *rq);
static void RR_proc_tick(struct run_queue *rq, struct proc_struct *proc);
```

定义以下外部调度类对象：

```c
struct sched_class default_sched_class;
```

对象的 `name` 为 `RR_scheduler`，`init`、`enqueue`、`dequeue`、`pick_next`、`proc_tick` 分别绑定对应 RR 函数。保持现有公共接口不变，不新增其他调度类或全局运行队列。

[SPECIFICATION]

## 1. RR_init

**Pre-Condition：** `rq` 指向有效的、尚未承载进程的队列对象，当前无并发访问。可以由框架调用，也可以由测试对清零的局部对象直接调用。

**Post-Condition：** `run_list` 为空的双向循环链表，`proc_num == 0`，`max_time_slice == MAX_TIME_SLICE`。不创建进程，不分配动态内存，不改变当前进程。

**Requirements：** 只初始化本算法需要的队列状态，不把整个运行队列清零作为链表节点初始化的替代，不在已有成员未处理的情况下重新初始化一个非空队列。

## 2. RR_enqueue

**Pre-Condition：** `rq` 已初始化且最大时间片为正；`proc` 是有效的普通进程，其 `run_link` 处于独立未挂接状态，`rq` 字段为空。调用方保证入队符合进程状态要求，且不存在并发队列修改。

**Post-Condition：** 进程被加入队尾，原有等待顺序不变；`proc->rq` 指向该队列，`proc_num` 恰好增加一次。时间片满足本次入队规则，进程状态和其他调度参数不被改动。

**Case 1：时间片为零、负数或超过队列上限。** 将其重置为 `rq->max_time_slice`，保证新进程和时间片耗尽的进程获得有效额度，异常的过大额度也不会被保留。

**Case 2：仍有有效剩余时间片。** 原样保留 `0 < time_slice <= max_time_slice` 的剩余额度，不因入队就重新获得完整时间片。

**Case 3：重复入队或已属于其他队列。** 通过断言拒绝违反节点或归属前提的调用，在修改链表和计数前发现问题；不能重复插入同一节点，也不能静默覆盖另一个队列的归属。

**Requirements：** 使用队尾插入语义，不误用在头节点后插入的 `list_add()` 实现成后进先出。链表、归属和计数保持同步；不清除或额外设置 `need_resched`，不重新判断优先级，不改变进程状态。

## 3. RR_dequeue

**Pre-Condition：** `proc` 已挂在指定的 `rq` 中，队列非空且 `proc_num > 0`，调用方保证无并发修改。

**Post-Condition：** 节点从队列移除并重新处于独立状态，`proc->rq == NULL`，`proc_num` 恰好减少一次。其他进程顺序及当前进程剩余时间片保持不变。

**Case 1：队列仅有该进程。** 出队后链表为空，计数归零，进程可在以后再次安全入队。

**Case 2：队列还有其他进程。** 正确连接前后节点，不影响剩余成员的顺序。

**Case 3：未入队、队列归属不符或重复出队。** 使用断言拒绝不满足前提的调用，不对独立节点执行删除，不使无符号计数下溢。

**Requirements：** 使用 `list_del_init()` 等价的删除并重新初始化操作，不能仅删除后留下失效链接。不重置时间片，不释放进程控制块，不触发调度。

## 4. RR_pick_next

**Pre-Condition：** `rq` 已初始化，链表与计数一致，无并发队列修改。

**Post-Condition：** 非空时返回队首对应进程，空队列返回 `NULL`；不改变链表、归属、计数、时间片或调度请求。

**Case 1：空队列。** 直接返回 `NULL`，不把头节点当作进程，也不自行选择 idle。

**Case 2：非空队列。** 通过队首节点和 `le2proc()` 获取候选者，只返回指针，由框架随后调用出队接口。

## 5. RR_proc_tick

**Pre-Condition：** `rq` 为有效队列，`proc` 为当前需要处理节拍的有效普通进程。该进程正常运行时不在队列中；接口不以其是否挂接链表作为处理节拍的依据。

**Post-Condition：** 正的剩余时间片减少一次；减少后耗尽或原本已非正时，设置 `need_resched = 1`。不清除已经存在的调度请求，不修改链表、队列归属、计数、进程状态或当前进程指针。

**Case 1：剩余时间片大于 1。** 减少一个节拍，不新增调度请求；原先已有的请求仍保留。

**Case 2：剩余时间片为 1。** 减至 0，并提出重新调度请求。

**Case 3：剩余时间片已为 0 或负数。** 不再递减，直接提出重新调度请求，避免持续减成更小的负数；之后由入队规则补充有效时间片。

**Requirements：** 本函数不补充时间片、不移动进程、不调用 `schedule()`、`proc_run()` 或时钟驱动。实际选择与切换由框架在允许的位置完成。

## 6. 调度类注册与验证

**Pre-Condition：** 五个 RR 函数已定义，现有头文件声明及框架调用方式保持不变。

**Post-Condition：** `default_sched_class` 提供正确名称和完整回调，已有 `sched_init()` 可直接选择它。新进程、耗尽时间片后重新入队的进程以及被唤醒的进程都能遵守上述规则，不依赖优先级或 Stride 字段。

**Requirements：**

1. 静态检查函数签名、调度类名称与回调绑定、链表头尾语义、入队出队计数、归属维护及边界分支，确认框架补充提示注释保持不变。
2. 在 WSL 的工程 `code` 目录、工具链环境已配置的条件下，执行 `make -B obj/kern/schedule/default_sched.o`，记录真实编译结果和诊断信息。
3. 前序代码和模块一完成后，尝试完整构建与 QEMU 运行；观察 `sched class: RR_scheduler`，结合现有多进程或主动让出 CPU 的测试程序检查能否持续运行、轮流获得 CPU 和正常退出。仅有启动成功或周期输出不足以证明轮转正确。
4. 执行当前 `make grade` 时，保留真实输出并区分 RR 的结果与 Stride 尚未完成造成的阻塞。两个算法均完成后再确认完整评分，不能为取得通过结果删除 Stride 测试或提供虚假实现。
5. 说明 RR 不按优先级分配时间片；即使使用 `priority.c` 观察，也不能要求普通 RR 产生 Stride 的优先级比例。当前实现依赖单核框架的中断保护，不声称已经支持多核。
