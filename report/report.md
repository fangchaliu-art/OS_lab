# 操作系统实验报告

## 实验基本信息

| 项目         | 内容                                           |
| ------------ | ---------------------------------------------- |
| **实验名称** | Lab6：进程调度 |
| **小组成员** | 2412084-刘芳希；2410826-马伊汀；2410439-吴佳璐 |
| **完成日期** | 2026-11- |




### 小组分工

| 成员                | 负责的练习/模块                                                                                                                                       | 报告分工                                                                                                                          |
| ------------------- | ----------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------------------------------------------------------------------------- |
| 2412084-刘芳希 | 前置任务：补齐 Lab2/3/4/5 基础代码；功能模块一：更新 `alloc_proc()` 的调度字段初始化与 `interrupt_handler()` 的时钟节拍处理，完成调度框架理解与流程图；功能模块二：实现 RR 五项调度接口及 `default_sched_class`，完成编译、`make grade` 与 QEMU 验证，交付可运行的基础版本。 | 编写前置任务、模块一和模块二的功能说明、spec、完整 prompt、迭代与调试记录；完成框架理解题、RR 原理及时间片影响分析，记录本人模块的测试结果。 |
| 2410826-马伊汀 | 功能模块三：基于甲的版本实现 Stride 比较函数、五项调度接口及 `stride_sched_class`，处理斜堆维护、stride 溢出、零优先级及时间片等边界情况；使用 `priority.c` 验证 CPU 时间分配与优先级的比例关系，保留 RR 并验证算法切换。 | 编写模块三的 spec、完整 prompt、实现分析、迭代与调试记录及测试结果；说明 Stride 的比例公平性和溢出处理，记录 RR 回归验证结果。 |
| 2410439-吴佳璐 | Challenge 1：基于乙的版本实现 FIFO/FCFS、非抢占 SJF、优先级调度等基本算法，补充所需的作业长度信息及统计接口；设计统一工作负载，对比新增算法、RR 与 Stride 的等待时间、周转时间、响应时间及 CPU 分配等指标；完成全部算法回归检查和最终集成。 | 编写 Challenge 1 的 spec、完整 prompt、算法设计、迭代与调试记录、定量测试结果和适用场景分析；汇总各成员已完成的报告内容，统一格式并整理最终提交。 |

---

## 一、实验目的

本实验的主要目的是：

1. 在 Lab2/3/4/5 的物理内存、虚拟内存、中断处理和进程管理基础上，理解进程状态转换、调度时机与上下文切换的关系，掌握 ucore 调度器的基本执行流程。
2. 理解调度类 `sched_class` 和运行队列 `run_queue` 的组织方式，完成进程调度字段初始化及时钟中断更新，掌握通用调度框架与具体调度策略分离的设计思想。
3. 实现时间片轮转（Round Robin，RR）调度算法，正确维护进程入队、出队、下一进程选择和时间片消耗，理解 `need_resched` 的作用，并分析时间片大小对响应时间和调度开销的影响。
4. 实现 Stride 调度算法，掌握使用斜堆维护运行队列的方法，处理 stride 溢出、零优先级等边界情况，并验证长期 CPU 时间分配与进程优先级之间的比例关系。
5. 完成 Challenge 1，实现 FIFO、SJF 等其他基本调度算法，设计统一测试用例，定量比较不同算法的等待时间、周转时间、响应时间及公平性，分析各算法的适用场景。
6. 通过编写 spec 和提示词、审查与调试 AI 生成代码，以及编译、`make grade` 和 QEMU 运行验证，形成从调度需求描述、算法实现到结果分析的完整实验过程。

---

## 二、实验环境

| 成员           | AI 编程工具             | 底层模型            | 备注 |
| -------------- | ----------------------- | ------------------- | ---- |
| 2412084-刘芳希 | Claude Code for VS Code | DeepSeek-V4-Flash   | |
| 2410826-马伊汀 | Claude Code for VS Code | DeepSeek-V4-Flash   | |
| 2410439-吴佳璐 | Claude Code for VS Code | DeepSeek-V4.1-Flash | |

本次编译和运行在 Windows 的 WSL 环境中进行，工程目录为 `/mnt/d/OS_lab/OS_lab/code`。编译使用 `riscv64-unknown-elf-` 工具链，路径为 `/home/user/compiler-lab/riscv-elf-toolchains/bin`；运行使用 QEMU 4.1.1，后续通过 `make QEMU="$QEMU411" qemu` 选择该版本。版本确认结果见 5.3.1。


## 三、实验整体逻辑分析

### 3.1 本章节的逻辑主线

本实验围绕“多个可运行进程如何共享 CPU，以及不同调度策略如何影响运行结果”展开，按照“准备调度框架、实现 RR、实现 Stride、扩展算法并定量比较”的顺序推进。首先补齐 Lab2/3/4/5 的基础代码，在已有内存管理、中断处理和进程管理能力之上，接入实验六的调度字段与时钟节拍接口。

模块一建立各调度算法共用的基础：`alloc_proc()` 为运行队列、链表节点、斜堆节点、时间片及 Stride 参数设置确定的初始状态；时钟中断通过 `sched_class_proc_tick(current)` 将节拍交给当前调度类。结合 `sched_init()`、`wakeup_proc()` 和 `schedule()`，分析调度类接口、运行队列、进程状态及上下文切换之间的关系，理解调度框架如何组织通用执行流程。

模块二通过 RR 实现最基本的时间片轮转：使用链表管理可运行进程，按队列顺序选择下一进程，在时间片耗尽时设置 `need_resched`，并在允许调度的位置进入 `schedule()`。模块三在相同接口下实现 Stride：使用斜堆选择 stride 最小的进程，按优先级计算步长并更新 stride，使长期获得的时间片数量与优先级大致成比例。两种算法共用调度框架，但采用不同的队列组织和进程选择规则，体现调度机制与调度策略的分离。

完成规定模块后，Challenge 1 在现有框架中加入 FIFO/FCFS、非抢占 SJF、优先级调度等算法，并通过统一工作负载比较等待时间、周转时间、响应时间和 CPU 分配等指标。实验由接口与状态正确性验证逐步推进到调度效果分析，将算法规则、运行现象与性能差异联系起来，说明不同策略的适用场景。

### 3.2 功能的逐步实现

1. **恢复并适配前序实验的基础能力。** 复用 Lab2/3/4/5 的提示词及实现，补齐本次框架中对应的代码位置，核对物理内存、虚拟内存、中断处理和进程管理接口。适配时以 Lab6 的结构体和调度框架为准，保留已有进程创建、用户程序运行及上下文切换能力，为调度算法提供稳定的运行基础。

2. **完成模块一的初始化与时钟接入。** 在 `alloc_proc()` 中初始化 `rq`、`run_link`、`time_slice`、`lab6_run_pool`、`lab6_stride` 和 `lab6_priority`，保留其他字段的初始化，并避免在此处提前入队。在 `interrupt_handler()` 的时钟分支中设置下一次时钟事件、更新计数，并在 `current` 有效时调用 `sched_class_proc_tick(current)`。由调度类处理时间片与重新调度标记，使时钟中断处理能够支持不同算法。

3. **梳理调度框架与完整执行链。** 分析 `sched_class` 各接口的职责和调用时机、`run_queue` 中链表与斜堆的用途，以及 `sched_init()`、`wakeup_proc()`、`schedule()` 如何调用具体调度策略。绘制从时钟中断、`proc_tick`、`need_resched` 到 `schedule()`、进程选择及切换的流程图，区分“提出重新调度请求”和“实际执行上下文切换”，说明调度类的初始化和切换方式。

4. **实现模块二的 RR 调度。** 在 `default_sched.c` 中实现 `RR_init()`、`RR_enqueue()`、`RR_dequeue()`、`RR_pick_next()` 和 `RR_proc_tick()`，通过 `default_sched_class` 接入框架。使用链表组织运行队列，维护 `run_link`、`rq`、`proc_num` 和时间片状态；空队列返回 `NULL`，时间片耗尽时设置 `need_resched`。通过编译、`make grade` 和 QEMU 运行验证轮转行为，并分析时间片大小对响应速度和调度开销的影响。

5. **实现模块三的 Stride 调度。** 在 `default_sched_stride.c` 中实现比较函数及初始化、入队、出队、选择进程和时钟节拍处理接口，定义 `stride_sched_class` 并在 `sched_init()` 中选择该调度类。利用斜堆维护可运行进程，选择 stride 最小者，并按优先级更新其 stride；处理无符号溢出、零优先级、空队列及节点状态同步等边界情况。结合 `priority.c` 验证长期 CPU 分配比例，并检查切回 RR 后的运行结果。

6. **完成 Challenge 1 并进行定量比较。** 将 FIFO/FCFS、非抢占 SJF、优先级调度等算法实现为独立调度类；为 SJF 明确预计执行长度的来源，为比较实验补充统一的时间记录和统计方式。设计长短任务混合、任务陆续到达、不同优先级及不同时间片等工作负载，在相同条件下比较各算法的等待时间、周转时间、首次响应时间、调度次数和 CPU 分配情况。记录 spec、完整 prompt、调试过程及实际测试结果，分析算法适用范围，并对 RR、Stride 和新增算法进行回归验证。

---

## 四、实验内容与实现

### 前置任务：复用此前提示词生成并适配基础代码

**负责人：** 2412084-刘芳希

#### 模块功能描述与 spec

**功能说明：**

Lab6 在前序实验的物理内存、虚拟内存、中断处理和用户进程管理基础上实现进程调度。本任务复用小组仓库中 Lab2、Lab3、Lab4、Lab5 的已有提示词，以当前 Lab6 框架的头文件、数据结构和接口为依据生成并适配基础代码，补齐前序实验留下的空缺，包括没有逐个函数标记的进程管理代码。补码范围涵盖物理页分配与映射、Trap 入口与返回、系统调用、用户程序加载、进程复制及退出回收，为后续 RR、Stride 和其他调度算法提供运行基础。


**主要要求（spec）：**

**Pre-Condition：** 当前 Lab6 框架已提供启动流程、设备树查询、页面描述符、页表接口、trapframe、扩展后的进程控制块、链表与斜堆工具，以及调度类接口。小组仓库中已有 Lab2/3/4/5 的提示词，进程复制采用 Lab5 不含 COW 的基础提示词。生成前应读取当前工程的真实定义，核对已有实现和缺失函数，调整旧提示词的路径、补码位置、学号及测试依赖；运行时遵守内存管理、调度器、进程和时钟的初始化顺序。

**Post-Condition：** Lab2/3/4/5 的基础功能已按当前接口恢复，物理页管理、用户地址空间、系统调用、进程创建与退出回收之间的约定一致，Trap 返回支持用户态和内核态，普通 fork 使用独立页面复制。通用调度入口与 Lab6 的调度类接口衔接，保留框架已有的运行队列管理入口及新增系统调用。本阶段的 `alloc_proc()`、`interrupt_handler()` 先保持 Lab5 规格；其 Lab6 更新及 RR、Stride 的完整实现和运行验证在后续模块完成。不得将本阶段的静态检查或目标文件编译通过视为完整调度实验通过。

1. **物理内存初始化。** `page_init()` 根据设备树信息及当前映射范围设置 `va_pa_offset`、`npage`、`pages`，初始化页描述符，排除固件、内核和描述符数组占用的区域，仅注册按页对齐的有效空闲范围；检查范围、布局及运算溢出，无完整空闲页时不调用要求页数大于零的初始化接口。
2. **First-Fit 分配与回收。** 空闲块按地址有序管理，`nr_free` 表示空闲页总数；分配时选取首个足够大的块并正确拆分，失败返回 `NULL`；释放时恢复页面状态并合并相邻空闲块。`free_area` 的定义应与当前头文件的 `extern` 声明保持一致，保留已有检查函数。
3. **页映射管理。** `page_insert()` 正确处理新建映射、同页权限更新和不同页替换；`page_remove()` 对无映射地址可安全重复调用。引用计数仅在相应引用增加或撤销时变化，降为零后释放页面，映射更新后使旧 TLB 翻译失效；复用已有的 `page_remove_pte()`，不重复定义。
4. **中断、入口与上下文恢复。** `__alltraps` 将保存现场后的 trapframe 地址传给 `trap()`，返回后衔接现有异常返回路径。`RESTORE_ALL` 使用 Lab5 更新版规格，与当前 `SAVE_ALL` 布局一致，依据保存的 `SSTATUS_SPP` 判断返回模式：返回用户态前，将 trapframe 起始地址加 `36 * REGBYTES` 得到的内核栈指针写入 `sscratch`；返回内核态时保持 `sscratch == 0`。恢复 `sstatus`、`sepc` 和通用寄存器，最后恢复 `sp`，使用已有 `sret` 返回，并兼容人工构造的初始 trapframe。`interrupt_handler()` 先按 Lab5 版本恢复，持续设置时钟事件、递增 `ticks` 并保留原有调度请求逻辑，不恢复 Lab3 的定次关机行为；`sched_class_proc_tick(current)` 的接入留到功能模块一。
5. **进程初始化与初始现场。** `alloc_proc()` 先恢复 Lab5 对原有进程字段、父子关系和执行现场的初始化，其 Lab6 新增调度字段初始化留到功能模块一。`proc_init()` 初始化进程链表和 PID 散列表，建立 idle 及 init 线程，正确设置 `current`、状态、PID 和进程计数。`kernel_thread()` 构造内核线程入口模板，`copy_thread()` 在新进程内核栈顶复制 trapframe，设置子进程返回值及首次执行的 `context.ra`、`context.sp`，区分内核线程栈与传入的用户栈，不修改调用者模板。
6. **系统调用与用户程序加载。** 恢复 Lab5 的 `exception_handler()`、内核 `syscall()`、各 `sys_*()` 包装及真实的 `print_pgdir()`；用户态 `ecall` 正确推进返回地址，参数与返回值符合当前 RV64 约定，用户态封装不截断指针或读取缺失的可变参数。保留 Lab6 的取时、优先级设置及对应调用表项。通过 `user_main()`、`kernel_execve()`、`do_execve()` 和 `load_icode()` 建立用户程序执行链，正确装载 ELF、建立用户栈和初始返回现场，失败时回收已申请资源。
7. **普通进程复制与地址空间管理。** 恢复 `do_fork()`、`copy_mm()`、`dup_mmap()` 和 `copy_range()`，维护 PID 散列表、进程树及地址空间引用计数。普通 fork 由 `dup_mmap()` 使用 `share = 0`，为用户页分配独立物理页并复制完整页面内容；`CLONE_VM` 按 Lab5 约定共享 mm。`copy_range()` 保留显式共享参数的既有语义，但不设置 COW 位、不对父进程页面写保护，也不增加 COW 页故障处理。创建失败时按资源获取顺序回滚，避免泄漏和重复释放。
8. **等待、退出与资源回收。** 恢复 `do_wait()`、`do_exit()`、`do_yield()`、`do_kill()` 及 `init_main()` 的配套逻辑。退出方解除 mm 引用、在最后一个引用释放时回收地址空间，保存退出码、进入僵尸态并唤醒等待方；等待方回收僵尸的内核栈和 PCB。维护孤儿收养、等待条件及父子关系，不回收仍在使用的内核栈。核对 `exit_range()` 的页表回收逻辑和分配器统计依赖，内存验证须区分真实泄漏与分配器缓存。
9. **调度框架衔接与上下文切换。** `schedule()` 在中断保护下清除当前调度请求，将仍可运行的非 idle 当前进程通过调度类入队，经 `pick_next` 选择下一进程并对选中进程出队，无可运行进程时回退到 idle；不能照搬 Lab4 遍历 `proc_list` 的策略。保留框架已有的 `sched_init()`、`wakeup_proc()` 和调度类包装函数。`proc_run()` 在切换前更新 `current`，按当前 RV64/Sv39 接口装载页表并刷新 TLB；`switch_to()` 按 `struct context` 布局保存、恢复 `ra`、`sp`、`s0`～`s11`；`cpu_idle()` 在需要重调度时调用调度器。具体 RR、Stride 接口在对应模块实现。
10. **边界、失败处理与分阶段验证。** 检查内存不足、空闲块拆分合并、重复取消映射、同页重新映射、ELF 装载失败、进程复制失败、等待与退出、无可运行进程及首次切换等情况；保持页表、引用计数、链表和进程状态一致，按进入临界区前的状态恢复中断。先记录静态检查和可执行的目标文件编译结果；待模块一更新及具体调度算法完成后，再进行完整构建、QEMU 运行和 `make grade` 验证。如实记录依赖阻塞，不使用空函数桩或修改测试掩盖未完成部分。

**提示词的复用、更新与设计：**

- **复用 Lab2、Lab3、Lab4 的基础提示词。** `page_init()`、`page_insert()`、`page_remove()`、`proc_init()`、`copy_thread()`、`proc_run()`、`cpu_idle()`、`switch_to()` 及 `__alltraps` 的基础要求来自前序实验。按函数提取所需规格，避免整份执行 Lab4 线程创建提示词时，用旧版 `copy_mm()`、`do_fork()` 覆盖 Lab5 的完整实现；页映射处理复用当前已有的 `page_remove_pte()`，页表切换按当前 Sv39 与 `lsatp()` 接口核对。
- **复用 Lab5 已更新的提示词。** Trap 入口与返回使用 Lab5 报告中的更新版提示词，使 `RESTORE_ALL` 根据保存的 `SSTATUS_SPP` 区分用户态和内核态返回，正确维护栈指针与 `sscratch`，并兼容新进程人工构造的 trapframe。用户态系统调用、用户程序加载、等待、退出和终止等功能分别复用 Lab5 对应模块的提示词，同时核对 `print_pgdir()`、用户态系统调用封装、`exit_range()` 及内存统计等依赖，保留 Lab6 已提供的取时和优先级设置接口。
- **使用不含 COW 的进程复制提示词。** Lab5 的“功能模块三：复制用户进程”提示词明确要求不实现 Copy-on-Write，可用于恢复 `do_fork()`、`copy_mm()`、`dup_mmap()` 和 `copy_range()`。其中 `dup_mmap()` 使用 `share = 0`，通过分配新物理页并复制内容建立独立地址空间，不修改父进程页面写权限、不设置 COW 位，也不引入 COW 页故障处理。Lab5 的 COW 扩展提示词不纳入本次前置补码。
- **复用 First-Fit 的既有补充提示词。** 原 Lab2 的 First-Fit 由框架提供完整实现，小组已在 Lab5 报告中根据原代码及接口补充了 `[PROMPT]`、`[RELY]`、`[GUARANTEE]`、`[SPECIFICATION]` 四段式提示词。本次沿用其空闲链表、连续页分配、拆分、释放合并、页面状态及管理器接口表的要求，核对 Lab6 实际定义后生成补码。
- **调整提示词以适配 Lab6。** 统一更新旧提示词中的实验名称、文件路径、补码标记和测试依赖。`schedule()` 不能照搬 Lab4 遍历 `proc_list` 的规则，应按 Lab6 调度类接口组织当前进程入队、下一进程选择及出队；保留框架已有的 `sched_init()`、`wakeup_proc()` 和调度类包装函数。`alloc_proc()` 和 `interrupt_handler()` 在本阶段先按 Lab5 的既有规格恢复：前者完成原有进程字段初始化，后者保留持续时钟事件、计数及原有调度请求逻辑，不恢复 Lab3 的“三次输出后关机”行为。本阶段暂不增加 Lab6 调度字段初始化或 `sched_class_proc_tick(current)` 调用，这两项更新在功能模块一中单独实现和验证。

#### 为 schedule() 更新的提示词

复用 Lab4“进程调度与上下文切换”提示词中 `schedule()` 的接口与临界区要求，将原先遍历全局 `proc_list` 的进程选择规则，改为通过 Lab6 调度类接口管理运行队列和选择进程。本提示词仅实现通用调度流程，具体 RR、Stride 策略由对应模块提供。

````markdown
# 前置补码：适配 Lab6 调度框架的 schedule() 提示词

[PROMPT]

**任务：** 在当前 RISC-V ucore Lab6 工程的 `code/kern/schedule/sched.c` 中补全 `void schedule(void)`。以 Lab4 的调度入口为基础，将“遍历 `proc_list` 寻找可运行进程”的规则改为“通过当前调度类完成入队、选择与出队”，使通用调度流程能够复用 RR、Stride 等不同策略。

**操作要求：** 在明确要求执行本提示词时，必须修改实际文件。先读取当前定义，仅在 `//lab4 请补充你在lab4中的代码` 标记处补充 `schedule()`，保留原注释，并在新增实现上方添加 `//lab4 function3 2412084`。不修改已有 `sched_init()`、`wakeup_proc()`、调度类包装函数、头文件、其他模块、构建配置或测试。不实现 RR、Stride，不切换当前调度类，不修改 `alloc_proc()`、`interrupt_handler()`，不提交或推送 Git。

**输出要求：** 说明相对 Lab4 的核心规则变化、接口调用顺序、idle 处理和中断保护范围。区分静态检查、目标文件编译、完整链接与运行验证；其他模块尚未完成时明确报告阻塞，不能使用空函数或硬编码策略绕过依赖。

[RELY]

先读取 `code/kern/schedule/sched.c`、`sched.h`、`code/kern/process/proc.h`、`proc.c` 和 `code/kern/sync/sync.h`，以下内容以真实定义为准：

- `current` 指向当前进程，`idleproc` 是空闲进程；普通进程只有处于 `PROC_RUNNABLE` 时才能进入运行队列。`need_resched` 表示调度请求，`runs` 记录被选中运行的次数。
- 当前执行的普通进程不在运行队列中；其他就绪进程通过已有 `wakeup_proc()` 进入运行队列。调度时仅将仍可运行的当前普通进程重新入队，不重新扫描全体进程。
- 当前文件已定义 `sched_class` 和 `rq`，并由 `sched_init()` 绑定当前调度类、初始化运行队列；本任务不重新定义或初始化它们。
- 当前文件提供三个内部包装接口：

```c
static inline void sched_class_enqueue(struct proc_struct *proc);
static inline void sched_class_dequeue(struct proc_struct *proc);
static inline struct proc_struct *sched_class_pick_next(void);
```

- `sched_class_enqueue()` 已过滤 idle；`pick_next()` 返回算法选中的进程，空队列返回 `NULL`。选择操作不替代出队，返回非空后仍须调用 `sched_class_dequeue()`。Stride 可以在选择时更新 stride，因此每次调度只能调用一次 `pick_next()`。
- 链表或斜堆操作、`proc->rq`、`proc_num` 及时间片状态由具体调度类维护，`schedule()` 不直接修改它们。
- `local_intr_save(intr_flag)` 保存进入前的中断状态并关闭中断；`local_intr_restore(intr_flag)` 按保存状态恢复。局部变量 `intr_flag` 的类型为 `bool`。
- `void proc_run(struct proc_struct *proc)` 负责切换 `current`、页表和执行上下文。`schedule()` 只选择目标并调用它，不重复实现上下文切换。
- 完整运行依赖模块一完成调度字段初始化和时钟节拍接入，以及对应调度算法、进程管理和上下文切换代码已实现；本任务不补写这些依赖。

[GUARANTEE]

只补全以下公开接口，签名不变：

```c
void schedule(void);
```

通过既有调度类包装接口组织通用流程，不新增公开接口、调度类或运行队列，不依赖某一种算法的内部数据结构。

[SPECIFICATION]

### schedule

**Pre-Condition：** 调度器和进程管理已初始化，`current`、`idleproc` 有效，当前调度类及运行队列有效。调用者可在中断开启或关闭状态进入。队列中仅包含可运行的非 idle 进程，且不包含当前执行进程；具体调度类接口已满足自身规格。

**Post-Condition：**

- 清除当前进程本次的 `need_resched` 请求。
- 当前进程仍可运行且不是 idle 时，通过调度类重新入队；睡眠或僵尸进程不入队。
- 从运行队列选择下一进程，并将非空候选者出队；无候选者时使用 idle。
- 对最终选中的进程将 `runs` 增加一次；只有目标不同于 `current` 时才调用 `proc_run()`。
- 本次调用恢复执行并返回时，中断状态与进入本次调用前一致；运行队列的变更始终受中断保护。

**Case 1：当前普通进程仍可运行。** 清除调度请求后调用 `sched_class_enqueue(current)`，再调用一次 `sched_class_pick_next()`。将当前进程加入候选集合后，由具体策略决定下一进程，不能强制跳过当前进程。

**Case 2：当前进程睡眠或退出。** 不将其放回运行队列，直接选择其他就绪进程；不能将其状态强制改为 `PROC_RUNNABLE`。

**Case 3：当前进程是 idle。** 不把 idle 加入运行队列，优先选择队列中的普通进程；队列为空时继续选择 idle。

**Case 4：选中普通进程。** `pick_next()` 返回非空时，调用 `sched_class_dequeue(next)`，然后统计运行次数并按需调用 `proc_run(next)`。不能跳过出队，也不能重复选择。

**Case 5：运行队列为空。** `pick_next()` 返回 `NULL` 时选择 `idleproc`，不对 idle 调用出队接口。若当前普通进程仍可运行且已入队，正确的调度类通常应能返回候选者；不得通过遗漏当前进程入队来人为制造空队列。

**Case 6：下一进程就是当前进程。** 仍完成入队、选择及出队流程并增加 `runs`，但不执行无意义的上下文切换。

**Requirements：**

- 调用顺序为：保存并关闭中断 → 清除当前调度请求 → 按状态重新入队 → 选择一次 → 候选者出队或回退 idle → 增加运行次数 → 必要时切换 → 恢复中断状态。
- 中断保护覆盖队列操作和进程切换调用，不能在调用 `proc_run()` 前提前恢复中断，也不能在函数末尾无条件开启中断。
- 不遍历 `proc_list`，不直接操作 `run_link`、斜堆、`proc_num`、时间片、stride 或优先级；不在本函数实现 RR 或 Stride 的选取规则。
- 不手工修改 `current`、页表或寄存器上下文，不改变进程状态、等待状态或父子关系。
- 不要求 `proc_run()` 在切换后立即返回；旧进程可能在以后再次被调度时，才继续执行本次调用中的后续代码。

### 验证要求

1. 静态核对各分支的入队、选择、出队顺序，确认 idle 不入队、不出队，睡眠和僵尸进程不重新入队，且中断保存与恢复配对。
2. 在当前工程配置允许时编译 `obj/kern/schedule/sched.o`，记录真实结果。缺少其他模块或环境依赖时说明原因，不修改它们来伪造通过。
3. 待模块一及 RR 完成后，结合完整构建、QEMU 和 `make grade` 检查 idle 到普通进程的首次调度、多进程轮转、仅当前进程可运行及进程阻塞退出的行为。
4. 待 Stride 完成后，切换调度类验证本函数无需修改即可使用 Stride，并结合 `priority.c` 检查运行结果；未实际执行的测试不得写成通过。
````



### 功能模块一：调度器框架准备、代码更新与理解

**负责人：** 2412084-刘芳希


#### 任务一：更新进程控制块初始化

##### 功能描述与 spec

**需要修改的函数：**

```c
// code/kern/process/proc.c
static struct proc_struct *alloc_proc(void);
```

**功能说明：** 在前置补码恢复的 Lab5 实现上，为进程控制块补齐六个 Lab6 调度字段的初始化。`rq` 记录队列归属，`run_link` 和 `lab6_run_pool` 分别供链表与斜堆使用，`time_slice`、`lab6_stride`、`lab6_priority` 记录时间片及 Stride 参数。内核分配器不保证新内存已清零，因此必须在成功分配后设置确定的初始状态，避免后续入队、出队或进程选择访问未初始化节点。本任务只准备控制块，实际队列操作由后续调度流程完成。

**Pre-Condition：** 内核内存分配服务和启动页表已初始化，现有 Lab5 `alloc_proc()` 已恢复；调用者尚未为新进程分配 PID、内核栈或用户地址空间，未建立任何运行队列成员关系。

**Post-Condition：** 分配失败返回 `NULL`，不访问空指针；成功时保留原有进程字段初始化，并满足下表所列的调度初始状态。函数不改变当前进程、全局进程计数或运行队列。

| 调度字段 | 初始化要求 |
| --- | --- |
| `rq` | 置为 `NULL`，表示尚未入队。 |
| `run_link` | 使用链表初始化接口，使前后指针指向自身。 |
| `time_slice` | 置为 `0`，由具体调度类在入队时赋予时间片。 |
| `lab6_run_pool` | 使用斜堆初始化接口，使父、左、右指针均为空。 |
| `lab6_stride` | 置为 `0`，提供确定的初始累计值。 |
| `lab6_priority` | 置为 `1`，提供相同且非零的默认权重。 |

**Case 1：分配失败。** 沿用原有失败路径直接返回 `NULL`，不执行字段初始化或增加其他副作用。

**Case 2：分配成功。** 在原有初始化基础上补齐六个字段，保证链表节点和斜堆节点均处于独立、未挂接状态，再返回控制块。

**Requirements：** 新增写入仅位于分配成功分支；复用已有 `list_init()`、`skew_heap_init()`，不把链表节点全部清零视为正确初始化。保留 Lab5 原有字段处理、框架补充提示注释及函数签名，不调用唤醒、入队或调度接口，不额外分配资源。先进行静态核对和 `proc.o` 重新编译，实际入队及调度行为待后续算法完成后验证。

##### 最终提示词

````markdown

[PROMPT]

**任务：** 修改当前 RISC-V ucore Lab6 工程的 `D:/OS_lab/OS_lab/code/kern/process/proc.c`，在已恢复的 Lab5 `alloc_proc()` 实现上补齐 Lab6 调度字段初始化。使新分配的进程控制块在加入调度框架之前，具有确定的队列归属、链表节点、斜堆节点、时间片、stride 和默认优先级状态，为后续 RR、Stride 提供一致的初始条件。

**操作要求：** 在明确要求执行本提示词时，必须修改工程中的实际文件，不能只输出示例代码。先阅读当前实现及下列依赖，只修改现有 `alloc_proc()` 中成功分配控制块后的初始化部分。保留原有 Lab5 初始化逻辑、分配失败处理、函数签名及返回方式，不另建第二个 `alloc_proc()`。

保留框架原有的 `//lab6 function1-1 YOUR CODE update alloc_proc` 补充提示注释及已有 Lab5 注释，不删除、改写或移动它们；在新增初始化代码上方另加 `//lab6 function1-1 2412084`，说明本次更新归属。不修改 `proc.h`、调度框架、RR、Stride、时钟中断、其他进程管理函数、构建配置或测试，不提交或推送 Git。本任务不需要新增辅助函数、全局状态或动态分配。

**输出要求：** 依据下列 `[RELY]`、`[GUARANTEE]`、`[SPECIFICATION]`，以当前工程真实代码为准完成修改。说明六个字段的初始状态及作用、原有逻辑与注释是否保留，以及实际完成的检查。区分静态核对、目标文件编译、完整链接和运行验证；后续模块尚未完成时，如实说明验证限制，不能使用空函数桩或把预计结果写成测试通过。

[RELY]

先读取 `code/kern/process/proc.c`、`proc.h`、`code/libs/list.h`、`code/libs/skew_heap.h` 和 `code/kern/schedule/sched.h`，仅使用与当前初始化任务相关的真实定义。

`alloc_proc()` 当前通过 `kmalloc(sizeof(struct proc_struct))` 分配控制块；返回值为空时不进入初始化分支，最终返回 `NULL`。成功分配后已初始化 Lab5 原有字段，包括状态、PID、运行次数、内核栈、调度请求、父进程、mm、context、trapframe、启动页表、flags、进程名、退出码、等待状态、亲属指针及进程管理链表节点。`kmalloc()` 不保证返回的内存已清零。

`proc.h` 中新增的调度字段为：

```c
struct run_queue *rq;
list_entry_t run_link;
int time_slice;
skew_heap_entry_t lab6_run_pool;
uint32_t lab6_stride;
uint32_t lab6_priority;
```

- `rq` 记录进程所属运行队列；新进程尚未入队。
- `run_link` 用于链表形式的运行队列，与已有的 `list_link`、`hash_link` 不是同一个节点。
- `time_slice` 记录剩余时间片；具体调度类在入队时按照自身规则为无效或耗尽的时间片补充额度。
- `lab6_run_pool` 是进程自身的斜堆节点，不是运行队列中的堆根指针。
- `lab6_stride` 是 Stride 选择进程时使用的累计值，`lab6_priority` 表示 CPU 分配权重。

已有节点初始化接口如下：

```c
static inline void list_init(list_entry_t *elm);
static inline void skew_heap_init(skew_heap_entry_t *a);
```

`list_init()` 将节点的前后指针都指向自身；`skew_heap_init()` 将节点的 `parent`、`left`、`right` 置为 `NULL`。复用这些接口，不重新定义节点结构或初始化宏。

当前 `proc.c` 的 `lab6_set_priority()` 将传入的零优先级修正为 1。本任务采用默认优先级 1，表示新进程默认具有相同且非零的权重；后续仍可通过既有接口调整。

[GUARANTEE]

仅更新以下现有内部接口，签名不变：

```c
static struct proc_struct *alloc_proc(void);
```

成功返回的控制块保留原有初始化结果，并补齐六个 Lab6 调度字段；分配失败仍返回 `NULL`。不新增公开接口，不改变其他函数的职责。

[SPECIFICATION]

## alloc_proc

**Pre-Condition：**

- 内核内存分配服务可用，启动页表物理地址已建立，满足现有 Lab5 初始化的依赖。
- 调用者尚未为新控制块分配 PID、内核栈或用户地址空间，也未将其加入进程管理链表或运行队列。
- 返回内存中的原有数据不能作为任何字段的默认值。

**Post-Condition：**

- 分配失败返回 `NULL`，不访问空指针，不产生额外的资源或全局状态变化。
- 成功返回时，Lab5 原有字段的初始化语义保持不变。
- 六个调度字段具有以下确定状态：

| 字段 | 初始状态 | 目的 |
| --- | --- | --- |
| `rq` | `NULL` | 表示尚不属于运行队列。 |
| `run_link` | 前后指针指向自身 | 保证节点独立、未挂接。 |
| `time_slice` | `0` | 尚未分配运行时间片，由调度类入队逻辑赋予额度。 |
| `lab6_run_pool` | `parent`、`left`、`right` 均为 `NULL` | 保证斜堆节点独立、未挂接。 |
| `lab6_stride` | `0` | 新进程从确定的累计值开始参与 Stride 调度。 |
| `lab6_priority` | `1` | 提供非零、等权的默认优先级。 |

- 本函数只构造控制块，不创建运行队列成员关系，不改变 `current`、进程总数或运行队列计数。

**Case 1：内存分配失败。** 保持原有失败路径，直接返回 `NULL`；不得继续执行任何节点或字段初始化，不增加补偿性分配或调度操作。

**Case 2：内存分配成功。** 保留已有 Lab5 字段初始化，补齐六个调度字段，使控制块满足上述初始状态后返回。链表节点与斜堆节点分别处于有效的独立状态，不能仅将其内存清零后视为均已完成初始化。

**Requirements：**

- 所有新增字段写入均位于分配成功分支内；不引入新的失败路径或资源获取。
- 不重置、替换或遗漏既有 `context`、进程关系、管理链表及其他字段的初始化。
- 不调用 `wakeup_proc()`、调度类入队接口或 `schedule()`，不分配 PID、内核栈和用户页面，不提前消耗时间片或增加 stride。
- 每次调用都初始化新分配控制块自身的节点，不能引用其他进程或共用静态节点。
- 保留框架补充提示注释；优先使用已有节点初始化接口，只增加完成本任务所需的代码。
  

## 验证要求

1. 静态核对六个字段与 `proc.h` 一致，节点初始化语义与现有工具接口一致；检查分配失败路径不访问空指针、原有初始化及框架注释保持不变。
2. 在 WSL 的工程 `code` 目录、工具链环境已配置的条件下，执行 `make -B obj/kern/process/proc.o`，记录真实编译结果及诊断信息。不以已有目标文件存在替代重新编译结果。
3. 当前 RR、Stride 尚未实现时，不要求为本任务补齐它们或强行完成完整链接。待对应模块实现后，再结合进程创建、入队及调度行为检查初始化结果；不能把本任务编译通过表述为完整调度实验通过。

````

#### 任务二：更新时钟中断处理

##### 功能描述与 spec

**需要修改的函数：**

```c
// code/kern/trap/trap.c
void interrupt_handler(struct trapframe *tf);
```

**功能说明：** 在前置补码恢复的 Lab5 时钟处理基础上，将原先“周期输出时直接设置调度请求”的规则改为“每个时钟节拍均通过统一接口交给调度框架”。`IRQ_S_TIMER` 分支先调用 `clock_set_next_event()` 设置下一次事件，再递增 `ticks`；当 `current != NULL` 时调用 `sched_class_proc_tick(current)`，随后保留每 `TICK_NUM` 次中断调用 `print_ticks()` 的输出逻辑。节拍转交独立于周期输出，避免只有输出时才处理时间片。

`sched_class_proc_tick()` 对普通进程调用当前调度类的 `proc_tick()`，由 RR、Stride 等具体算法决定时间片消耗及何时设置 `need_resched`；对 idle 则由包装函数设置调度请求。中断处理只提供时钟驱动，不直接实现调度策略或切换上下文，实际调度仍由已有的 Trap 返回路径、idle 循环等入口触发。

**Pre-Condition：** `tf` 指向有效的中断现场，当前原因码解析符合 RV64 `scause` 布局；真实时钟中断发生前，时钟驱动已初始化。`current` 允许为空；非空时必须指向有效进程，调度框架和所选调度类已满足节拍处理的运行前提。

**Post-Condition：** 每次 S 模式时钟中断均设置下一次事件，`ticks` 恰好增加一次；当前进程有效时恰好转交一个节拍，否则跳过节拍调用。原有周期输出、其他中断分支和未知中断现场打印保持不变，返回地址及寄存器现场不因本次更新而改变。时钟分支不再在周期输出处直接写入 `current->need_resched`。

**Case 1：当前为普通进程。** 每次时钟中断都调用一次 `sched_class_proc_tick(current)`，由当前调度类处理时间片和调度请求，不受 `ticks % TICK_NUM` 的输出条件限制。

**Case 2：当前为 idle。** 同样经统一接口转交节拍，使用包装函数已有的 idle 分支；不能过滤 idle，也不能绕过包装函数直接调用算法的 `proc_tick()`。

**Case 3：当前进程为空。** 仍设置下一次时钟事件并更新计数，按条件输出；不访问进程字段，不调用不接受空指针的节拍接口。

**Case 4：到达周期输出时刻。** 按原条件调用 `print_ticks()`，该次节拍仍只转交一次，不因输出而额外强制普通进程重新调度。

**Case 5：其他中断原因。** 保持原有分支、提示信息与现场打印，不递增本任务的时钟计数，也不调用调度节拍接口。

**Requirements：** 保留框架补充提示注释、已有中断分类及 `print_ticks()` 的实现；不恢复 Lab3 定次关机逻辑，不修改任务一或调度算法。不在中断处理函数中直接修改时间片、运行队列、stride 或优先级，不调用 `schedule()`、`proc_run()`，不改动 `tf->epc` 或自行开中断。先进行静态核对，并通过 `make -B obj/kern/trap/trap.o` 单独验证编译；完整运行及时间片效果待任务一和对应调度算法完成后验证。

##### 最终提示词

以下是经过迭代优化后，最终成功实现该功能的提示词：

````markdown

[PROMPT]

**任务：** 修改当前 RISC-V ucore Lab6 工程的 `D:/OS_lab/OS_lab/code/kern/trap/trap.c`，在已恢复的 Lab5 `interrupt_handler()` 实现上完成 Lab6 时钟节拍接入。每次 S 模式时钟中断都持续设置下一次时钟事件、更新时钟计数，并在当前进程有效时，通过统一的 `sched_class_proc_tick(current)` 将节拍交给调度框架，使后续 RR、Stride 能够管理时间片与重新调度请求。

**操作要求：** 在明确要求执行本提示词时，必须修改工程中的实际文件，不能只输出示例代码。先阅读当前函数及下列依赖，仅修改现有 `interrupt_handler()` 的 `IRQ_S_TIMER` 分支及与本次改动直接相关的说明性注释。保留其他中断分支、原因码处理、函数签名及原有周期输出逻辑，不另建第二个中断处理函数。

保留框架原有的 `//lab6 function1-2 YOUR CODE update interrupt_handler` 补充提示注释及已有 Lab3 注释，不删除、改写或移动它们；在本次更新处另加 `//lab6 function1-2 2412084`，说明改动归属。现有文件已包含 `clock.h`、`proc.h` 和 `sched.h`，不重复声明已有接口。

不修改 `alloc_proc()`、调度类包装函数、`schedule()`、RR、Stride、`exception_handler()`、`trap()`、`print_ticks()`、汇编入口、时钟驱动、构建配置或测试，不提交或推送 Git。本任务不需要新增辅助函数、全局变量或公开接口。

**输出要求：** 依据下列 `[RELY]`、`[GUARANTEE]`、`[SPECIFICATION]`，以当前工程真实代码为准完成修改。说明旧版周期调度请求与新版逐节拍转交的区别、`current == NULL` 和 idle 的处理方式、原有分支及注释的保留情况，并报告实际检查结果。区分静态核对、目标文件编译、完整链接和运行验证；不能使用空函数桩绕过后续依赖，也不能把预计结果写成测试通过。

[RELY]

先读取 `code/kern/trap/trap.c`、`trap.h`、`code/kern/driver/clock.h`、`clock.c`、`code/kern/process/proc.h`、`code/kern/schedule/sched.h`、`sched.c` 和 `code/libs/riscv.h`，以实际定义为准，不重新定义已有类型、常量或接口。

当前 `interrupt_handler()` 已正确清除 `tf->cause` 的中断标志位，再按原因码分支处理。本任务保留这部分逻辑。

已有接口为：

```c
// clock.h
extern volatile size_t ticks;
void clock_set_next_event(void);

// proc.h
extern struct proc_struct *current;
extern struct proc_struct *idleproc;

// sched.h
void sched_class_proc_tick(struct proc_struct *proc);
```

- `IRQ_S_TIMER` 为 S 模式时钟中断原因码。`clock_set_next_event()` 通过 SBI 设置下一次事件，每次时钟中断均应调用。
- `ticks` 是共享时钟计数，`clock_init()` 将其初始化为零；每次 S 模式时钟中断增加一次，不因是否存在当前进程而跳过计数。
- 当前 `TICK_NUM` 为 100。已有 `print_ticks()` 用于周期性输出，其实现及 `DEBUG_GRADE` 分支保持不变。周期输出与调度节拍转交应相互独立。
- 当前旧版时钟分支在每 `TICK_NUM` 次中断输出后，若 `current != NULL` 就直接设置 `current->need_resched = 1`；本任务需要将这一调度职责改为每个节拍都转交调度框架。
- `sched_class_proc_tick()` 对非 idle 进程调用当前调度类的 `proc_tick()`；对 idle 设置其调度请求。该包装函数不接受空进程指针，因此调用前必须判断 `current` 有效，且不能跳过 idle。
- 时间片如何消耗、何时设置 `need_resched` 由具体调度类决定。`interrupt_handler()` 不直接操作时间片、运行队列或 Stride 参数。
- 现有 `trap()` 在允许的用户态返回路径检查调度请求，`cpu_idle()` 等显式入口也会调用调度器；本任务不改变实际调度位置，不在时钟分支内直接切换进程。

[GUARANTEE]

仅更新以下现有接口，签名不变：

```c
void interrupt_handler(struct trapframe *tf);
```

保留非 `static` 的现有定义形式。更新后，每次 S 模式时钟中断均完成时钟维护，并在 `current` 有效时将一个节拍交给当前调度框架；其他中断行为保持不变。不新增公开接口，不修改已有调度类包装函数。

[SPECIFICATION]

## interrupt_handler

**Pre-Condition：**

- `tf` 指向有效 trapframe，其中保存本次中断原因；当前函数的原因码解析方式与 RV64 的 `scause` 布局一致。
- 真实 S 模式时钟中断发生前，时钟驱动已经初始化。
- `current` 可能为空。若非空，则指向有效进程；对应调度框架、运行队列及当前调度类已完成初始化，并满足处理节拍的运行前提。

**Post-Condition：**

- S 模式时钟中断发生时，下一次时钟事件已设置，`ticks` 恰好增加一次，原有周期输出条件和输出行为保持不变。
- `current != NULL` 时，每次 S 模式时钟中断恰好调用一次 `sched_class_proc_tick(current)`，调用不受周期输出条件限制；idle 同样通过该接口处理。
- `current == NULL` 时仍完成时钟设置、计数和按条件输出，不解引用空指针，不调用节拍包装接口。
- 原有在周期输出分支内直接设置 `current->need_resched` 的调度请求逻辑被节拍转交替代。中断处理函数不自行设置或清除普通进程的调度请求，不自行消耗时间片。
- 软件中断、其他已定义中断和未知中断保持原有处理行为；trapframe 的返回地址、状态和通用寄存器不被本次更新改动。

**Case 1：当前进程有效且不是 idle。** 每次时钟中断完成下一次事件设置和计数，并通过统一接口转交一个节拍。由当前调度类决定时间片和调度请求的变化；不能只在第 100 个节拍或输出时才通知调度类。

**Case 2：当前进程是 idle。** 同样调用统一节拍接口，使用包装函数已有的 idle 处理规则。不能因为 idle 不属于普通运行队列而过滤掉该调用，也不能直接调用具体调度类的 `proc_tick()` 来绕开包装函数。

**Case 3：当前进程为空。** 跳过节拍接口调用，但维持时钟事件和 `ticks` 的正常更新；不能提前返回而遗漏时钟维护。

**Case 4：到达周期输出时刻。** 保留原有 `ticks % TICK_NUM == 0` 时的输出。该次节拍仍按当前进程是否有效恰好转交一次，不能重复转交或额外强制普通进程重新调度。

**Case 5：其他中断原因。** 沿用原有分支和提示信息，不更新本次任务的时钟计数，不调用调度节拍接口，不改变未知中断的现场打印行为。

**Requirements：**

- 先设置下一次时钟事件并更新计数；节拍调用独立于周期输出分支，保持每个有效当前进程每个时钟中断只收到一次通知。
- 不添加 Lab3 的定次关机行为，不修改 `print_ticks()` 或 `DEBUG_GRADE` 语义。
- 不在本函数直接实现 RR、Stride、入队、出队或进程选择；不直接调用 `schedule()`、`proc_run()`，不修改 `current`。
- 不修改 `tf->epc` 或自行执行 `sret`，不无条件打开中断，不引入锁、睡眠或动态分配。
- 仅完成任务二的时钟接入，保留任务一及其他模块代码不变，并保留全部框架补充提示注释。

## 验证要求

1. 静态核对 `clock_set_next_event()`、计数、周期输出和节拍转交的调用条件，确认空指针检查覆盖调用，idle 未被过滤，旧的周期直接调度请求已移除，其他中断分支和框架注释保持不变。
2. 在 WSL 的工程 `code` 目录、工具链环境已配置的条件下，执行 `make -B obj/kern/trap/trap.o`，记录真实编译结果和诊断信息；本项编译不依赖任务一已经完成。
3. 完整链接与运行还依赖任务一完成调度字段初始化，以及 RR 或其他所选调度类实现。条件不满足时仅记录可完成的检查，不补写其他模块或新增空桩。
4. 待依赖完成后，结合 QEMU 和当前 `make grade` 检查时钟持续触发、时间片耗尽后提出调度请求及 idle 行为；不能仅凭周期输出出现，就宣称每个节拍均已正确转交或完整调度实验通过。


````


#### 任务三：理解调度器框架的实现

##### 1. 调度类结构体分析

`struct sched_class` 保存了一种调度算法的名称和五个函数指针。框架通过这些指针调用算法，各成员的作用如下。

| 成员 | 作用 | 调用时机 |
| --- | --- | --- |
| `name` | 保存算法名称。 | 初始化完成后打印，方便确认使用的算法。 |
| `init(rq)` | 初始化运行队列。 | `sched_init()` 中调用。 |
| `enqueue(rq, proc)` | 将进程加入运行队列，维护节点和计数等状态。 | 进程被唤醒，或当前进程仍可运行、需要重新入队时调用。 |
| `dequeue(rq, proc)` | 将进程从运行队列中移除。 | `schedule()` 选中下一进程后调用。 |
| `pick_next(rq)` | 按算法规则选择下一进程，空队列返回 `NULL`。 | 每次调度时调用一次，之后还需要单独出队。 |
| `proc_tick(rq, proc)` | 处理时钟节拍，更新时间片和调度请求。 | 普通进程的时钟节拍由框架转交到这里；idle 由包装函数处理。 |

使用函数指针后，框架只需要知道“入队、出队、选择进程”等操作，不需要知道算法内部怎么实现。例如，RR 选择队首进程，Stride 选择 stride 最小的进程，但框架都可以通过 `pick_next()` 获取结果。如果直接在调度函数中写死选择规则，以后增加算法时就要修改通用代码。现在只需实现同一组接口，再选择对应的调度类，修改会更集中。

##### 2. 运行队列结构体分析

对照本仓库代码可以看到，Lab5 的 `sched.h` 没有定义 `struct run_queue`。Lab5 调度时直接扫描全局 `proc_list`，从中寻找状态为 `PROC_RUNNABLE` 的进程；Lab6 则专门用运行队列保存等待运行的进程，不再每次扫描全部进程。

Lab6 的 `struct run_queue` 包含以下字段：

| 字段 | 含义 |
| --- | --- |
| `run_list` | 链表队列的头节点，供 RR 等算法使用。 |
| `proc_num` | 队列中的进程数，不包含当前正在运行的进程和 idle。 |
| `max_time_slice` | 最大时间片，当前设置为 5 个时钟节拍。 |
| `lab6_run_pool` | 斜堆的根指针，供 Stride 等算法使用。 |

同时支持链表和斜堆，是因为两种算法选择进程的方式不同。RR 按顺序轮流执行，进程在队尾入队、从队首取出，用链表比较方便。Stride 每次需要找到 stride 最小的进程，用斜堆这样的优先队列更合适。把两种结构放在同一个运行队列中，就能让不同算法使用同一套框架；具体使用哪一种，由当前调度类决定，并不是每个进程都要同时加入两种队列。

进程控制块中的 `run_link` 和 `lab6_run_pool` 分别是链表节点和斜堆节点，`rq` 记录所属队列。它们和 `proc_list` 使用的 `list_link` 不同：进程即使正在睡眠或已经成为僵尸，也可能还在全局进程链表中，但不应该留在运行队列里。

##### 3. 调度器框架函数分析

**`sched_init()`：初始化调度器。** Lab5 没有调度类初始化函数。Lab6 在这里选择 `default_sched_class`，让 `rq` 指向全局运行队列，设置最大时间片，再调用调度类的 `init()` 完成队列初始化。函数还会初始化框架中的 `timer_list`，它和保存可运行进程的 `run_list` 不是同一条链表。

**`wakeup_proc()`：唤醒进程并使其入队。** Lab5 主要把进程状态改为 `PROC_RUNNABLE`，并清除等待状态。Lab6 保留这些操作，同时对非当前进程调用入队接口，让调度器能够选到它。包装函数会排除 idle，已经可运行的进程也不会重复入队。

**`schedule()`：选择下一进程并按需切换。** Lab5 在这里遍历 `proc_list`；Lab6 改为调用调度类接口。它先关闭中断并清除调度请求，当前进程如果仍可运行，就重新入队；然后调用 `pick_next()`，将选中的进程出队。队列为空时选择 idle，选中进程的 `runs` 加一。若选中的不是当前进程，就调用 `proc_run()` 切换，最后恢复原来的中断状态。

这三个函数把通用流程固定下来，把队列操作和选择规则交给具体算法，所以更换 RR 或 Stride 时，不需要重写唤醒和调度流程。`proc_run()` 则负责切换页表和上下文，与“应该选谁运行”分开。

##### 4. 调度类初始化流程

内核从 `kern_entry` 开始，先建立启动页表和内核栈，再进入 `kern_init()`。完成内存和中断入口等初始化后，才初始化调度器。主要顺序如下：

```text
kern_entry
  → 建立启动页表、内核栈
  → kern_init()
      → 清零 BSS、cons_init()、dtb_init()
      → pmm_init()、pic_init()、idt_init()、vmm_init()
      → sched_init()
          → 初始化 timer_list
          → sched_class = &default_sched_class
          → rq = &__rq
          → rq->max_time_slice = MAX_TIME_SLICE
          → sched_class->init(rq)
          → 打印 sched_class->name
      → proc_init()
      → clock_init()
      → intr_enable()
      → cpu_idle()
```

`default_sched_class` 在 `default_sched.h` 中声明，具体对象及其函数指针由 RR 模块定义。`sched_init()` 把它的地址赋给 `sched_class`，后面框架就可以通过这个指针调用 RR 的各项操作。

这里要注意 `sched_init()` 在 `proc_init()` 之前。因为 `proc_init()` 创建 init 线程时，会通过 `wakeup_proc()` 将它加入运行队列，所以队列和调度类必须先准备好。最后开启时钟中断并进入 `cpu_idle()`，idle 根据初始调度请求调用 `schedule()`，开始运行已经就绪的 init 线程。

##### 5. 进程调度流程

时钟中断先把节拍交给调度类，调度类按时间片情况设置调度请求，框架再在允许调度的位置选择进程。下面的流程图以进程正常运行、没有退出请求的情况为例。

```mermaid
flowchart TD
    T["S 模式时钟中断"] --> E["__alltraps 保存现场，调用 trap()"]
    E --> H["interrupt_handler(): 设置下一次事件，ticks 加一"]
    H --> C{"current 有效？"}
    C -- 否 --> O["按条件周期输出，返回 Trap 处理路径"]
    C -- 是 --> W["sched_class_proc_tick(current)"]
    W --> I{"当前为 idle？"}
    I -- 是 --> IR["框架设置 need_resched"]
    I -- 否 --> PT["调度类 proc_tick(): 消耗时间片，按需设置请求"]
    IR --> O
    PT --> O
    O --> U{"从用户态进入且当前进程有效？"}
    U -- 是 --> R{"need_resched 已置位？"}
    R -- 否 --> RET["恢复现场，继续执行"]
    R -- 是 --> S["schedule(): 保存并关闭中断，清除本次请求"]
    U -- 否 --> K["恢复内核现场"]
    K --> P["等待 cpu_idle 或其他显式调度入口"]
    P --> S
    X["do_wait / do_exit 等直接进入调度"] --> S
    S --> Q{"current 仍为 PROC_RUNNABLE？"}
    Q -- 是 --> EN["sched_class_enqueue(): 普通进程入队，过滤 idle"]
    Q -- 否 --> PICK["sched_class_pick_next(): 选择一次"]
    EN --> PICK
    PICK --> N{"返回非空候选者？"}
    N -- 是 --> DE["sched_class_dequeue(next)"]
    N -- 否 --> ID["next = idleproc"]
    DE --> RUN["next 的 runs 加一"]
    ID --> RUN
    RUN --> SAME{"next 与 current 不同？"}
    SAME -- 是 --> SWITCH["proc_run(): 更新 current，切换页表和上下文"]
    SAME -- 否 --> END["本次调用返回前恢复原中断状态"]
    SWITCH --> RESUME["目标进程恢复执行；旧进程以后可能回到本次调用"]
    RESUME --> END
```

`need_resched` 可以理解为“当前进程需要让出 CPU”的标记。以 RR 为例，时钟中断发生后先消耗时间片，时间片用完时再设置这个标记。设置标记并不会马上切换进程，例如准备返回用户态时，`trap()` 会检查它，再决定是否调用 `schedule()`。

`schedule()` 开始时清除本次请求，再选择下一进程。如果选中的还是当前进程，就继续运行；如果选中了其他进程，才通过 `proc_run()` 切换。因此，一次时钟中断不一定对应一次进程切换。

切换时，`switch_to()` 保存当前进程的上下文，并恢复目标进程的上下文。新进程第一次运行会经过 `forkret → forkrets → __trapret` 恢复初始现场；运行过的进程则从上次暂停的位置继续执行。

##### 6. 调度算法切换机制

从 RR 切换到 Stride，主要需要完成以下几项：

| 位置 | 需要做的修改 |
| --- | --- |
| `default_sched_stride.c` | 实现比较函数和五项调度接口，定义 `stride_sched_class` 并绑定函数指针。 |
| `default_sched.h` | 声明调度类对象。当前已有 `stride_sched_class` 的声明，不用重复添加。 |
| `sched.c` 的 `sched_init()` | 将 `sched_class = &default_sched_class` 改为 `sched_class = &stride_sched_class`。 |
| `proc.h`、`alloc_proc()` | 为算法准备所需字段和初值；Stride 的字段由 Lab6 框架提供，初始化由任务一完成。 |

还要确认算法文件参与编译和链接。当前 Makefile 已包含 `kern/schedule` 目录，现有 Stride 文件可以使用原来的构建规则。切换后，可以通过打印的算法名称确认选择是否正确，再运行 `priority.c` 等程序检查调度效果。如果增加其他算法所需的新字段，也要同步补充定义和初始化。

这种设计方便切换，是因为框架始终通过同一组函数指针调用算法。只要新算法遵守接口约定，就可以继续使用原来的唤醒、时钟处理和进程切换代码，不需要把这些流程重新写一遍。

### 功能模块二：Round Robin 调度算法

**负责人：** 2412084-刘芳希

#### 模块功能描述

**需要实现/修改的函数：**

```c
// code/kern/schedule/default_sched.c
static void RR_init(struct run_queue *rq);
static void RR_enqueue(struct run_queue *rq, struct proc_struct *proc);
static void RR_dequeue(struct run_queue *rq, struct proc_struct *proc);
static struct proc_struct *RR_pick_next(struct run_queue *rq);
static void RR_proc_tick(struct run_queue *rq, struct proc_struct *proc);
```

**功能说明：**

本模块实现普通时间片轮转（RR）调度，让多个可运行进程按队列顺序轮流使用 CPU。运行队列采用双向循环链表，新加入的进程放在队尾，每次选择队首进程运行；时间片耗尽后设置 `need_resched`，由框架在允许的位置进行下一次调度。本模块不根据优先级分配时间片。

`RR_init()` 初始化队列、进程计数和最大时间片。`RR_enqueue()` 负责队尾入队，为耗尽或无效的时间片补充额度，保留有效的剩余时间片；`RR_dequeue()` 删除节点并更新队列归属和计数。`RR_pick_next()` 只返回队首进程，空队列返回 `NULL`，不提前出队；`RR_proc_tick()` 每次消耗一个节拍，时间片耗尽时提出调度请求。实现中还需防止重复入队、错误出队和计数下溢，保证链表、`rq` 和 `proc_num` 一致。

本模块通过 `default_sched_class` 与其他部分配合：`sched_init()` 选择并初始化 RR，`wakeup_proc()` 和 `schedule()` 调用入队接口，`schedule()` 负责选择、出队以及按需调用 `proc_run()` 切换。模块一提供进程调度字段的初始化和时钟节拍接入，使 `RR_proc_tick()` 能够持续收到节拍。idle 的过滤、空队列时的回退和实际上下文切换由框架处理，RR 只负责自己的队列与时间片规则。


#### 最终提示词

以下是经过迭代优化后，最终成功实现该功能的提示词：

````markdown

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

````

#### Lab5 与 Lab6 的函数对比

##### 对比函数及两版实现的差异

这里选择 `kern/schedule/sched.c` 中的 `schedule()` 进行对比。两版都会在中断保护下清除 `need_resched`、选择下一进程、增加 `runs`，并在需要时调用 `proc_run()`。主要区别在于如何找到下一进程。

| 对比项 | Lab5 | Lab6 |
| --- | --- | --- |
| 查找范围 | 遍历全局 `proc_list`，逐个检查进程状态。 | 从调度类维护的运行队列中选择。 |
| 当前进程的处理 | 从当前进程的链表位置向后查找，idle 则从表头开始。 | 当前进程仍可运行时先重新入队，idle 由包装函数过滤。 |
| 选择规则 | 查找顺序直接写在 `schedule()` 中。 | 通过 `sched_class_pick_next()` 调用具体算法。 |
| 选中后的处理 | 直接使用找到的进程。 | 先调用 `sched_class_dequeue()` 出队，再按需切换。 |
| 没有候选进程 | 回退到 idle。 | 同样回退到 idle。 |

因此，Lab5 的调度规则和查找过程写在一起；Lab6 则把通用调度流程保留下来，将选择规则交给 RR、Stride 等调度类。

##### 修改原因与不修改可能产生的问题

Lab6 要支持不同的调度算法，不能继续只按 `proc_list` 的顺序查找。RR 需要按照运行队列的先后顺序选择，Stride 则需要比较 stride 值，因此 `schedule()` 应调用统一接口，让具体算法决定选谁。

如果仍使用 Lab5 的实现，RR 的 `pick_next()` 就不会参与进程选择，后续也无法通过更换调度类切换算法。同时，Lab6 的 `wakeup_proc()` 已经会将就绪进程加入运行队列；旧版 `schedule()` 却不会将选中进程出队，可能使正在运行甚至后来进入睡眠的进程仍留在队列中，破坏队列与进程状态之间的对应关系。所以这次修改既是为了方便更换算法，也是为了与 Lab6 的队列管理方式保持一致。

#### RR 调度接口实现分析

##### RR_init：运行队列初始化

提示词要求建立空队列并设置计数和时间片参数。生成的实现使用 `list_init(&rq->run_list)` 初始化双向循环链表，将 `proc_num` 置为 0，并将 `max_time_slice` 设为 `MAX_TIME_SLICE`，当前为 5 个时钟节拍。

这里不能只把队列内存清零，因为空循环链表的头节点需要前后都指向自身。函数也会主动设置最大时间片，所以对清零的局部队列直接调用时，同样能够得到有效的初始状态。

##### RR_enqueue：进程入队与时间片设置

入队前先检查最大时间片为正、`proc->rq == NULL`，并确认 `run_link` 的前后指针都指向自身，避免同一节点重复挂接。随后处理时间片：若其小于等于 0，或超过队列允许的上限，就重置为最大时间片；若仍有有效的剩余额度，则保留，不因重新入队就获得完整时间片。

链表操作使用 `list_add_before(&rq->run_list, &proc->run_link)`。虽然是插在头节点之前，但在带头节点的循环链表中，这个位置就是队尾，因而不会插到其他等待进程前面。最后设置 `proc->rq = rq` 并增加 `proc_num`，使节点、所属队列和计数保持一致。

##### RR_dequeue：进程出队

出队前断言进程属于指定队列，且队列计数大于 0。之后使用 `list_del_init()` 删除节点，将 `proc->rq` 置空，并将 `proc_num` 减一。

`list_del_init()` 不仅连接节点的前后成员，还会让被删除节点重新指向自身。这样该进程下次入队时，能够满足“节点未挂接”的要求。出队不重置时间片，也不释放 PCB；它只表示进程暂时离开等待队列，准备交给 CPU 运行。

##### RR_pick_next：选择下一进程

函数先用 `list_empty()` 判断队列是否为空，空队列直接返回 `NULL`；否则通过 `list_next()` 取得队首节点，再使用 `le2proc(..., run_link)` 转换为对应进程。

这里仅返回指针，不删除节点，也不减少计数。因为 `schedule()` 在选中进程后还会调用出队接口，如果在此处提前删除，就会发生重复出队。空队列时也不直接返回 idle，而是交给框架完成回退。

##### RR_proc_tick：时间片消耗与调度请求

每收到一个节拍，若 `time_slice > 0`，就将其减一；当时间片小于等于 0 时，设置 `need_resched = 1`。例如，剩余时间片为 1 时，本次节拍使其变为 0，并提出调度请求；原本已经为 0 或负数时不再递减，直接提出请求。若进程之前已有调度请求，本函数也不会将它清除。

这与提示词中“只处理时间片，不直接切换”的要求一致。真正的选择和切换由框架后续调用 `schedule()` 完成，新的时间片则在进程重新入队时补充。当前运行进程已经出队，因此该函数不检查它是否仍属于 `rq`，也不操作运行队列。

##### default_sched_class：接入调度框架

实现将调度类名称设为 `RR_scheduler`，并把 `init`、`enqueue`、`dequeue`、`pick_next`、`proc_tick` 分别绑定到五个 RR 函数。算法函数为本文件内的 `static` 函数，`default_sched_class` 则作为外部对象供框架使用。

现有 `sched_init()` 已选择 `&default_sched_class`，所以定义该对象后，框架就可以直接使用 RR，不需要额外修改接入位置。进程唤醒和重新调度通过包装函数调用 RR，时钟中断则通过 `sched_class_proc_tick()` 转交节拍。

##### 关键链表操作与边界情况

RR 的基本顺序是“队尾入队、队首选择、选中后出队”。例如，队列中依次等待 A、B，当前进程 C 的时间片耗尽后重新入队，顺序变为 A、B、C，下一次便选择 A。这样可以让等待进程依次获得运行机会。

| 场景 | 当前实现的处理 |
| --- | --- |
| 空运行队列 | `RR_pick_next()` 返回 `NULL`，不把头节点当作进程。 |
| 新进程或时间片耗尽 | 入队时补充最大时间片。 |
| 仍有有效剩余时间片 | 保留剩余额度，不重新补满。 |
| 时间片为负或超过上限 | 入队时恢复为有效额度；节拍处理不继续递减非正值。 |
| 重复入队 | 通过队列归属和独立节点断言发现错误，不重复插入。 |
| 错误队列或重复出队 | 通过归属、计数断言拒绝错误操作，避免重复删除和计数下溢。 |
| 只有当前普通进程可运行 | 框架可将它重新入队再选出，时间片按规则处理，无需实际切换。 |
| idle 进程 | 框架过滤其入队，并单独处理节拍；RR 不把 idle 作为普通队列成员。 |

链表操作、`rq` 和 `proc_num` 需要一起维护，不能只改其中一项。当前队列操作由单核框架的中断保护配合完成，RR 接口内部没有增加新的锁或调度调用。这部分是按源码进行的实现分析，实际轮转效果仍需结合运行测试确认。

#### 测试结果与调度现象

##### make grade 输出与结果分析

本阶段尚未完成 `make grade` 验证，评分输出待后续补充，不将 QEMU 运行通过等同于评分通过。

##### QEMU 运行记录与调度现象

在 QEMU 4.1.1 中运行 hello、yield、spin、forktest 和 priority，五项测试均通过。hello 正常执行并退出；yield 五次主动让出后均恢复；spin 中的死循环子进程未阻止父进程继续运行；forktest 的 32 个子进程均完成；priority 的五个计算子进程均退出，输出 `sched result: 1 1 1 1 1`。各项最后均通过内存回收检查。具体命令、实际输出及截图见第五部分 5.3。

#### RR 算法分析

##### 优点

RR 的规则比较简单，只需要维护一个先入先出的运行队列。新进程放到队尾，时间片耗尽后重新排队，实现和理解都比较直观，也不需要提前知道进程要运行多久。

在调度正常、就绪进程数量有限的情况下，各进程可以轮流获得 CPU，不会因为某个进程一直计算而长期无法运行。对于持续可运行的进程，相同时间片也能提供比较公平的 CPU 使用机会，因此适合多个任务需要及时响应的场景。

##### 缺点

普通 RR 不区分任务的重要程度，也不根据任务长短调整顺序。一个很短的任务如果排在多个长任务后面，仍需要等待；重要任务也不会因为优先级较高而提前运行。因此，它不保证平均等待时间或周转时间最小，也不能单靠轮转保证实时任务的截止时间。

另外，进程切换需要保存和恢复上下文，当前实现还会切换页表并刷新 TLB。切换过于频繁会增加开销，也可能影响缓存命中率。就绪进程越多，等待轮到自己的时间通常也越长，所以“每个进程都有机会运行”并不代表响应时间一定很短。

##### 时间片大小对系统性能的影响

时间片过小时，进程可以较快轮到 CPU，交互任务的响应通常更及时，但同样一段计算需要经过更多次调度和上下文切换，系统开销会增大。

时间片过大时，切换次数减少，长时间计算的任务能连续运行更久，但后面的任务也要等得更久。如果大部分任务都能在一个时间片内结束，RR 的运行效果就会接近先来先服务，短任务可能被前面的长任务拖慢。

当前 `MAX_TIME_SLICE` 为 5。按本实验约 10 ms 一个时钟节拍计算，一个完整时间片约为 50 ms，实际运行还会受到中断处理、主动让出和阻塞等因素影响。这里的 5 表示节拍数，不是 5 ms。

#### 拓展思考

##### 支持优先级的 RR：提示词如何修改

当前提示词要求普通 RR，所有进程使用相同的时间片额度。如果要支持优先级，需要先明确优先级的含义，不能只增加一句“考虑优先级”。例如，可以选择加权 RR：仍按队列顺序轮转，但优先级越高，每次获得的完整时间片越长。

采用这种方案时，可以在四段式提示词中补充以下要求：

| 部分 | 需要补充的内容 |
| --- | --- |
| `[PROMPT]` | 明确实现加权 RR，同一队列仍按先入先出轮转，优先级影响时间片额度。 |
| `[RELY]` | 说明 `lab6_priority` 表示权重，默认值为 1，并核对已有优先级设置接口。 |
| `[GUARANTEE]` | 保留五项调度接口，调整时间片补充规则，不改变框架的选择与出队顺序。 |
| `[SPECIFICATION]` | 规定完整时间片按“基础额度 × 权重”计算，明确零权重、最大权重及乘法溢出的处理。优先级变化在下一次补充完整时间片时生效，当前已分配的剩余额度先保留。 |

同时要修改原来的统一时间片上限检查，否则高权重进程的额度超过基础时间片后，会被旧规则重新压回相同的值。还应要求测试相同权重、不同权重和运行中调整权重的情况，检查长期 CPU 分配是否大致符合预期。若选择“高优先级队列先运行、同级内部 RR”的方案，则还需要说明低优先级进程如何避免饥饿，不能与加权时间片方案混为一谈。

##### 当前实现是否支持多核调度

当前实现不支持多核调度。框架只有一份全局 `current`、`idleproc` 和运行队列，队列操作主要通过关闭本核中断保护，没有用于多个 CPU 之间互斥访问的队列锁。`sched_class` 中的多核负载均衡接口也仍然是注释，并未实现。

在单核环境中，关闭中断可以防止本核被中断打断，但不能阻止另一个 CPU 同时修改队列。直接放到多核环境下，可能出现重复选择同一进程、链表损坏或 `proc_num` 更新丢失等问题，因此不能只增加 QEMU 的 CPU 数量就认为已经支持多核。

##### 支持多核调度需要补充的提示词要求

如果要让 AI 生成多核版本，提示词首先要说明采用共享运行队列还是每核独立队列。例如，采用每核队列时，需要增加各 CPU 的当前进程、idle 进程和队列信息，并明确新进程放到哪个 CPU、何时进行迁移。具体还应补充：

1. **队列同步。** 使用适合中断上下文的锁保护链表、计数和进程归属，规定锁与本核中断保护的配合方式。涉及两个队列时规定加锁顺序，避免迁移时死锁。
2. **运行状态。** 保证一个进程同一时刻最多在一个 CPU 上运行或等待，选择、出队和运行状态更新之间不能留下被其他 CPU 重复选中的机会。
3. **节拍与唤醒。** 每个 CPU 处理自己的时钟节拍；跨核唤醒时，明确是否需要核间中断通知目标 CPU 重新调度。
4. **负载均衡与迁移。** 规定空闲 CPU 如何获取其他队列的任务，以及迁移时如何处理队列归属、剩余时间片和 CPU 亲和性。
5. **内存可见性与切换。** 核对锁和原子操作的内存顺序，明确切换前后的锁释放规则；涉及共享页表更新时，还需考虑其他 CPU 的 TLB 同步。
6. **验证方式。** 在多个 CPU 上测试并发创建、唤醒、退出和迁移，检查是否重复运行、丢失任务、计数不一致或死锁，不能只以启动成功作为多核正确的依据。


---

## 五、测试与验证

<!-- 根据该实验的具体情况，提供完整的测试运行截图，应包含：
- 编译及运行成功的输出（make qemu），可能有多个
- 测试通过的结果（make grade），只有一个
-->

### 5.1 前置代码编译检查

**负责人：** 2412084-刘芳希

**测试目的：** 检查从 Lab2、Lab3、Lab4、Lab5 复用并适配的前置代码是否能够通过分文件编译，覆盖 First-Fit、物理内存初始化、页映射与地址空间复制、Trap 入口与返回、用户态和内核态系统调用封装、用户程序加载、进程复制与退出回收，以及适配 Lab6 的通用调度入口和上下文切换。区分前置补码中的语法、声明、类型及接口错误，与 Lab6 后续模块尚未完成造成的依赖阻塞。

**执行方法：** 在 WSL 中进入工程的 `code` 目录，配置实际安装的 RISC-V 工具链路径后执行以下命令；下列 `PATH` 沿用此前实验配置，若本机安装位置不同应相应调整。`-B` 强制重新编译，避免使用旧目标文件；`-k` 在单个目标失败后继续检查其他独立目标。本阶段仅编译目标文件，不执行完整链接、`make qemu` 或 `make grade`。`alloc_proc()` 和 `interrupt_handler()` 先按 Lab5 版本恢复，其 Lab6 更新留到模块一。

```bash
cd /mnt/d/OS_lab/OS_lab/code
export PATH=/home/user/compiler-lab/riscv-elf-toolchains/bin:$PATH

make -B -k \
  obj/kern/mm/default_pmm.o \
  obj/kern/mm/pmm.o \
  obj/kern/mm/vmm.o \
  obj/kern/mm/kmalloc.o \
  obj/kern/trap/trapentry.o \
  obj/kern/process/switch.o \
  obj/kern/schedule/sched.o \
  obj/kern/process/proc.o \
  obj/kern/trap/trap.o \
  obj/kern/syscall/syscall.o \
  obj/user/libs/syscall.o
```

**预期结果：** 上述前置目标文件均能通过编译或汇编，不出现新增的语法、类型、隐式声明或已使用静态函数未定义等诊断。

**实际结果：** 本次在 WSL 中执行上述命令，终端依次输出十一个目标对应的 `+ cc` 记录，全部完成重新编译或汇编，随后正常返回命令提示符，未出现编译警告、错误或 Make 失败信息。前置代码的分文件编译检查通过；本次结果仅覆盖目标文件生成，不代表完整内核链接、QEMU 运行或评分测试通过。

| 检查文件 | 编译结果 | 结果说明 |
| --- | --- | --- |
| `kern/mm/default_pmm.c` | 通过 | First-Fit 分配与释放代码编译完成，无警告或错误。 |
| `kern/mm/pmm.c` | 通过 | 物理内存初始化、页映射、普通页面复制、页表打印及回收代码编译完成。 |
| `kern/mm/vmm.c` | 通过 | `dup_mmap()`、地址空间管理及用户内存检查代码编译完成。 |
| `kern/mm/kmalloc.c` | 通过 | 分配器及内存统计依赖编译完成。 |
| `kern/trap/trapentry.S` | 通过 | Trap 入口及支持用户态、内核态返回的 `RESTORE_ALL` 汇编完成。 |
| `kern/process/switch.S` | 通过 | 上下文切换代码汇编完成。 |
| `kern/schedule/sched.c` | 通过 | 通过 Lab6 调度类接口组织的 `schedule()` 编译完成。 |
| `kern/process/proc.c` | 通过 | Lab5 进程初始化、装载、复制、等待与退出代码编译完成。 |
| `kern/trap/trap.c` | 通过 | Lab5 版本的时钟处理及系统调用异常处理代码编译完成。 |
| `kern/syscall/syscall.c` | 通过 | 内核分发、包装函数及保留的 Lab6 新增表项编译完成。 |
| `user/libs/syscall.c` | 通过 | 固定五参数入口、RV64 参数及返回值封装代码编译完成。 |


**结果确认方法：** 将命令中的十一个目标与终端的十一个 `+ cc` 记录逐项对应，确认 C 文件和汇编文件均实际重新处理，而不是复用旧目标文件；检查全部输出，未发现警告、错误或失败信息，命令执行后返回终端提示符。截图未单独显示 `$?`，因此不额外记录未经显示的退出码。后续仍需在模块一完成调度字段与时钟节拍更新、模块二完成 RR 后，验证完整构建和运行；当前编译通过不能替代这些行为验证。

**测试截图：**

![Lab6 前置代码编译检查：十一个目标均重新编译或汇编，未出现警告或错误](<images/前置任务测试.png>)


---



### 5.2 模块一：调度框架更新代码编译检查

**负责人：** 2412084-刘芳希

**测试目的：** 检查任务一对 `alloc_proc()` 的调度字段初始化，以及任务二对 `interrupt_handler()` 的时钟节拍接入，是否能通过所在文件的编译，确认没有新增的语法、类型或接口声明错误。

**执行方法：**

```bash
cd /mnt/d/OS_lab/OS_lab/code
export PATH=/home/user/compiler-lab/riscv-elf-toolchains/bin:$PATH

make -B -k \
  obj/kern/process/proc.o \
  obj/kern/trap/trap.o

echo $?
```

**预期结果：** 终端出现 `kern/process/proc.c` 和 `kern/trap/trap.c` 的两条 `+ cc` 记录，无新增编译警告或错误，Make 退出码为 `0`。

**实际结果：** 终端输出了 `+ cc kern/process/proc.c` 和 `+ cc kern/trap/trap.c`，两个文件均重新编译完成，未出现编译器警告或错误。紧接着执行 `echo $?`，返回 `0`，说明本次 Make 命令执行成功，模块一的分文件编译检查通过。

本次 Make 提示 `obj/user/libs/panic.d` 的修改时间比当前时间快 `0.024 s`，并输出 `Clock skew detected`。这是文件时间戳警告，与代码编译错误不同；本次使用 `-B` 强制重新编译，两个目标都有对应的编译记录，且退出码为 `0`。

| 检查文件 | 对应任务 | 编译结果 |
| --- | --- | --- |
| `kern/process/proc.c` | 任务一：调度字段初始化 | 通过 |
| `kern/trap/trap.c` | 任务二：时钟节拍接入 | 通过 |

**测试截图：**

![模块一编译检查：proc.c、trap.c 重新编译完成，Make 存在时间戳警告，退出码为 0](images/模块一测试.png)

---

### 5.3 模块二：RR 调度运行测试

**负责人：** 2412084-刘芳希

**测试目的：** 使用现有用户程序检查 RR 接入后的基本运行、主动让出 CPU、时间片抢占，以及多进程创建、运行和回收。本次完成了 hello、yield、spin、forktest 和 priority 五项 QEMU 运行测试，结果均通过。

#### 5.3.1 测试环境

测试在 WSL 的 `/mnt/d/OS_lab/OS_lab/code` 目录中进行，使用 RISC-V 交叉工具链和 QEMU 4.1.1。环境配置及版本确认命令如下：

```bash
cd /mnt/d/OS_lab/OS_lab/code
export PATH=/home/user/compiler-lab/riscv-elf-toolchains/bin:$PATH
"$QEMU411" --version
```

终端返回 `QEMU emulator version 4.1.1`，确认使用的版本与此前成功启动内核时一致。

![QEMU 环境确认：版本为 4.1.1](images/QEMU版本确认.png)

#### 5.3.2 构建与运行方式

我们分别通过 `make build-程序名` 选择并构建测试程序，再使用 `make QEMU="$QEMU411" qemu` 启动镜像。每次运行都确认输出 `sched class: RR_scheduler`，并核对 `kernel_execve` 中的程序名，避免把不同程序的输出混在一起。完成一项后退出 QEMU，再构建下一项。

#### 5.3.3 hello：基本运行与退出

**执行命令：**

```bash
make build-hello
make QEMU="$QEMU411" qemu
```

**实际结果：通过。** 内核显示调度类为 `RR_scheduler`，随后加载 `hello`。进程 2 正常打印 `Hello world!!.`、`I am process 2.` 和 `hello pass.`，最后出现 `all user-mode processes have quit.` 与 `init check memory pass.`，说明该程序能够获得 CPU、执行并退出，资源回收检查也通过。

![RR hello 测试：程序执行、退出及资源回收检查通过](images/RR_hello测试.png)

#### 5.3.4 yield：主动让出后恢复执行

**执行命令：**

```bash
make build-yield
make QEMU="$QEMU411" qemu
```

**实际结果：通过。** 程序每次调用 `yield()` 后都恢复执行，依次输出 iteration 0～4，随后打印 `All done in process 2.` 和 `yield pass.`，最终通过进程退出及内存回收检查。

这个测试说明主动让出后的调度请求、重新入队及恢复执行能够正常配合。由于程序只有一个用户进程，它主要验证恢复执行的路径，不单独用于证明多个用户进程的交替顺序。

![RR yield 测试：五次主动让出后均恢复执行，程序正常结束](images/RR_yield测试.png)

#### 5.3.5 spin：时间片抢占

**执行命令：**

```bash
make build-spin
make QEMU="$QEMU411" qemu
```

**实际结果：通过。** 子进程输出 `I am the child. spinning ...` 后进入死循环，但父进程仍能重新获得 CPU，继续输出杀死子进程的提示。之后 `kill returns 0`、`wait returns 0`，并出现 `spin may pass.` 和 `init check memory pass.`。

子进程没有主动让出 CPU，父进程却仍能继续执行，说明本次测试中的时钟节拍、时间片耗尽和重新调度能够正常工作，没有让死循环进程一直占用 CPU。父进程也成功终止并回收了子进程。

![RR spin 测试：死循环子进程被抢占，父进程成功终止并回收它](images/RR_spin测试.png)

#### 5.3.6 forktest：多进程入队、退出与回收

**执行命令：**

```bash
make build-forktest
make QEMU="$QEMU411" qemu
```

**实际结果：通过。** 程序创建的 32 个子进程均输出了编号，本次截图中依次为 `I am child 0` 到 `I am child 31`。父进程完成等待后输出 `forktest pass.`，随后出现全部用户进程退出和内存检查通过的信息，没有出现队列断言失败或等待子进程失败的提示。

该结果说明反复创建、调度、退出和回收进程时，运行队列与进程管理能够正常配合。截图中的编号顺序是本次运行现象，不将其当作每个时间片的完整调度记录。

![RR forktest 测试：32 个子进程完成运行，等待与回收检查通过](images/RR_forktest测试.png)

#### 5.3.7 priority：多个计算进程运行

**执行命令：**

```bash
make build-priority
make QEMU="$QEMU411" qemu
```

**实际结果：通过。** 调度类仍为 `RR_scheduler`。五个计算子进程都获得了运行机会并输出结果，父进程成功等待全部子进程，打印 `main: wait pids over`，最后通过退出与内存回收检查。本次记录如下，时间为子进程输出的系统时间，不能直接视为各自累计占用 CPU 的时间。

| 子进程 PID | 设置的优先级 | 累计计算量 acc | 输出时间（ms） |
| --- | --- | --- | --- |
| 3 | 1 | 784000 | 2010 |
| 4 | 2 | 876000 | 2010 |
| 5 | 3 | 956000 | 2010 |
| 6 | 4 | 848000 | 2020 |
| 7 | 5 | 880000 | 2010 |

最终输出为 `sched result: 1 1 1 1 1`。各进程的计算量处于相近范围，没有随优先级按比例增加，符合本次普通 RR 不使用优先级分配时间片的设计。这个整数归一化结果不表示各进程精确获得了相同 CPU 时间。

![RR priority 测试：五个计算进程均完成，归一化结果为 1 1 1 1 1](images/RR_priority测试.png)

#### 5.3.8 测试结果汇总

| 测试项 | 结果 | 本次观察 |
| --- | --- | --- |
| hello 基本运行 | 通过 | 用户程序执行并退出，资源回收检查通过。 |
| yield 主动让出 | 通过 | iteration 0～4 均正常输出，让出后可以继续执行。 |
| spin 时间片抢占 | 通过 | 子进程死循环后，父进程仍能运行并完成 kill、wait。 |
| forktest 多进程创建与回收 | 通过 | 32 个子进程完成运行，父进程等待及回收正常。 |
| priority 多进程计算 | 通过 | 五个计算子进程均结束，归一化结果为 1 1 1 1 1。 |

五项测试均显示 `RR_scheduler`，并最终输出 `init check memory pass.`。用户程序结束后，内核继续输出 `100 ticks`，说明时钟仍在触发，并非程序卡住。
---

## 六、实验总结与收获

### 对操作系统的理解

1. 列出你们认为本实验中重要的知识点，以及与对应的 OS 原理中的知识点，并简要说明二者的含义、关系和差异
2. 列出你们认为 OS 原理中很重要、但在本实验中没有对应上的知识点

### AI 协作开发的经验

[写出你们在与 AI 协作过程中实际收获的经验或者感悟]

---
