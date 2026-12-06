# Lab6 前置补码提示词汇总

本文汇总前序实验基础代码所需的完整提示词，按实验来源和功能分隔。以仓库各实验分支的既有 Markdown 为来源，保留原有功能规则、边界处理和四段式结构，仅作当前 Lab6 所需的修改。来源为本地对应分支内容；除 schedule() 的调度规则调整和已在 Lab5 完成的时钟行为更新外，不重新设计原算法。

## 功能索引

| 实验来源 | 功能 | 对应目标 |
| --- | --- | --- |
| Lab2 | 物理内存初始化 page_init() | `kern/mm/pmm.c` |
| Lab2 | First-Fit 连续物理页分配器 | `kern/mm/default_pmm.c` |
| Lab3 | Trap 入口与上下文恢复（采用 Lab5 更新版） | `kern/trap/trapentry.S` |
| Lab3 | 中断与时钟处理（先恢复 Lab5 逻辑） | `kern/trap/trap.c` |
| Lab4 | 虚拟内存页操作 | `kern/mm/pmm.c` |
| Lab4 | 进程初始化与初始现场（仅 proc_init、copy_thread） | `kern/process/proc.c` |
| Lab4 | 进程运行与上下文切换（不含旧 schedule） | `kern/process/proc.c`、`switch.S` |
| Lab4 | schedule()：使用 Lab6 调度类的修改版 | `kern/schedule/sched.c` |
| Lab5 | 用户态系统调用与页表打印 | `kern/trap/trap.c`、`kern/syscall/syscall.c`、`kern/mm/pmm.c`、`user/libs/syscall.c` |
| Lab5 | 创建加载第一个用户进程及等待 | `kern/process/proc.c`，及原提示词规定的页表回收与分配器统计依赖 |
| Lab5 | 复制用户进程（普通复制，不含 COW） | `kern/process/proc.c`、`kern/mm/vmm.c`、`kern/mm/pmm.c` |
| Lab5 | 进程退出与进程控制 | `kern/process/proc.c` |


## Lab2 来源的提示词


### 物理内存初始化 page_init()

**来源：** `lab2:report/prompt_task1.1_page_init.md`。

`````markdown
# 模块一任务一：物理内存初始化提示词

**负责人：2412084-刘芳希。**

[PROMPT]

**任务：** 为当前 RISC-V ucore 实验六恢复此前实验的物理内存探测与页描述符初始化功能。在仓库根目录的 `code/kern/mm/pmm.c` 中补全 `page_init()`，使内核能够根据设备树识别内存，建立正确的地址转换和页面管理状态，将排除固件、内核镜像和描述符数组后的完整空闲页注册到当前 `pmm_manager`。

**操作要求：** 在我明确要求执行本提示词时，必须修改项目中的实际文件，而不只是展示代码。先核对以下依赖与现有实现，仅在 `code/kern/mm/pmm.c` 的 `//lab2 请补充你在lab2中的代码` 标记处补全该功能，保留原注释并添加 `//lab2 function1 2412084`，保留其他已有逻辑。不得修改其他任务、分配器、设备树解析器、启动页表、公共接口或测试。不要切换到 Best-Fit，不要提交或推送 Git。

**输出要求：** 依据下列真实工程依赖与行为规格实现，避免引入无关功能。完成后说明修改位置、地址和页号关系、保留区与空闲区边界，以及逐项验证结果。无法运行的检查要明确注明，不得将预计结果写成测试通过。

[RELY]

以 `code/kern/mm/pmm.c`、`pmm.h`、`memlayout.h`、`mmu.h`、`code/kern/driver/dtb.h` 和 `code/libs/defs.h` 的实际定义为准：

- **接口：** `get_memory_base()`、`get_memory_size()` 获取设备树内存信息；可使用 `panic()`、`cprintf()`、`PADDR()`、`pa2page()`、`page2pa()`、`set_page_ref()` 和 `init_memmap()`。后者要求页数大于零，且待注册页原先处于保留状态。
- **全局状态：** `pages` 是 `struct Page` 数组的虚拟地址；`pages[0]` 对应页号 `nbase = DRAM_BASE / PGSIZE`；`npage` 是物理页号上界，描述符数量为 `npage - nbase`，不能与空闲页数混淆。
- **地址关系：** `PADDR(kva) = kva - va_pa_offset`；`pa2page(pa) = &pages[PPN(pa) - nbase]`。偏移应符合启动映射的 `PHYSICAL_MEMORY_OFFSET`，不是 `KERNBASE - 内存基址`；`end` 是内核结束虚拟地址。当前 `KADDR()` 已定义；使用时须核对物理地址范围，也可复用 `page2kva()` 等现有转换接口。
- **宏与字段：** 使用 `PGSIZE`、`PPN`、`ROUNDUP`、`ROUNDDOWN`、`PHYSICAL_MEMORY_END` 及页面状态宏；`struct Page` 包含 `ref`、`flags`、`property`、`page_link`。初始化时不能假定描述符内存已经清零。

[GUARANTEE]

仅补全以下接口；必要的辅助函数限于本模块内的 `static` 函数，不改变公共接口：

```c
static void page_init(void);
```

[SPECIFICATION]

### page_init

**Pre-Condition：** 启动映射已建立，设备树初始化路径已执行，当前 `pmm_manager` 已初始化但尚未注册空闲区。本函数在启动时调用一次，不依赖尚未建立的页分配服务。

**Post-Condition：**

- 正确设置 `va_pa_offset`、`npage`、`pages`，输出探测范围和实际管理范围；所有地址、页号及描述符转换一致且不越界。
- `pages` 位于 `end` 之后并按页对齐，整个描述符数组落在有效内存内；页面状态初始化明确，未释放的页保持保留。
- 当前管理器仅接管排除 OpenSBI、内核和描述符数组后的完整空闲页，不遗漏可管理完整页，也不包含边缘不足一页的空间。

**Case 1：正常情况。** 内存信息和布局有效且存在完整空闲页时，满足上述后置条件并注册空闲区，注册前满足分配器的保留状态要求。

**Case 2：范围与对齐边界。** 内存末端超过 `PHYSICAL_MEMORY_END` 时截断到管理上界；描述符和空闲区起点向上按页对齐，管理末端向下对齐，所有大小与地址运算避免溢出。

**Case 3：无完整空闲页。** 描述符布局有效，但剩余空间不足一页或为零时，不调用 `init_memmap()`。

**Case 4：信息或布局无效。** 基址或大小无效、范围运算溢出、布局与固定映射不兼容，或无法容纳描述符数组时，通过 `panic()` 终止；必须在越界访问前发现问题。

**Requirements：** 验证构建及正常配置下的全局状态、保留区、空闲页和地址转换，并说明边界检查依据。保持测试不变；旧实验的 `test_page_init()` 仅作验证思路参考，当前测试以 `code/tools/` 实际文件为准，不假定旧测试已被移植。其他未完成任务导致的评分失败应单独说明，不扩展本任务修改范围。输出地址和页数时，格式说明符必须与实际参数类型一致。对传入 `%lx` 或 `%lu` 的宏常量及相关数值，应确保参数为对应的 `unsigned long` 类型，必要时显式转换；同时检查正常和异常路径中的打印语句，避免可变参数类型不匹配造成地址显示错误。
`````


### First-Fit 连续物理页分配器

**来源：** `lab5:report/report.md → 为 First-Fit 新设计的提示词`。

`````markdown
# 前置补码：First-Fit 物理内存分配器提示词

[PROMPT]

**任务：** 为当前 RISC-V ucore 实验六补齐此前实验中的 First-Fit 连续物理内存分配器。在仓库根目录的 `code/kern/mm/default_pmm.c` 中实现空闲页管理、连续页面分配与释放，使当前 `pmm_manager` 能够提供正确的物理页分配和回收服务。

**操作要求：** 在我明确要求执行本提示词时，必须修改项目中的实际文件，而不只是展示代码。先核对以下依赖与现有实现，仅在 `code/kern/mm/default_pmm.c` 的 `//lab2 请补充你在lab2中的代码` 标记处补全功能，保留原有注释，并在新增实现上方添加 `//lab2 function2-1 2412084`。可以在该区域添加必要的内部辅助函数及前置声明。不得修改已有 `basic_check()`、`default_check()` 的函数体、断言或执行逻辑，不修改头文件、`pmm.c`、其他模块、构建配置或测试。不要切换到 Best-Fit，不要提交或推送 Git。

**输出要求：** 依据下列真实工程依赖与行为规格实现，避免引入无关功能。完成后说明修改位置、空闲链表组织、分配拆分与释放合并过程，以及实际验证结果。无法运行的检查要明确注明，不得将预计结果写成测试通过。

[RELY]

以 `code/kern/mm/default_pmm.c`、`default_pmm.h`、`pmm.h`、`memlayout.h`、`code/libs/list.h` 和 `code/libs/defs.h` 的实际定义为准：

- **管理结构：** `free_area_t` 包含空闲链表头 `free_list` 和空闲页总数 `nr_free`。链表中的每个节点对应一个连续空闲块的首页，而不是块中的每一页。
- **全局声明：** `default_pmm.h` 已声明 `extern free_area_t free_area` 和 `extern const struct pmm_manager default_pmm_manager`。本文件需要提供对应定义，不能将 `free_area` 定义为 `static`。
- **页面描述符：** `struct Page` 包含 `ref`、`flags`、`property`、`page_link` 等字段。空闲块首页的 `property` 表示该块包含的连续页数，`PageProperty` 表示该页是空闲块首页；不能仅凭该标志为零就判断一页已分配。
- **页面状态接口：** 可使用 `PageReserved()`、`PageProperty()`、`SetPageProperty()`、`ClearPageProperty()`、`set_page_ref()` 等已有接口，不重新定义页面状态位。
- **链表接口：** 可使用 `list_init()`、`list_empty()`、`list_next()`、`list_prev()`、`list_add_before()`、`list_add_after()`、`list_del()`，通过 `le2page(le, page_link)` 取得对应页面描述符。注意 `list_add()` 的语义是在指定节点之后插入。
- **分配器接口：** `struct pmm_manager` 提供 `name`、`init`、`init_memmap`、`alloc_pages`、`free_pages`、`nr_free_pages`、`check` 字段。当前 `pmm.c` 已选择 `default_pmm_manager`，无需修改接入逻辑。
- **调用环境：** 上层 `alloc_pages()`、`free_pages()`、`nr_free_pages()` 已通过中断保护调用分配器。本模块不新增调度、锁或中断开关逻辑。
- **已有检查：** `basic_check()` 和 `default_check()` 已提供，且会临时替换空闲链表及计数进行检查。保留其实现，由管理器的 `.check` 指向 `default_check`。若在检查函数定义之前初始化接口表，应添加匹配的 `static` 前置声明。
- **实现限制：** 分配器初始化和管理过程不能依赖 `kmalloc()` 或尚未建立的页分配服务，不引入额外动态元数据。

[GUARANTEE]

补全以下全局对象、宏和内部函数，签名及类型与当前框架一致：

```c
free_area_t free_area;

#define free_list (free_area.free_list)
#define nr_free   (free_area.nr_free)

static void default_init(void);
static void default_init_memmap(struct Page *base, size_t n);
static struct Page *default_alloc_pages(size_t n);
static void default_free_pages(struct Page *base, size_t n);
static size_t default_nr_free_pages(void);

const struct pmm_manager default_pmm_manager;
```

`default_pmm_manager` 应连接上述实现，并将 `.check` 设置为已有的 `default_check`。必要的辅助函数限于本文件内的 `static` 函数，不改变公共接口。

[SPECIFICATION]

### default_init

**Pre-Condition：** 分配器尚未注册可分配物理页，本函数在初始化阶段调用。

**Post-Condition：** `free_list` 成为空的双向循环链表，`nr_free == 0`。

**Requirements：** 只初始化管理结构，不分配页面，不访问尚未建立的页面描述符，不将保留页加入空闲链表。

### default_init_memmap

**Pre-Condition：** `base` 指向有效的连续页面描述符，`n > 0`；区间内各页处于保留状态，且未与已有空闲块重叠。

**Post-Condition：**

- 初始化该区间的页面分配状态及引用计数，使其能够参与后续分配。
- 以首页表示该空闲块，设置正确的块长及 `PageProperty`。
- 将空闲块按地址升序插入链表，`nr_free` 恰好增加 `n`。

**Case 1：空闲链表为空。** 正确插入首个空闲块。

**Case 2：已有其他空闲块。** 正确处理插入链表头部、中间和尾部的情况，保持地址有序及链表结构完整。

**Requirements：** 不把区间中的每页都作为链表节点，不重复统计页面，不依赖描述符内存原本为零；插入后必须终止本次查找，避免重复插入。

### default_alloc_pages

**Pre-Condition：** 分配器已初始化，`n > 0`。

**Post-Condition：** 成功时返回恰好 `n` 个连续页面的首页，`nr_free` 恰好减少 `n`；失败返回 `NULL`，不改变空闲链表及计数。

**Case 1：空闲页总数小于请求。** 直接返回 `NULL`。

**Case 2：总空闲页足够，但没有足够大的连续块。** 遍历后返回 `NULL`，不能把不相邻的空闲块拼成连续分配。

**Case 3：找到大小恰好匹配的块。** 从空闲链表移除该块，清除已分配块首页的 `PageProperty`。

**Case 4：找到大于请求的块。** 从该块低地址端分配 `n` 页，剩余部分作为新的空闲块，正确设置其首页、块长和标志，并保持链表地址顺序。

**Requirements：**

- 从空闲链表头部开始，选择第一个能够满足请求的块，不能改为 Best-Fit。
- 成功分配的页面不再属于空闲块，不能残留有效的空闲块首页标志。
- 不将分配等同于建立页表映射，不在本函数中将页面引用计数增加为 1。

### default_free_pages

**Pre-Condition：** `base` 指向待释放区间首页，`n > 0`；区间内各页均为可合法释放的非保留页，不包含已在空闲链表中的页面，不与现有空闲块重叠。

**Post-Condition：**

- 将该区间恢复为空闲页面，引用计数归零。
- 按地址顺序插入空闲链表，合并物理相邻的前后空闲块。
- `nr_free` 恰好增加 `n`，不会因合并而重复增加。
- 合并后的空闲块仅由最终首页表示，被吸收的旧首页不再保留 `PageProperty`。

**Case 1：链表为空或前后均不相邻。** 插入独立空闲块。

**Case 2：仅与前一个块相邻。** 合并到前块，更新块长并移除多余节点。

**Case 3：仅与后一个块相邻。** 合并后块，更新块长并移除多余节点。

**Case 4：同时与前后块相邻。** 合并成一个完整连续块，正确维护最终首页、块长、标志和链表。

**Requirements：** 相邻判断依据页面描述符所代表的物理连续性，不能仅因两个节点在链表中相邻就合并。不能修改区间外已分配页面的状态，也不能直接清除正在遍历所需的链表指针。

### default_nr_free_pages

**Pre-Condition：** 分配器已初始化。

**Post-Condition：** 返回当前空闲物理页总数 `nr_free`，不修改任何管理状态；返回值不是空闲块数量。
`````


## Lab3 来源的提示词


### Trap 入口与上下文恢复（采用 Lab5 更新版）

**来源：** `lab5:report/report.md → 为 RESTORE_ALL 更新的提示词`。

`````markdown
# Lab6 前置补码提示词：Trap 入口与上下文恢复

[PROMPT]

**任务：** 为当前 RISC-V ucore 实验六补齐 Trap 入口与上下文恢复功能。目标文件为 `D:/OS_lab/OS_lab/code/kern/trap/trapentry.S`。

使内核在发生 Trap 后，能够将已保存的上下文交给 C 语言处理函数，并在处理函数返回后恢复执行环境，形成完整的“Trap 进入—现场保存—C 语言处理—现场恢复—Trap 返回”流程。恢复逻辑需要适配当前框架，支持返回用户态和内核态，并兼容新进程通过构造的 trapframe 首次进入执行的路径。

**操作要求：** 必须修改项目中的实际文件，而不是仅展示代码。

仅补全以下两个位置：

- `RESTORE_ALL` 中的 `#lab5:填写你在lab5中实现的代码` 标记处。
- `__alltraps` 中的 `#lab3:填写你在lab3中完成的代码` 标记处。

保留原有 lab3、lab5 注释，在新增实现处添加 `# lab3 function1 2412084`。

不得修改 `SAVE_ALL`、`struct trapframe`、`trap()` 的函数签名以及已有 `__trapret`、`forkrets` 返回流程，不修改其他实验模块、Makefile 或测试代码。不得通过增加空的中断或异常处理函数来绕过其他模块的编译错误。不要提交或推送 Git。

**输出要求：** 以工程真实代码为准，使用下列依赖、接口和行为规格完成实现。完成后说明修改内容、用户态与内核态返回的区别、关键约束的满足情况及实际验证结果。区分单文件编译通过、完整构建通过和运行测试通过；对于因其他模块尚未完成而无法执行的验证，应说明原因。

[RELY]

## 1. 已有文件与接口

- `kern/trap/trapentry.S`：包含 `SAVE_ALL`、`RESTORE_ALL`、`__alltraps`、`__trapret` 和 `forkrets`。
- `kern/trap/trap.h`：定义 `struct pushregs` 和 `struct trapframe`。
- `kern/trap/trap.c`：提供 C 语言处理入口：

```c
void trap(struct trapframe *tf);
```

该函数接收当前 trapframe，通过已有分发逻辑处理中断或异常。处理函数可能修改 trapframe 中的返回状态，恢复阶段必须使用最终保存的内容。

## 2. 上下文结构

当前框架的结构为：

```c
struct trapframe {
    struct pushregs gpr;
    uintptr_t status;
    uintptr_t epc;
    uintptr_t tval;
    uintptr_t cause;
};
```

`struct pushregs` 中的字段按照 x0 至 x31 的顺序排列。在当前 RV64 框架中，`uintptr_t` 和寄存器宽度均为 8 字节。

相对于 trapframe 起始地址，已有保存布局为：

- 第 0～31 个寄存器宽度槽位：通用寄存器 x0～x31。
- 第 32 个槽位：sstatus。
- 第 33 个槽位：sepc。
- 第 34 个槽位：stval，对应 `tf->tval`。
- 第 35 个槽位：scause。

整个 trapframe 占 `36 * REGBYTES` 字节。

## 3. 已有 SAVE_ALL 与 sscratch 约定

当前框架通过 `sscratch` 区分用户态与内核态入口：

- 正常运行在内核态时，`sscratch == 0`。
- 正常运行在用户态时，`sscratch` 保存该进程下一次进入 Trap 所需的内核栈指针。

`SAVE_ALL` 首先交换 `sp` 与 `sscratch`：

- 若来自用户态，交换后取得内核栈指针，用户栈指针暂存在 `sscratch`。
- 若来自内核态，交换后 `sp` 为零，再从 `sscratch` 取回原内核栈指针。

随后在内核栈上分配 trapframe，将原始 `sp` 保存到第 2 个槽位，并将 `sscratch` 清零。因此：

- 来自用户态时，第 2 个槽位保存原用户栈指针。
- 来自内核态时，第 2 个槽位保存原内核栈指针。
- `SAVE_ALL` 结束后，`sp` 指向 trapframe 起始地址，`sscratch == 0`。

恢复逻辑必须与实际 `SAVE_ALL` 一致，不得自行另设布局。

## 4. 宏与调用约定

`libs/riscv.h` 提供 `LOAD`、`STORE`、`REGBYTES` 和 `SSTATUS_SPP`。当前 RV64 配置中，`LOAD` 为 `ld`、`STORE` 为 `sd`、`REGBYTES` 为 8。

RISC-V 调用约定使用 a0 传递第一个参数。调用 C 函数时须满足栈对齐要求，并允许该函数按 ABI 使用调用者保存寄存器。

恢复时依据 trapframe 中保存的 `status` 判断返回特权级：

- `status & SSTATUS_SPP` 为零：返回 U 模式。
- `status & SSTATUS_SPP` 非零：返回 S 模式。

应根据即将恢复的现场判断，不能只根据最初进入 Trap 的来源判断。

## 5. 已有返回流程

```asm
__trapret:
    RESTORE_ALL
    sret
```

```asm
forkrets:
    move sp, a0
    j __trapret
```

`__trapret` 既用于普通 Trap 返回，也可能用于恢复新进程预先构造的 trapframe。因此，`RESTORE_ALL` 不能依赖此前一定执行过同一次 `SAVE_ALL` 或调用过 `trap()`。

对于位于进程内核栈顶的 trapframe，`sp + 36 * REGBYTES` 是恢复用户态前应保存到 `sscratch` 的内核栈指针；trapframe 第 2 个槽位则提供最终恢复到 x2 的栈指针。

[GUARANTEE]

必须补全以下两个汇编接口：

```asm
.macro RESTORE_ALL
    # 恢复当前 trapframe 所描述的执行状态
.endm

__alltraps:
    # 在已有 SAVE_ALL 的基础上连接 C 语言 Trap 处理入口
```

`RESTORE_ALL` 是汇编宏，`__alltraps` 是汇编入口标签，不应将它们改写为普通 C 函数。

交付结果必须满足：

- `__alltraps` 将当前 trapframe 正确传给 `trap()`。
- `trap()` 正常返回后衔接已有 `__trapret`。
- `RESTORE_ALL` 恢复通用寄存器、sstatus、sepc 和栈指针。
- 返回用户态前，为下一次 Trap 准备正确的 `sscratch`。
- 返回内核态时，保持 `sscratch == 0`。
- 已有 `sret` 能依据恢复的状态返回。
- 支持恢复符合当前布局和栈位置约定的人工构造 trapframe。

本任务不需要新增公开接口、全局变量或动态内存分配。

[SPECIFICATION]

## __alltraps

**Pre-Condition：**

- 处理器已经进入 Trap 处理入口，相关硬件状态已记录。
- 已有 `SAVE_ALL` 能按当前布局切换到可用内核栈并保存现场。
- 内核栈有足够空间保存上下文和执行 C 函数。
- `trap(struct trapframe *tf)` 接口保持不变。

**Post-Condition：**

- `trap()` 接收到指向当前真实 trapframe 的有效指针。
- 调用过程不会破坏后续恢复所需的数据。
- `trap()` 正常返回后，执行流进入已有 `__trapret`。
- 进入恢复阶段时，`sp` 仍能正确定位同一 trapframe，不产生栈偏移泄漏。
- `trap()` 对 trapframe 的有效修改能够传递给恢复阶段。

**Case 1：处理函数未修改返回现场。** 保留原现场，使恢复阶段能够返回被打断的执行流。

**Case 2：处理函数修改返回现场。** 当 `trap()` 修改 `tf->epc`、通用寄存器或返回状态时，后续恢复使用修改后的现场，不重新覆盖为进入 Trap 时的旧值。

**Requirements：**

- 遵守 RISC-V 参数传递和栈对齐约定。
- 不依赖调用者保存寄存器在 C 函数调用后仍保持原值。
- 不重复执行 `SAVE_ALL`，不重复分配 trapframe。
- 不在入口中实现中断分类、时钟计数或系统调用分发。
- 保持入口原有的四字节对齐。
- 用户栈与内核栈的入口切换由已有 `SAVE_ALL` 完成，不另建切换机制。

## RESTORE_ALL

**Pre-Condition：**

- `sp` 指向符合当前布局的有效 trapframe。
- trapframe 来自 Trap 保存现场，或由进程创建、程序加载逻辑按相同约定构造。
- trapframe 中的 `status`、`epc`、`gpr.sp` 等字段已设置为本次应恢复的状态。
- 恢复过程处于可安全操作返回现场的内核上下文中。

**Post-Condition：**

- 可恢复的通用寄存器与 trapframe 对应字段一致，x0 保持零值。
- x2 从 trapframe 第 2 个槽位恢复。
- sstatus 和 sepc 与 trapframe 中的最终返回状态一致。
- 返回 U 模式时，`sscratch` 保存对应的内核栈指针，x2 恢复为用户栈指针。
- 返回 S 模式时，`sscratch == 0`，x2 恢复为保存的内核栈指针。
- 已有 `sret` 可以从正确地址、按正确特权状态继续执行。

**Case 1：返回内核态。** 当 trapframe 的 `status` 中 SPP 为 1 时，恢复内核现场，确保 `sscratch == 0`，避免后续内核 Trap 被误判为来自用户态。

**Case 2：返回用户态。** 当 SPP 为 0 时，在恢复用户栈指针前，将当前 trapframe 起始地址加 `36 * REGBYTES` 得到的内核栈指针保存到 `sscratch`，再恢复用户现场。不能把用户栈指针写入 `sscratch`。

**Case 3：首次进入新进程。** 当 `forkrets` 或程序加载逻辑把 `sp` 指向人工构造的 trapframe 时，根据该帧恢复状态，不依赖 C 处理函数的返回值或原 Trap 入口中的临时寄存器。

**Case 4：返回现场被修改。** 当处理函数调整 `tf->epc`、系统调用返回值或其他有效字段时，采用修改后的值。本宏不自行判断指令长度，也不额外增加返回地址。

**Requirements：**

- 恢复布局和数据宽度必须与 `SAVE_ALL`、`struct trapframe` 一致。
- 最后恢复 sp，避免尚未读取的字段失去正确寻址依据。
- 用于判断 SPP、计算内核栈指针或恢复 CSR 的临时寄存器，最终也必须恢复为 trapframe 中的值。
- 不把 `cause` 和 `tval` 等诊断快照机械地写回为返回状态。
- 不擅自强制开启中断，不固定返回到 U 模式或 S 模式。
- 不无条件清零 `sscratch`，也不无条件向其写入内核栈指针；其最终值应符合返回模式。
- 需要分支标签时，使用与 `.altmacro` 配套的 `LOCAL` 等方式避免宏多次展开时符号冲突。
- 不在宏内执行 `sret`，继续使用已有 `__trapret` 的返回指令。
`````


### 中断与时钟处理（先恢复 Lab5 逻辑）

**来源：** `lab3:report/练习二interrupt_handler提示词.md；lab5:code/kern/trap/trap.c`。

`````markdown
# Lab3 练习二提示词：中断与时钟处理

[PROMPT]

**任务**：
为 Lab6 恢复 Lab5 阶段的中断与时钟处理。目标文件为 `code/kern/trap/trap.c`。本节暂不接入 Lab6 的 `sched_class_proc_tick(current)`，该更新留到 Lab6 功能模块一。

实现 `void interrupt_handler(struct trapframe *tf);`，使内核在收到 S 模式时钟中断时能够重设下一次时钟事件、累计 `ticks`、周期性输出统计信息，并在周期输出时、`current != NULL` 的条件下设置 `current->need_resched = 1`；对软件中断和其他中断完成类型区分与提示；对未知中断打印 trapframe 便于调试。

**操作要求**：
必须修改项目中的实际文件，而不是仅展示代码。
只恢复 `code/kern/trap/trap.c` 中的 `interrupt_handler()`。当前预留处标有 `//lab6 function1-2 YOUR CODE update interrupt_handler`，保留此标记不填学号，供模块一后续更新；在恢复的函数上方添加 `//lab3 function2 2412084`。

`exception_handler()` 由本汇总的 Lab5 系统调用提示词恢复。本节不得实现它，也不得添加空函数桩绕过编译错误；恢复对应函数时应在 `trap_dispatch()` 之前提供定义或匹配声明。

不得修改函数签名、`print_ticks()`、`trap_dispatch()`、`trap()`、`idt_init()`、`trapentry.S`、`struct trapframe` 或其他文件。
可补充访问 `current` 所需的 `#include <proc.h>`；不定义关机阈值，不调用 `sbi_shutdown()`。

`interrupt_handler()` 保持非 `static` 的外部链接形式。函数定义必须位于 `trap_dispatch()` 之前，或自带可见声明，避免隐式声明错误。

**输出要求**：
以工程真实代码为准，使用下列依赖、接口和行为规格完成实现。
完成后说明修改内容、关键约束的满足情况及实际验证结果。
区分单文件编译、完整构建和运行测试；由于 `exception_handler()` 尚未实现，`trap.c` 的单文件编译会在 `trap_dispatch()` 调用处因隐式声明失败（编译期错误），这不是链接期 `undefined reference`。应如实记录为受其他模块阻塞，不得添加空桩绕过。

[RELY]

## 1. 已有文件与接口

- `kern/trap/trap.c`：已包含 `idt_init`、`trap_in_kernel`、`print_trapframe`、`print_regs`、`print_ticks`、`trap_dispatch`、`trap`。
- `kern/trap/trap.h`：定义 `struct pushregs` 和 `struct trapframe`；`uintptr_t`、`intptr_t` 实际定义在 `libs/defs.h`。
- `kern/driver/clock.h`：声明时钟计数与时钟事件接口：

```c
extern volatile size_t ticks;
void clock_init(void);
void clock_set_next_event(void);
```

- `kern/driver/clock.c`：`ticks` 定义为 `volatile size_t`，初值 0；`timebase = 100000`；`clock_set_next_event()` 调用 `sbi_set_timer(get_cycles() + timebase)`。QEMU 时钟频率 10MHz，因此约每 10ms 一次时钟中断，每秒 100 次。
- `libs/riscv.h`：提供 `IRQ_*`、`CAUSE_*`、`SSTATUS_*` 等定义。
- 运行测试以当前 `tools/grade.sh`、`tools/test_lab6.c` 和注入脚本为准，不假定 Lab3 测试或对应输出仍然存在。

## 2. 已有常量和函数语义

`#define TICK_NUM 100`。`print_ticks()` 输出 `"%d ticks\n"`，参数是常量 `TICK_NUM`，所以每次都输出 `100 ticks`，不是当前 `ticks` 值；`DEBUG_GRADE` 下还会输出 `End of Test.` 并 panic。不得修改。

`ticks` 初值为 0，每收到一次时钟中断必须加 1。

`trap_dispatch()` 用 `(intptr_t)tf->cause < 0` 判断中断；因此中断发生时 `tf->cause` 的最高位是 1，低 63 位是原因码。

`clock_set_next_event()` 必须在每次时钟中断都调用，否则系统只能收到一次时钟中断。

每次周期输出后，若 `current != NULL`，设置 `current->need_resched = 1`；采用 Lab5 的既有请求规则，不在本节按时间片消耗节拍。


## 3. 需要识别的中断原因

`libs/riscv.h` 中已定义：

| 原因码 | 宏 | 建议输出 |
|---|---|---|
| 0 | `IRQ_U_SOFT` | `User software interrupt` |
| 1 | `IRQ_S_SOFT` | `Supervisor software interrupt` |
| 2 | `IRQ_H_SOFT` | `Hypervisor software interrupt` |
| 3 | `IRQ_M_SOFT` | `Machine software interrupt` |
| 4 | `IRQ_U_TIMER` | `User timer interrupt` |
| 5 | `IRQ_S_TIMER` | 按第 2 节处理 |
| 6 | `IRQ_H_TIMER` | `Hypervisor timer interrupt` |
| 7 | `IRQ_M_TIMER` | `Machine timer interrupt` |
| 8 | `IRQ_U_EXT` | `User external interrupt` |
| 9 | `IRQ_S_EXT` | `Supervisor external interrupt` |
| 10 | `IRQ_H_EXT` | `Hypervisor external interrupt` |
| 11 | `IRQ_M_EXT` | `Machine external interrupt` |
| 12 | `IRQ_COP` | `Coprocessor interrupt` |
| 13 | `IRQ_HOST` | `Host interrupt` |
| ≥14 | 未定义 | `Unknown interrupt: cause %d` + `print_trapframe(tf)` |

`IRQ_S_TIMER` 是时钟中断，按第 2 节处理。
`IRQ_S_SOFT` 是软件中断，输出 `Supervisor software interrupt`。
其他已定义的 `IRQ_*` 输出与类型对应的提示，不要 panic。
未知原因输出 `Unknown interrupt: cause %d`，其中 `%d` 为去掉最高位后的原因码，必须转成 `(int)` 以匹配 `%d`，并调用 `print_trapframe(tf)`。

## 4. 函数调用约定和上下文

`interrupt_handler` 由 `trap_dispatch` 直接调用，正常返回即可；不要执行 `sret`，不要修改 `tf->epc` 或 `tf->status`，时钟中断不应改变返回地址。

`tf` 指向栈上的有效 trapframe；未知中断时 `print_trapframe(tf)` 可安全使用。

若测试在 `clock_init()` 之前直接调用非时钟分支，仍应正确处理。因此：

- 不得在非时钟中断分支依赖 `ticks` 或时钟状态；
- 不得在本函数中做与中断类型无关的全局副作用；
- `IRQ_S_TIMER` 分支可以假定时钟已初始化，因为它只在真实时钟中断时进入。

本任务不需要动态内存分配，也不新增其他公开接口，但 `interrupt_handler` 本身必须是非 `static` 的外部符号。

[GUARANTEE]

必须实现以下 C 接口：

```c
void interrupt_handler(struct trapframe *tf);
```

交付结果必须满足：

- 函数签名不变，定义在 `code/kern/trap/trap.c` 的现有预留位置，且位于 `trap_dispatch()` 之前；
- 不实现、不声明空的 `exception_handler`；
- 对时钟中断完成重设下一次事件、`ticks` 递增、每 `TICK_NUM` 次输出，并在周期输出时为有效的当前进程设置调度请求；
- 对其他中断和未知中断按上述格式输出；
- 不修改其他函数和文件；
- 函数为非 `static` 定义，满足外部编译单元的 `extern` 引用。

[SPECIFICATION]

## interrupt_handler

**Pre-Condition**：

- `tf` 指向有效 trapframe，`tf->cause` 为 scause 快照，最高位为 1 表示中断，低 63 位为原因码。
- 时钟中断路径上，时钟已由 `clock_init()` 初始化、`sie.STIP` 已使能；其他路径可能在时钟初始化之前被测试直接调用。
- `ticks`、`TICK_NUM`、`print_ticks()`、`clock_set_next_event()` 等接口已存在；`current` 来自进程管理模块，时钟分支须允许其为空。

**Post-Condition**：

- 时钟中断：下一次时钟事件已设置；`ticks` 恰好加 1；若 `ticks` 是 `TICK_NUM` 的整数倍，输出一行统计；周期输出时若 `current != NULL` 则设置其 `need_resched`。
- 软件中断和其他已定义中断：输出对应提示并正常返回。
- 未知中断：输出原因码并打印 trapframe，正常返回。
- 不修改 `tf` 中保存的返回现场，不改变 Trap 返回地址。

**Case 1：连续时钟中断**

`ticks` 为 100、200、300 时各输出一次 `100 ticks`；继续运行，不按输出次数关机。每次时钟中断都必须重设下一次时钟事件，否则只会收到第一次中断。

**Case 2：软件中断**

`tf->cause` 最高位为 1、原因码为 1 时，输出 `Supervisor software interrupt`，`ticks` 不变。

**Case 3：未知中断**

原因码为 15 时（即使最高位为 0、直接调用 `interrupt_handler`），输出 `Unknown interrupt: cause 15`，并调用 `print_trapframe(tf)`。

**Case 4：其他已定义中断**

`IRQ_U_SOFT`、`IRQ_M_TIMER`、`IRQ_S_EXT` 等已定义原因输出对应类型提示，不关机、不 panic，正常返回。

**Requirements**：

- 必须先从 `tf->cause` 去掉最高位再 `switch`，不能直接 `switch (tf->cause)`；否则 `0x8000000000000005` 不会匹配 `IRQ_S_TIMER`。
- `ticks` 每发生一次时钟中断加 1，非时钟中断不能改动它。
- 每次时钟中断都要调用 `clock_set_next_event()`，且在返回前完成；不能只在 `ticks % TICK_NUM == 0` 时重设。
- 不引入关机次数统计，周期输出时才沿 Lab5 规则提出调度请求。
- `print_ticks()` 打印常量 `TICK_NUM`，不得改写或“修正”为打印当前 `ticks`。
- 不修改 `exception_handler`。
- 本节不调用 `sched_class_proc_tick()`，不实现 RR 或 Stride 时间片处理；Lab6 节拍接入在模块一完成。
- `cprintf("Unknown interrupt: cause %d\n", ...)` 的参数要转换为 `(int)`，避免 `-Wformat` 在 `-Werror` 下报错。

## 验证要求

- 单独编译 `obj/kern/trap/trap.o`，核对原因码最高位处理、计数、时钟事件重设及 `current == NULL` 分支。
- 若因 `exception_handler()` 等前置函数未实现而失败，记录真实依赖，不添加空桩。
- 待后续调度字段、节拍和算法实现完成后，再运行 QEMU 与当前 `make grade`；不按 Lab3 的关机次数或旧注入测试判断 Lab6 通过。
- 报告实际结果，不把本节恢复旧时钟行为等同于已经完成 Lab6 时间片调度。
`````


## Lab4 来源的提示词


### 虚拟内存页操作

**来源：** `lab4:report/功能模块一_虚拟内存页操作_提示词.md`。

`````markdown
# 功能模块一：虚拟内存页操作提示词

## [PROMPT]

**任务**：在当前 Lab6 项目中修改 `code/kern/mm/pmm.c`（相对于代码目录为 `kern/mm/pmm.c`），实现 `page_insert()` 和 `page_remove()`，完成虚拟地址到物理页映射的建立、更新和撤销，并保持页表项、物理页引用计数与 TLB 状态一致。

**操作要求**：必须修改项目中的实际文件，不能只输出代码片段。先阅读现有实现和声明，只在 `//lab4 请补充你在lab4中的代码` 对应区域补充这两个函数及必要的 `static` 辅助函数。保留原标记，并在新增实现上方添加 `//lab4 function1 2412084`。不修改现有页表框架、函数声明、测试代码及其他模块，不引入无关功能。

**输出要求**：以工程真实代码和下面三个部分为准完成修改，简要说明修改内容及验证结果。如果当前项目因其他前置或 Lab6 模块尚未完成而无法完整编译或运行，应说明实际阻塞原因，不补写其他模块，也不声称测试已经通过。

## [RELY]

代码运行于 RV64/Sv39 环境，相关声明位于 `kern/mm/pmm.h`，类型和宏定义位于 `kern/mm/memlayout.h`、`libs/riscv.h` 等现有头文件。使用前以实际代码核对，不重新定义这些接口。

**类型与状态：**

- `pde_t`、`pte_t` 为工程提供的页表项类型。
- `struct Page` 描述物理页，其中 `ref` 为引用计数；`pages[0]` 对应物理页号 `nbase`，不能直接将描述符数组下标作为物理页号。
- `boot_pgdir_va` 为启动页表的内核虚拟地址，已有页表检查代码使用该页表验证映射操作。
- 权限位包括 `PTE_V`、`PTE_U`、`PTE_R`、`PTE_W` 等，`PTE_V` 表示页表项有效；`PGSIZE` 为页大小。
- `E_NO_MEM` 由 `error.h` 提供，内存不足时返回 `-E_NO_MEM`。

**可用接口：**

```c
pte_t *get_pte(pde_t *pgdir, uintptr_t la, bool create);
pte_t pte_create(uintptr_t ppn, int type);
ppn_t page2ppn(struct Page *page);
struct Page *pte2page(pte_t pte);
int page_ref(struct Page *page);
int page_ref_inc(struct Page *page);
int page_ref_dec(struct Page *page);
void set_page_ref(struct Page *page, int val);
void tlb_invalidate(pde_t *pgdir, uintptr_t la);
```

- `get_pte(..., 1)` 查找目标页表项，必要时分配中间级页表，失败返回 `NULL`；`get_pte(..., 0)` 只查找，不分配。
- `pte_create()` 接收物理页号和权限，现有实现自动设置 `PTE_V`；`page2ppn()` 将页描述符转换为正确的物理页号。
- 仅对有效映射调用 `pte2page()`；`page_ref_inc()`、`page_ref_dec()` 返回更新后的引用计数。
- `alloc_page()`、`free_page(page)` 为已有单页分配、释放宏；映射目标物理页由调用者提供，中间页表分配由 `get_pte()` 负责。
- `tlb_invalidate()` 使指定地址的翻译失效，工程也提供 `flush_tlb()`；复用现有接口，不自行重写 TLB 操作。

## [GUARANTEE]

必须实现以下两个公开接口，签名与 `pmm.h` 一致：

```c
int page_insert(pde_t *pgdir, struct Page *page,
                uintptr_t la, uint32_t perm);
void page_remove(pde_t *pgdir, uintptr_t la);
```

已有 `page_remove_pte()` 应只读复用，不重复定义；必要的其他辅助函数限于本文件内的 `static` 函数，不增加新的公开接口。

## [SPECIFICATION]

### page_insert

**Pre-Condition：**

- 物理内存管理已经初始化，`pgdir` 指向可用的页表，`page` 是调用者提供的有效、已分配物理页描述符。
- `la` 是待映射地址，不要求页对齐；操作对象为其所在的虚拟页。`perm` 是调用者要求的权限，需兼容现有测试中的 `0`、`PTE_U | PTE_W` 等输入。

**Post-Condition：**

- 成功返回 `0`，`la` 所在页有效映射到 `page`，权限更新为本次请求的状态，引用计数与实际映射关系一致，对应 TLB 旧翻译失效。
- 无法取得所需页表项时返回 `-E_NO_MEM`，不破坏原有映射，不错误增加目标物理页的引用计数，不留下有效的半完成目标映射。

**Case 1：目标地址原来没有有效映射。** 建立到 `page` 的映射，目标物理页引用计数增加 1，并设置调用者要求的权限。

**Case 2：目标地址已经映射到同一物理页。** 更新权限，最终引用计数保持不变，不能因撤销旧映射而误释放该物理页。

**Case 3：目标地址已经映射到其他物理页。** 撤销旧映射对旧页的引用，旧页引用计数降为 0 时释放旧页；建立新映射后，目标页引用计数增加 1，旧权限不能残留。

**Case 4：所需中间页表无法分配。** 返回 `-E_NO_MEM`，不继续访问空页表项，不安装目标映射，也不释放调用者传入的物理页。

**Requirements：**

- 构造页表项时使用物理页号，不能将 `struct Page *` 或内核虚拟地址直接写入页表项。
- 正确处理同一物理页被多个地址共享的情况，不通过重置引用计数破坏其他映射。
- 映射建立、替换和权限更新完成后，保证对应 TLB 翻译失效；不能仅覆盖旧页表项而忽略引用计数和 TLB。

### page_remove

**Pre-Condition：**

- `pgdir` 指向可用页表，`la` 是待删除地址，可以不是页对齐地址，也可以没有有效映射。

**Post-Condition：**

- 删除后，`la` 所在页无有效映射；相关物理页引用计数和释放状态正确，其他地址的映射不受影响。
- 该接口无返回值，重复删除同一地址应安全且幂等。

**Case 1：对应页表不存在，或目标页表项无有效映射。** 安静返回，不分配新页表，不减少引用计数，不释放物理页。

**Case 2：存在有效映射，物理页仍被其他映射引用。** 撤销当前映射，使引用计数减少 1，但不释放该物理页；清空目标页表项并使对应 TLB 翻译失效。

**Case 3：存在有效映射，删除后物理页引用计数为 0。** 清除当前映射，释放该物理页，并保证页表和 TLB 不再保留对它的有效映射。

**Requirements：**

- 删除操作只查找已有页表项，不能为了删除而创建中间级页表。
- 仅在物理页引用计数降为 0 时释放它，不重复释放；不将目标数据页的引用计数与中间级页表页的引用计数混淆。
- 本接口不承担回收整棵页表的任务，保留现有中间级页表及其管理逻辑，兼容框架后续检查和清理。

### 验证要求

检查新建映射、同页重复映射及权限变化、替换物理页、多地址共享物理页、删除不存在的映射、重复删除和页表分配失败等路径。优先使用现有 `check_pgdir()`、`check_boot_pgdir()` 及模块测试，不改动测试以迁就实现，并如实说明已执行与尚未执行的验证。

---
`````


### 进程初始化与初始现场（仅 proc_init、copy_thread）

**来源：** `lab4:report/功能模块二_线程创建_提示词.md`。

`````markdown
# 功能模块二：线程创建提示词

## [PROMPT]

**任务**：在当前 Lab6 项目中修改 `code/kern/process/proc.c`（相对于代码目录为 `kern/process/proc.c`），仅实现 `proc_init()`、`copy_thread()`，完成 idle 线程与 init 线程的初始化及新进程首次执行现场的构造；控制块分配和进程创建流程通过 Lab5 对应接口复用。

**操作要求**：必须修改实际文件。只在 `code/kern/process/proc.c` 的前序代码缺失位置实现 `proc_init()`、`copy_thread()`，添加 `//lab4 function2 2412084`，保留原有注释。允许补充必要头文件及静态函数前置声明。`alloc_proc()`、`kernel_thread()`、`do_fork()`、`copy_mm()` 使用本汇总 Lab5 部分的规格，不在本节重复实现。`init_main()` 也由 Lab5 加载模块实现；已有 `forkret()`、栈管理、PID 与散列表辅助函数只读复用。不修改其他模块、公共接口或测试。

**输出要求**：说明初始化顺序、初始现场和实际编译结果。其他前置函数或 Lab6 模块尚未实现时记录依赖阻塞，不补空桩，不声称已完整运行通过。

## [RELY]

代码运行于 RV64/Sv39 环境，相关声明和类型位于 `kern/process/proc.h`、`kern/trap/trap.h`、`kern/mm/memlayout.h`、`kern/mm/pmm.h`、`kern/schedule/sched.h`、`kern/sync/sync.h`、`kern/mm/kmalloc.h`、`libs/error.h`、`libs/riscv.h` 等现有头文件。使用前以实际代码核对，不重新定义这些接口。

**类型与状态：**

- `struct proc_struct` 为进程控制块，字段包括 `state`、`pid`、`runs`、`kstack`、`need_resched`、`parent`、`mm`、`context`、`tf`、`pgdir`、`flags`、`name`、`list_link`、`hash_link`。
- `struct context` 保存上下文切换所需的 `ra`、`sp` 和 `s0`～`s11`，其中只有 `ra`、`sp` 需要在本模块设置，其余字段保持 `alloc_proc()` 中的清零状态。
- `struct trapframe` 由 36 个寄存器宽度组成，布局与 `trapentry.S` 的 `SAVE_ALL`／`RESTORE_ALL` 一致；本模块使用 `gpr.s0`、`gpr.s1`、`gpr.a0`、`gpr.sp`、`status`、`epc`。
- `KSTACKPAGE` 为内核栈页数（2 页），`KSTACKSIZE` 为内核栈字节大小；`bootstack` 为启动栈的起始地址，也是 `idleproc` 的内核栈。
- `proc_list` 为进程链表，`hash_list[HASH_LIST_SIZE]` 为按 PID 散列的进程桶；`nr_process`、`current`、`idleproc`、`initproc` 为本文件内的现有全局变量。
- `boot_pgdir_va` 为启动页表的内核虚拟地址，`boot_pgdir_pa` 为其物理地址；后续 `proc_run()` 会直接以 `proc->pgdir` 写入 `satp`，因此 `pgdir` 字段应保存物理基址 `boot_pgdir_pa`。
- `E_NO_MEM`、`E_NO_FREE_PROC` 由 `error.h` 提供，`MAX_PROCESS` 为进程数上限。

**可用接口：**

```c
static int get_pid(void);                       /* 分配唯一 PID */
static void hash_proc(struct proc_struct *proc);/* 插入 PID 散列桶 */
struct proc_struct *find_proc(int pid);         /* 按 PID 查找 */
static int setup_kstack(struct proc_struct *proc);   /* 分配 KSTACKPAGE 页内核栈 */
static void put_kstack(struct proc_struct *proc);    /* 释放内核栈 */
static void forkret(void);                      /* 新线程首次执行的 C 入口，内部调用 forkrets(current->tf) */
void kernel_thread_entry(void);                 /* entry.S：move a0, s1; jalr s0; jal do_exit */
void forkrets(struct trapframe *tf);            /* trapentry.S：恢复陷阱帧并 sret */
void wakeup_proc(struct proc_struct *proc);     /* 将线程置为 PROC_RUNNABLE */
char *set_proc_name(struct proc_struct *proc, const char *name);
void *kmalloc(size_t n);
void kfree(void *objp);
```

- `alloc_proc()` 使用 `kmalloc(sizeof(struct proc_struct))` 申请控制块，`kmalloc_init()` 已在 `pmm_init()` 中调用；`do_fork()` 失败时用 `kfree()` 回收控制块。
- `setup_kstack()` 成功返回 0 并设置 `proc->kstack`，失败返回 `-E_NO_MEM`；`put_kstack()` 与它配对。
- `wakeup_proc()` 使用 Lab6 已有实现：非可运行进程被唤醒时清除等待状态，并把非当前普通进程交给调度类入队；本节不重写它。
- `forkret()`、`kernel_thread_entry` 与 `forkrets` 共同完成新线程首次运行：`switch_to` 返回 `forkret` 后，经 `forkrets(current->tf)` 进入 `__trapret`，再按 `tf->epc` 跳到线程入口。
- `read_csr(sstatus)` 与 `SSTATUS_SPP`、`SSTATUS_SPIE`、`SSTATUS_SIE` 由 `libs/riscv.h` 提供；
  `local_intr_save(x)`、`local_intr_restore(x)` 由 `kern/sync/sync.h` 提供，`x` 记录进入临界区前中断是否开启。
- `schedule()`、`proc_run()`、`cpu_idle()`、`switch_to` 属于功能模块三，本模块不实现、不调用。

## [GUARANTEE]

仅实现以下两个函数，签名以当前定义为准；不增加公开接口：

```c
void proc_init(void);
static void copy_thread(struct proc_struct *proc, uintptr_t esp, struct trapframe *tf);
```

## [SPECIFICATION]

### proc_init

**Pre-Condition：**

- `pmm_init()`、`vmm_init()` 已完成，`kmalloc` 可用；`current`、`idleproc`、`initproc` 初值为 `NULL`。
- `proc_list` 与 `hash_list` 尚未初始化，需要在本函数中建立空链表。

**Post-Condition：**

- 先将 `proc_list` 与 `hash_list` 的每个桶初始化为空链表，再登记 init 线程；函数返回时链表反映已创建的进程。
- `idleproc` 存在：`pid == 0`、`state == PROC_RUNNABLE`、`kstack == (uintptr_t)bootstack`、`need_resched == 1`、`name == "idle"`、`parent == NULL`、`mm == NULL`、`tf == NULL`、`runs == 0`、`flags == 0`、`context.ra == 0`。
- `current == idleproc`，`nr_process` 已包含 idle 线程。
- `initproc` 存在且已登记：`pid == 1`、`state == PROC_RUNNABLE`、`parent == idleproc`、`mm == NULL`、`context.ra != 0`、`context.sp != 0`、`name == "init"`。

**Case 1：`alloc_proc()` 为 idleproc 失败。** 调用 `panic("cannot alloc idleproc.\n")`。

**Case 2：创建 init 线程失败（`kernel_thread()` 返回值 `<= 0`）。** 调用 `panic("create init_main failed.\n")`，不继续使用未初始化的 `initproc`。

**Case 3：正常路径。** 先用 `list_init()` 初始化 `proc_list`，并对 `hash_list` 的每个桶调用 `list_init()`；然后为 idleproc 设置上述字段、`nr_process++`、`current = idleproc`；再调用 `kernel_thread(init_main, "Hello world!!", 0)` 创建 init 线程，通过 `find_proc(pid)` 取回控制块并 `set_proc_name(initproc, "init")`。

**Requirements：**

- idleproc 只作为当前执行现场和无可用线程时的调度回退，不挂入 `proc_list` 和 `hash_list`；`initproc` 由 `do_fork()` 负责登记。
- 初始化顺序必须先建立空链表，再创建线程，否则 `hash_proc()`、`get_pid()` 会访问未初始化的链表。
- `init_main()` 由 Lab5 加载模块实现，本节仅声明并引用；不得增加简化替代实现。

### copy_thread

**Pre-Condition：**

- `proc` 已由 `alloc_proc()` 初始化并已分配内核栈；`tf` 指向调用者的陷阱帧模板；`esp` 为调用者指定的用户栈指针，`kernel_thread` 路径为 0。

**Post-Condition：**

- `proc->tf` 指向新线程内核栈顶部的陷阱帧，内容为 `*tf` 的副本；`proc->tf->gpr.sp` 为新线程首次运行时的栈指针；`proc->tf->gpr.a0 == 0`；`proc->context.ra == (uintptr_t)forkret`；`proc->context.sp == (uintptr_t)proc->tf`。
- 新线程第一次被调度时，从 `forkret` 进入，经 `forkrets(proc->tf)` 恢复陷阱帧，按 `tf->epc` 执行线程入口；`kernel_thread` 创建的线程因此进入 `kernel_thread_entry`，由 `s0`、`s1` 调用目标函数。

**Case 1：`esp == 0`（`kernel_thread` 路径）。** 令 `proc->tf->gpr.sp = (uintptr_t)proc->tf`，新线程使用内核栈顶部作为栈指针。

**Case 2：`esp != 0`（用户态 fork 路径）。** 令 `proc->tf->gpr.sp = esp`，不覆盖调用者提供的栈指针。

**Requirements：**

- 陷阱帧位置使用 `(struct trapframe *)(proc->kstack + KSTACKSIZE) - 1` 计算，不得越出内核栈，也不得覆盖内核栈中其他数据。
- `a0` 置 0 用于表达子线程的返回值；`fn` 与 `arg` 仍通过 `s0`、`s1` 传递，不能改为写入 `a0`。
- 只设置 `context.ra` 与 `context.sp`；`context` 的其他寄存器保持 `alloc_proc()` 清零后的值。
- 不修改调用者传入的 `tf` 模板本身。

### 验证要求

核对原提示词中 idle/init 的状态、PID、父子关系和上下文约束，检查创建失败分支及 trapframe 偏移。尝试编译 `obj/kern/process/proc.o`，如实记录其他前置函数尚未补齐造成的错误。待模块一和调度算法完成后，再验证首次切换及用户进程 fork，不假定当前存在 `test_lab4_process_create()`。
`````


### 进程运行与上下文切换（不含旧 schedule）

**来源：** `lab4:report/功能模块三_进程调度_提示词.md`。

`````markdown
# 功能模块三：进程调度与上下文切换提示词

## [PROMPT]

**任务**：在当前 Lab6 项目中实现内核线程的调度与上下文切换，使 `kern_init()` 结尾的 `cpu_idle()` 能够通过 `schedule()`、`proc_run()` 和 `switch_to` 把 CPU 从 `idleproc` 交给已经创建好的 `initproc`。本节仅实现 `cpu_idle()`、`proc_run()` 和 `switch_to()`；`schedule()` 使用下一节修改后的独立提示词。需要修改两个文件：

- `code/kern/process/proc.c`（相对代码目录为 `kern/process/proc.c`），在前序代码缺失处实现 `cpu_idle()`、`proc_run()`；
- `code/kern/process/switch.S`，在前序代码缺失处实现 `switch_to`。

**操作要求**：必须修改项目中的实际文件，不能只输出代码片段。先阅读现有代码和声明，只在上述函数缺失处补充代码，保留原注释并添加 `//lab4 function3 2412084`；不修改 `sched.c`，也不实现旧版 `schedule()`。不修改 `proc.h`、`sched.h`、`sync.h`、`pmm.h`、`trapentry.S`、`entry.S`，不修改功能模块一、二的实现和测试代码，不增加新的公开接口。`switch.S` 已有 `#include <riscv.h>` 时直接复用，仅在缺失时补充该头文件 以使用其中的 `STORE`、`LOAD`、`REGBYTES` 宏；其他文件按现有包含关系即可获得所需声明。

**输出要求**：以工程真实代码和下面三个部分为准完成修改，简要说明修改内容及验证结果。完成后应能通过 `make` 链接出完整内核；若因其他模块未完成而失败，应说明实际阻塞原因，不补写其他模块，也不声称未执行的测试已通过。

## [RELY]

代码运行于 RV64 / Sv39 环境。相关声明位于 `kern/process/proc.h`、`kern/schedule/sched.h`、`kern/sync/sync.h`、`kern/mm/pmm.h`、`libs/riscv.h`、`libs/list.h` 等头文件，使用前以实际代码核对，不重新定义。

**类型与状态：**

- `struct proc_struct` 的 `state` 取值为 `PROC_UNINIT`、`PROC_SLEEPING`、`PROC_RUNNABLE`、`PROC_ZOMBIE`；只有 `PROC_RUNNABLE` 可被调度。
- `struct context` 依次包含 `ra`、`sp`、`s0`～`s11`，共 14 个 `uintptr_t`；RV64 下每个字段 8 字节，偏移分别为 `0*REGBYTES`～`13*REGBYTES`。
- `current` 为当前线程的 `proc_struct *`；`idleproc` 是第 0 个内核线程，`context.ra == 0`，且**不在** `proc_list`、`hash_list` 中，其 `list_link` 未被初始化；`initproc` 是第一个真正可调度的内核线程，已由 `do_fork()` 插入 `proc_list`。
- `proc_list` 是带头节点的双向循环链表；`le2proc(le, list_link)` 把链表节点转换为 `proc_struct *`。
- `proc->pgdir` 保存页表**物理基址**（功能模块二的 `alloc_proc()` 写入 `boot_pgdir_pa`），`proc_run()` 必须直接把它编码进 `satp`，不能再套 `PADDR()`。
- `proc->runs` 记录线程被选中的次数；`need_resched` 为 `volatile bool`，表示当前线程是否需要让出 CPU。

**可用接口：**

```c
#define local_intr_save(x)  do { x = __intr_save(); } while (0)
#define local_intr_restore(x) __intr_restore(x);
read_csr(sstatus)                        /* 宏，读取 sstatus，见 libs/riscv.h */
write_csr(satp, val)                     /* 宏，写入 satp */
void flush_tlb(void);                    /* sfence.vma，见 kern/mm/pmm.h */
list_entry_t *list_next(list_entry_t *listelm);
struct proc_struct *le2proc(list_entry_t *le, list_link);
void switch_to(struct context *from, struct context *to);
```

- `local_intr_save(x)` 把进入临界区前 `sstatus.SIE` 的状态保存到 `bool x` 并关闭中断；`local_intr_restore(x)` 仅在 `x` 为真时重新开中断，因此可嵌套。`x` 必须是调用者声明的 `bool` 局部变量。
- `flush_tlb()` 是 `sfence.vma` 的封装；修改 `satp` 后应调用它，避免继续使用旧的地址翻译。
- 当前 `lsatp()` 已使用 RV64/Sv39 编码，可使用 `lsatp(proc->pgdir)`，也可参照 `enable_paging()` 直接写入 `satp`；传入页表物理基址，不再调用 `PADDR()`。
- `switch_to` 由 C 代码以 `switch_to(&from->context, &to->context)` 调用，RISC-V 调用约定下第一个参数在 `a0`、第二个在 `a1`。
- 新线程首次运行的链路已由功能模块二准备好：`copy_thread()` 设置 `context.ra = forkret`、`context.sp = proc->tf`；`switch_to` 恢复 `ra` 后返回到 `forkret()`，后者调用 `forkrets(current->tf)`，经 `__trapret` 按 `tf->epc` 跳到 `kernel_thread_entry`，再由 `s0`/`s1` 调用线程函数。

## [GUARANTEE]

必须实现以下函数，签名与头文件及现有声明一致：

```c
void cpu_idle(void);                                      /* proc.c，声明带 __attribute__((noreturn)) */
void proc_run(struct proc_struct *proc);                  /* proc.c */
void switch_to(struct context *from, struct context *to); /* switch.S */
```

不增加新的公开接口；`proc.c` 内部可按需增加 `static` 辅助函数，但本任务不需要；不修改 `sched.c`。

## [SPECIFICATION]

### cpu_idle

**Pre-Condition：**

- `proc_init()` 已完成，`current` 指向 `idleproc`，其 `need_resched` 为 1；中断已由 `intr_enable()` 打开。

**Post-Condition：**

- 函数不返回；在循环中当 `current->need_resched != 0` 时调用 `schedule()`，否则继续检查。

**Case 1：需要重调度。** 调用 `schedule()`；返回后继续循环。

**Case 2：不需要重调度。** 空转等待，不主动修改进程状态。

**Requirements：**

- 不得在循环外关闭中断；不得在 `need_resched == 0` 时调用 `schedule()`；函数必须保持 `noreturn` 语义。

### proc_run

**Pre-Condition：**

- `proc` 是有效且可运行的普通进程或 idle 进程；`proc->pgdir` 是页表物理基址；调用时 `current` 为旧线程。

**Post-Condition：**

- 若 `proc != current`，在中断关闭的临界区内完成：更新 `current = proc`、把 `proc->pgdir` 编码进 `satp` 并 `flush_tlb()`、调用 `switch_to(&prev->context, &next->context)`；退出临界区后恢复中断。若 `proc == current`，不做任何事。

**Case 1：`proc == current`。** 直接返回，不重复切换。

**Case 2：需要切换。** 先用局部变量保存 `prev = current`、`next = proc`；**必须先更新 `current = proc`，再调用 `switch_to`**，因为新线程会从 `forkret` 开始执行并读取 `current->tf`；随后写 `satp`、刷新 TLB、切换上下文。

**Requirements：**

- 使用当前已适配 Sv39 的 `lsatp()`，或与 `enable_paging()` 一致的写法：`write_csr(satp, 0x8000000000000000 | (proc->pgdir >> RISCV_PGSHIFT));`。
- 写 `satp` 后调用 `flush_tlb()`。
- `current` 的更新、`satp` 的写入和 `switch_to` 必须在同一个临界区内，不能在切换前提前开中断。
- 不调用 `schedule()`，不修改 `proc_list`，不改变线程状态。

### switch_to

**Pre-Condition：**

- `from`、`to` 分别指向有效的 `struct context`；由 C 代码正常调用，`a0 = from`、`a1 = to`。

**Post-Condition：**

- `from` 保存当前 `ra`、`sp`、`s0`～`s11`；从 `to` 恢复同样的 14 个寄存器；最后通过 `ret` 返回到 `to->ra` 指向的位置（新线程为 `forkret`，旧线程为 `proc_run` 中 `switch_to` 的返回点）。

**Requirements：**

- 文件需包含 `#include <riscv.h>`，使用 `STORE`、`LOAD`、`REGBYTES` 宏；RV64 下 `REGBYTES == 8`。
- 保存时以 `a0` 为基址，恢复时以 `a1` 为基址；偏移必须与 `struct context` 顺序一致：`ra=0`、`sp=1`、`s0=2`、…、`s11=13`。
- 只保存/恢复 `ra`、`sp`、`s0`～`s11`；调用者保存寄存器由编译器在调用点处理，不需要保存。
- 不做调度判断，不读写 `proc_struct`，不修改 `current`。
- 恢复完全部寄存器后再 `ret`；不能提前覆盖作为基址的 `a1`。

### 验证要求

在 `code` 目录尝试编译 `obj/kern/process/proc.o`、`obj/kern/process/switch.o`。检查 `current` 更新顺序、satp 编码、TLB 刷新和寄存器偏移。待其他前置代码、模块一及 RR 完成后，再验证 idle 到 init 的首次切换和用户态执行链；不以旧 Lab4 的 Hello world 输出作为唯一验收依据。
`````


### schedule()：使用 Lab6 调度类的修改版

**来源：** `当前 report/report.md → 为 schedule() 更新的提示词`。

`````markdown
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
`````


## Lab5 来源的提示词


### 用户态系统调用与页表打印

**来源：** `lab5:report/功能模块一_用户态系统调用_提示词.md`。

`````markdown
# 功能模块一：用户态系统调用提示词

[PROMPT]

**任务：**

在当前 RISC-V ucore Lab6 项目中实现用户态系统调用功能，修改以下实际文件：

- `D:/OS_lab/OS_lab/code/kern/trap/trap.c`
- `D:/OS_lab/OS_lab/code/kern/syscall/syscall.c`
- `D:/OS_lab/OS_lab/code/kern/mm/pmm.c`：仅补齐 `print_pgdir()` 及内部辅助函数。
- `D:/OS_lab/OS_lab/code/user/libs/syscall.c`：仅修复内部系统调用封装及对应调用点。

完成 `exception_handler()`、`syscall()` 及九个 `sys_*()` 包装函数，建立“用户态 ecall → 异常处理 → 系统调用分发 → 内核服务 → 返回值写回”的调用链。

**操作要求：**

必须修改项目中的实际文件，不能只展示代码。

先阅读当前代码和依赖定义，在 `trap.c`、内核 `syscall.c` 的 `//lab5 请补充你在lab5中的代码` 区域实现本模块，保留原标记并添加 `//lab5 function1 2412084`；页表打印和用户态封装修复按下述范围补充。

允许在上述文件中补充必要的头文件和函数声明。当前 `syscalls[]` 已提供，执行时核对其与新增定义的位置，必须在分发表前添加匹配的 `static` 函数声明，确保初始化分发表时相关函数已经声明。保留已实现的正确逻辑，新增依赖代码用 `lab5 function1 2412084` 注释说明用途。

保留已有系统调用编号、分发表结构及公共接口，尤其保留 Lab6 的 `sys_gettime()`、`sys_lab6_set_priority()` 及其表项；用户态同名新增包装也须适配固定五参数入口，未使用槽位补零，仅按上述范围修复用户态封装和页表打印依赖，不修改其他实验模块、Makefile 或测试代码。

不实现或覆盖模块二、三、四中的 `do_*()` 函数，不通过空函数绕过缺失依赖。本任务不实现 COW 或页故障处理。

**输出要求：**

完成后说明修改位置、寄存器传参关系、分发表检查方式、各包装函数对应的内核接口及实际验证结果。

区分单文件编译、完整链接和运行测试。依赖尚未实现导致的警告、错误或无法执行的测试，应如实说明，不将预计结果写成测试通过。

[RELY]

## 1. 当前框架与数据结构

以实际文件为准核对：

- `kern/trap/trap.c`、`kern/trap/trap.h`
- `kern/syscall/syscall.c`、`kern/syscall/syscall.h`
- `kern/process/proc.h`
- `kern/mm/pmm.h`、`kern/mm/vmm.h`
- `libs/unistd.h`、`libs/error.h`、`libs/riscv.h`
- `user/libs/syscall.c`

`current` 指向当前进程，`current->tf` 指向当前系统调用使用的 trapframe。

trapframe 的通用寄存器通过 `tf->gpr` 访问；异常返回地址为 `tf->epc`，异常原因为 `tf->cause`。

## 2. 用户态调用约定

当前工程使用：

- `a0`：系统调用号；
- `a1`～`a5`：最多五个参数；
- 返回时的 `a0`：系统调用返回值。

不能套用其他系统以 `a7` 保存系统调用号的约定。

`ecall` 指令长度固定为 4 字节。处理 `CAUSE_USER_ECALL` 时，必须在调用 `syscall()` 前将保存的 `epc` 增加 4，使复制进程现场及异常返回均采用下一条指令的地址。

`uint64_t arg[5]` 保存原始参数。指针参数应通过 `uintptr_t` 转换，避免截断 RV64 地址。

## 3. 已有进程管理接口

```c
int do_exit(int error_code);
int do_fork(uint32_t clone_flags, uintptr_t stack,
            struct trapframe *tf);
int do_wait(int pid, int *code_store);
int do_execve(const char *name, size_t len,
              unsigned char *binary, size_t size);
int do_yield(void);
int do_kill(int pid);
```

这些接口由其他功能模块负责实现，本模块负责正确调用并传递返回值。

辅助接口包括：

- `cputchar()`：输出字符；
- `print_trapframe()`：打印异常现场；
- `panic()`：报告无法继续处理的异常；
- `user_mem_check()`：依据地址空间和读写要求检查内存范围。

## 4. 参数检查的职责

系统调用包装函数不直接解引用用户指针。

`sys_wait()` 将用户退出码存储地址传给 `do_wait()`；由实际执行写入的进程管理层验证地址可写，并处理允许的空指针语义。

`sys_exec()` 将名称、长度、程序镜像地址和大小传给 `do_execve()`；由实际读取或复制这些数据的执行层完成范围、访问权限及长度检查。

检查下层实现是否具备这些验证；尚未实现时，将其列为模块间接口要求。不能因为当前下层未完成，就越界补写其他模块或声称用户指针安全性已经验证。

不得将本框架的 exec 接口改成文件路径、argv 形式，也不得拒绝框架合法的内核发起程序加载路径。

## 5. 页表打印依赖

当前内核 `pmm.h` 声明了：

```c
void print_pgdir(void);
```

但当前内核代码尚未提供其定义；用户库中的同名函数不是内核实现，不能拿来链接内核。

执行任务时重新核对：

- 如果已有真实内核实现，核对其适用于当前 Sv39 页表后复用。
- 如果仍只有声明，在 `kern/mm/pmm.c` 中实现 `print_pgdir()` 及必要的内部辅助函数。读取当前 `satp`，正确屏蔽 MODE、ASID 并提取根页表物理地址，结合当前 `KADDR()` 和页表宏只读遍历活动页表。
- `sys_pgdir()` 必须调用真实打印接口并返回 0，不再允许以 `-E_UNIMP` 作为完成结果。

不得添加空的 `print_pgdir()`，不得在未打印任何内容时返回成功。

## 6. 用户态封装依赖修复

当前用户库使用 `lw` 读取调用号和参数，会截断 RV64 指针；可变参数循环无条件读取五项，而多个调用点没有提供五个参数。必须修复参数宽度和缺失参数读取问题，并检查返回值宽度及内联汇编约束。

内部封装改为“调用号 + 五个寄存器宽度参数”的固定参数接口，各公开包装函数为未使用参数补零，指针经 `uintptr_t` 转换。保持用户库公开函数签名不变。以寄存器宽度的有符号变量接收返回值，最后转换为 `int`。

使用绑定寄存器变量和正确的输入输出约束传递 `a0`～`a5`；`a0` 既是调用号输入也是返回值输出，其他实际改写的寄存器必须准确建模，并保留必要的 `memory` clobber。禁止向窄对象写入宽值，禁止继续读取未提供的可变参数。

[GUARANTEE]

必须实现下列接口，保持签名一致：

```c
void exception_handler(struct trapframe *tf);
void syscall(void);

static int sys_exit(uint64_t arg[]);
static int sys_fork(uint64_t arg[]);
static int sys_wait(uint64_t arg[]);
static int sys_exec(uint64_t arg[]);
static int sys_yield(uint64_t arg[]);
static int sys_kill(uint64_t arg[]);
static int sys_getpid(uint64_t arg[]);
static int sys_putc(uint64_t arg[]);
static int sys_pgdir(uint64_t arg[]);
```

交付结果必须满足：

- 用户态系统调用能够进入正确的分发入口。
- 系统调用号经过完整范围检查，分发表空槽不会被调用。
- 参数顺序、宽度和类型与当前用户态约定及内核接口一致。
- 正常返回的系统调用结果写回当前调用现场的 `a0`。
- 负错误码写回 RV64 寄存器时保持正确的有符号扩展。
- 包装函数不重复实现进程管理、调度或资源回收。
- 页表查看输出活动页表的真实映射；用户态封装不存在宽度不匹配的写入或缺失可变参数读取。

[SPECIFICATION]

## 1. exception_handler

**Pre-Condition：**

- `tf` 指向有效的异常现场。
- 已有 Trap 入口完成寄存器保存。
- 对于用户态系统调用，`current` 和 `current->tf` 有效，且 `current->tf` 对应本次现场。

**Post-Condition：**

- 遇到 `CAUSE_USER_ECALL` 时，先执行 `tf->epc += 4`，再调用 `syscall()`。
- 系统调用正常返回后，保留修改后的 trapframe，交给已有异常返回流程。
- 不在本函数内执行 `sret`，不再次增加系统调用返回地址。

**Case 1：用户态系统调用。**

识别 `CAUSE_USER_ECALL`，更新返回地址并转交系统调用分发。

**Case 2：其他异常。**

当前任务不实现其他异常的业务处理。若已有有效处理分支，则保留；若框架没有提供处理逻辑，则打印异常现场并通过 `panic()` 明确终止，不能静默返回并反复触发同一异常。

**Requirements：**

- 不将所有异常统一当成系统调用。
- 不将未知异常直接跳过。
- 不修改 `interrupt_handler()`、`trap()`、`SAVE_ALL` 或 `RESTORE_ALL`。

## 2. syscall

**Pre-Condition：**

- `current != NULL` 且 `current->tf != NULL`。
- trapframe 中保存本次调用号及参数。
- 对应的 ecall 返回地址已由异常处理函数推进。

**Post-Condition：**

- 合法且已注册的调用恰好执行一次。
- 调用结果写入本次 trapframe 的 `gpr.a0`。
- 非法编号或分发表空槽返回 `-E_INVAL`，不访问越界内存，不调用空函数指针。
- 不修改无关的通用寄存器或再次调整 `epc`。

**Case 1：有效调用号。**

使用完整寄存器宽度读取 `a0`，确认其小于 `NUM_SYSCALLS` 且表项非空，再提取 `a1`～`a5` 组成参数数组并调用对应函数。

**Case 2：越界调用号。**

包括过大的编号和以负数位模式传入的编号，均安全返回错误。不得先截断为 `int`，使高位非零的非法编号变成有效编号。

**Case 3：编号位于数组范围内但未注册。**

检查表项是否为空，安全返回错误。

**Case 4：系统调用改变执行状态。**

`do_wait()` 等函数可能阻塞并在稍后恢复；正常返回时仍应向原调用现场写回结果。`do_execve()` 可能更新该现场的入口地址和用户栈，分发器不得用旧快照覆盖这些修改。

`do_exit()` 成功时通常不再返回，不要求强行执行返回值写回。

**Requirements：**

- 可用断言检查内核内部的 `current`、`tf` 前提。
- 在调用前保存本次 trapframe 指针。
- 先完成编号和空表项检查，再调用分发表。
- 将 `int` 返回值按有符号值扩展到寄存器宽度。
- 保留现有分发表中的系统调用编号，不新增无关调用。

## 3. sys_* 包装函数

**Pre-Condition：**

`arg` 指向按 `a1`～`a5` 顺序提取的五个参数，当前进程及调用现场有效。

**Post-Condition：**

各函数按下表转换参数并调用对应接口，不添加与接口语义无关的状态修改。

| 函数 | 参数与行为 |
| --- | --- |
| `sys_exit` | 将 `arg[0]` 转为退出码，调用 `do_exit()`。 |
| `sys_fork` | 调用 `do_fork(0, current->tf->gpr.sp, current->tf)`，使用保存的用户栈指针，不能使用内核当前 sp。 |
| `sys_wait` | 将 `arg[0]` 转为 PID，将 `arg[1]` 经 `uintptr_t` 转为 `int *`，调用 `do_wait()`。 |
| `sys_exec` | 按名称指针、名称长度、镜像指针、镜像大小的顺序，将 `arg[0]`～`arg[3]` 传给 `do_execve()`。 |
| `sys_yield` | 调用 `do_yield()`，不在包装层直接实现调度。 |
| `sys_kill` | 将 `arg[0]` 转为 PID，调用 `do_kill()`。 |
| `sys_getpid` | 返回 `current->pid`。 |
| `sys_putc` | 将 `arg[0]` 转为字符输出接口所需类型，调用 `cputchar()`，完成后返回 0。 |
| `sys_pgdir` | 调用真实的内核 `print_pgdir()`，完成后返回 0。 |

**Requirements：**

- 原样传递下层函数返回的成功值或负错误码。
- 无参数调用不读取无关参数。
- 不在包装层直接读取或写入用户指针指向的数据。
- 不自行更新进程树、释放页面、修改引用计数或切换页表。
- `sys_getpid()`、`sys_putc()` 等简单调用也必须经过统一分发入口返回结果。

## 4. 页表打印与用户态封装的补充规格

**Pre-Condition：** Sv39 分页及内核直接映射已建立，当前页表由内核管理，遍历期间不会被并发修改。

**Post-Condition：** 页表打印输出真实的映射级别、虚拟地址范围、物理地址及权限，不分配或释放页面，不修改页表、引用计数或进程状态。用户态封装完整传递参数和返回值，并保持原有 ABI。

**Requirements：**

- 按 Sv39 三级、每级 512 项遍历；先检查有效位，再根据 R/W/X 区分叶子与非叶子。支持 1 GiB、2 MiB 和 4 KiB 叶子，不得将大页叶子当成下级页表解引用。
- 输出正常叶子映射前，必须验证其物理地址按当前级别的页面大小对齐。根据 `level` 计算 `size = (uintptr_t)1 << (PGSHIFT + 9 * level)`，检查 `(pa & (size - 1)) == 0`；level 2 的 1 GiB 叶子要求低 30 位为零，level 1 的 2 MiB 叶子要求低 21 位为零。未对齐时输出包含级别、虚拟地址、物理地址和所需对齐大小的诊断，跳过该表项并继续遍历，不输出普通有效映射、不进入下级递归，也不修改原表项。
- 正确处理高半区虚拟地址的符号扩展及最高地址区间的溢出，可以输出起始地址和长度。权限来自真实表项，打印参数类型与格式符一致。
- 核对物理地址范围后再进行地址转换。异常表项或不支持的分页模式应明确诊断，不能越界读取或递归到数据页；不得照搬当前文件中面向旧架构的两级页表辅助逻辑。
- 零参数、少参数和完整五参数调用都显式提供五个槽位。返回值接收宽度与汇编输出一致，负错误码保持符号，所有实际改写的寄存器均反映在汇编约束中。
`````


### 创建加载第一个用户进程及等待

**来源：** `lab5:report/功能模块二_创建加载第一个用户进程_提示词.md`。

`````markdown
# 功能模块二：创建加载第一个用户进程提示词

[PROMPT]

**任务：**

在当前 RISC-V ucore Lab6 工程的 `D:/OS_lab/OS_lab/code/kern/process/proc.c` 中，实现或更新 `init_main()`、`alloc_proc()`、`kernel_thread()`、`do_wait()`、`user_main()`、`kernel_execve()`、`do_execve()` 和 `load_icode()`，完成从内核线程到第一个用户程序的启动、装载、执行和等待链路。

本轮同时允许在 `D:/OS_lab/OS_lab/code/kern/mm/pmm.c` 中修复本模块清理路径依赖的 `exit_range()`，仅调整中间页表回收逻辑及必要的内部辅助函数，保持公开接口不变。为完成 `init_main()` 的真实内存回收验证，还允许在 `D:/OS_lab/OS_lab/code/kern/mm/kmalloc.c` 和 `kmalloc.h` 中补齐存活分配量与 SLOB 持有页数统计及对应查询接口，不改变既有分配/释放语义。

**操作要求：**

明确执行本提示词时，必须修改实际文件。先核对工程现有定义，在 `proc.c` 的前序函数缺失位置实现本模块，保留已有注释并添加 `//lab5 function2 2412084`；`alloc_proc()` 当前位于 `//lab6 function1-1 YOUR CODE update alloc_proc`，保留该 Lab6 标记供模块一后续更新，本节仅恢复 Lab5 规格。允许在本文件增加必要的头文件、前置声明和 `static` 辅助函数，不重复定义已有接口。

对于已填写的本模块代码，在原位置保留正确部分并修正；上述限定的 `exit_range()` 依赖修复不受补码区域限制，使用 `lab5 function2 2412084` 注释说明原因，不改动其他内存管理功能。

`proc_init()`、`copy_thread()`、`proc_run()` 等已作为前置代码补齐，应核对并复用。`do_fork()`、`copy_mm()`、`dup_mmap()`、`copy_range()` 属于模块三；`do_exit()`、`do_yield()`、`do_kill()` 属于模块四，不在本任务实现或覆盖。不修改模块一、汇编入口、既有公共接口签名、Makefile 或现有测试；分配器统计所需的查询接口除外。不通过空函数绕过依赖缺失。

**输出要求：**

说明八个函数的实现位置、启动调用链、用户态返回路径、ELF 与栈布局、失败清理及 wait/exit 回收分工。明确列出其他模块需满足的接口约定。资源回收验证必须说明所依据的分配器统计真实语义，并考虑 SLOB 缓存页；不得以恒真指标或删除断言代替。区分静态检查、目标文件编译、完整链接和运行验证，未实际执行的测试不能写成通过。

[RELY]

## 1. 当前框架与接口

先读取 `kern/process/proc.c`、`proc.h`、`entry.S`、`kern/trap/trapentry.S`、`trap.h`、`kern/mm/pmm.h`、`vmm.h`、`vmm.c`、`memlayout.h`、`kern/mm/kmalloc.h`、`kern/schedule/sched.c`、`libs/elf.h`、`riscv.h`、`error.h`，以及用户启动代码和 `tools/grade.sh`。

- `proc_struct` 包含状态、PID、运行次数、内核栈、调度标志、父进程、mm、context、tf、页表物理地址、flags、name、管理链表、exit_code、wait_state 及 cptr/yptr/optr。
- `proc_list`、`hash_list`、`idleproc`、`initproc`、`current`、`nr_process` 已由框架管理。
- 已有 `set_links()` / `remove_links()` 同时维护亲属关系、全局链表和进程计数，不要重复增减计数；`hash_proc()` / `unhash_proc()` 维护 PID 散列表。
- 可复用 `set_proc_name()`、`find_proc()`、`setup_pgdir()`、`put_pgdir()`、`put_kstack()`、`wakeup_proc()`、`schedule()` 和中断保护接口。
- `kmalloc()` / `kfree()` 管理 PCB 等内核对象；`kallocated()` 和 `nr_free_pages()` 必须按真实分配器实现核对后使用。当前 `slob_allocated()` 可能固定返回 0，SLOB 也可能长期保留已释放对象所在的 arena 页，不能把这些指标直接当作可靠的泄漏判据。

## 2. 首次运行与异常返回约定

`kernel_thread_entry` 从 s0 取得线程函数、从 s1 取得参数，调用函数并将返回值交给 `do_exit()`。

已有 `copy_thread()` 在新线程内核栈中保存 trapframe，并把 context 设置为从 `forkret` 开始执行；`forkret → forkrets → __trapret` 最终执行 `RESTORE_ALL` 和 `sret`。

`forkrets(struct trapframe *tf)` 将 sp 设置为传入的帧地址。当前 `RESTORE_ALL` 根据保存的 SPP 区分返回模式：用户态返回时设置后续 Trap 所需的内核栈指针，内核态返回时使 `sscratch` 为零。

当前模块一只处理 `CAUSE_USER_ECALL`。不能直接在 S 模式执行 `ecall` 并假定它产生用户态系统调用，也不能为此修改模块一。`kernel_execve()` 可以在内核中调用 `do_execve()`，成功后明确通过 `forkrets(current->tf)` 进入已有返回路径；只有装载失败且旧执行环境仍有效时才返回错误。若采用其他桥接方式，必须说明与现有异常处理约定的兼容性。

## 3. 用户程序来源

现有 `KERNEL_EXECVE` / `KERNEL_EXECVE2` 宏使用链接器生成的用户镜像符号，程序格式为当前工程的 ELF64。保留这些宏的输出及符号约定。

`user_main()` 支持 Makefile 提供的 `TEST`、`TESTSTART`、`TESTSIZE`，测试模式通过 `KERNEL_EXECVE2` 选择程序，普通模式默认使用 `KERNEL_EXECVE(hello)`。`_size` 链接符号表示大小值，应按现有宏转换，不能当作指向长度变量的地址去解引用。

## 4. 地址空间与内存接口

使用 `mm_create()`、`mm_map()`、`exit_mmap()`、`mm_destroy()`、`mm_count_inc/dec()`、`setup_pgdir()`、`put_pgdir()`、`pgdir_alloc_page()`、`page2kva()` 等真实接口。区分 VMA 元数据、页表页、数据页和 mm 引用计数的回收责任。

`setup_pgdir()` 复制启动页表，保留内核映射。`current->pgdir` 存放页表物理地址；当前 `lsatp()` 已采用 RV64 Sv39 编码，切换后使用现有 TLB 刷新接口，不能使用旧的 Sv32 编码。写入可执行代码后，在进入用户态前执行必要的 `fence.i`。

`USTACKTOP`、`USTACKSIZE`、`USTACKPAGE`、`PGSIZE`、`USER_ACCESS`、`PTE_U/R/W/X/V`、`VM_READ/WRITE/EXEC/STACK` 以当前头文件为准。`user_mem_check()` 对 `mm == NULL` 的情况使用内核地址范围检查；对用户栈写入会拒绝栈底保护页。

`exit_mmap()` 要求 mm 引用计数为零，先撤销所有 VMA 的用户映射，再逐个范围回收中间页表；根页表及 mm 元数据仍需按已有接口清理。当前 `exit_range()` 对上级页表的释放判断存在缺陷，本轮须按下述补充规格修复，不得重复释放共享内核映射。其他框架缺陷单独报告。

当前 `mm_map()` 仅用 `find_vma(mm, start)` 作部分重叠判断，插入时仍可能触发 `check_vma_overlap()` 断言。装载器不能依赖它拒绝所有损坏布局；应预检查各段的按页对齐区间及完整栈 VMA，避免把用户可控布局错误转成内核断言。`mm_map()` 还可能返回 `-E_NO_MEM`，不能把所有失败统一改写为 `-E_INVAL`。

[GUARANTEE]

实现以下接口，保持公开签名不变：

```c
static int init_main(void *arg);
static struct proc_struct *alloc_proc(void);
int kernel_thread(int (*fn)(void *), void *arg, uint32_t clone_flags);
int do_wait(int pid, int *code_store);
static int user_main(void *arg);
static int kernel_execve(const char *name, unsigned char *binary, size_t size);
int do_execve(const char *name, size_t len, unsigned char *binary, size_t size);
static int load_icode(unsigned char *binary, size_t size);
```

交付代码应保证：PCB 初始状态完整；内核线程现场符合入口约定；成功装载后进入正确用户入口；失败路径不会使用已释放地址空间或泄漏部分分配资源；等待只回收符合条件的子进程一次。完整运行依赖模块三和模块四的实际实现，不以占位函数替代。

[SPECIFICATION]

## 1. alloc_proc 与 kernel_thread

**Pre-Condition：** 内存分配及启动页表已初始化；线程入口和参数由内核提供。

**Post-Condition：** `alloc_proc()` 失败返回 `NULL`；成功返回安全初始化的 PCB。`kernel_thread()` 返回新线程 PID 或原样传递负错误码。

**Requirements：**

- 本节仅初始化 Lab5 原有字段（Lab6 新增 `rq`、`run_link`、`time_slice`、`lab6_run_pool`、`lab6_stride`、`lab6_priority` 的专项初始化留到模块一）：状态 `PROC_UNINIT`、PID -1、运行次数 0、空 mm/tf/parent、启动页表物理地址、清零 context/name/flags/退出码/等待状态及亲属指针，链表节点处于明确的未挂接状态。
- 临时 trapframe 先清零；s0 保存函数、s1 保存参数，epc 指向 `kernel_thread_entry`，SPP 置位、SPIE 置位、SIE 清零，不能在恢复现场过程中提前打开中断。
- 调用 `do_fork(clone_flags | CLONE_VM, 0, &tf)`，由现有 `copy_thread()` 安置现场。不自行分配第二套内核栈或重复挂接进程。

## 2. init_main 与 user_main

**Pre-Condition：** `proc_init()` 已建立 idle/init，模块三支持内核线程创建。

**Post-Condition：** 创建承载用户程序的过渡线程；init 等待并回收其子进程，直至没有可等待的子进程。

**Requirements：**

- 检查创建失败；保留测试宏选择与默认 hello 路径。成功的 `kernel_execve()` 不应返回旧 `user_main()`，意外返回应明确报告。
- `init_main()` 使用 `do_wait(0, NULL)` 循环收束子进程，并对非预期错误作出明确处理。
- 核对 `grade.sh` 的退出及内存检查输出要求；只有完成实际结构和资源检查后，才能输出 `all user-mode processes have quit.`、`init check memory pass.` 等成功信息。
- 检查当前只剩 idle/init、init 无子进程，结合创建用户线程之前的资源基线验证回收。init 是收养孤儿的特殊进程，不能直接返回并经 `kernel_thread_entry` 退出；完成后保留在调度循环中。
- 内存回收检查不得依赖恒真或受缓存影响的指标。先核对 `kmalloc.c` 中 `kallocated()` / `slob_allocated()` 的真实实现与 SLOB 的页持有语义：若 `slob_allocated()` 只是固定返回 0 的占位，应为分配器补充真实存活分配量（小对象 arena 存活单元与存活大块页）和 SLOB 持有页数统计，并提供查询接口；`init_main()` 保留子进程链表和进程数检查，使用真实存活量前后比较，并将空闲页减少量与 SLOB 持有页增加量核对，只有剩余差值才视为真实页泄漏。不能保留恒真比较、不能把 SLOB 缓存页造成的正常差异误报为泄漏，也不能删除断言后直接输出成功信息。

## 3. kernel_execve 与 do_execve

**Pre-Condition：** 当前进程及 tf 有效。启动时镜像来自内核嵌入符号；用户请求中的指针不可信。

**Post-Condition：** 成功时当前进程使用新地址空间和用户现场；用户态 exec 经原 Trap 返回路径继续，内核启动 exec 明确进入 `forkrets`。失败时错误与清理行为一致。

**Requirements：**

- 检查名称长度、地址范围、镜像大小及加法溢出；在回收旧 mm 前，把进程名保存到已清零、可容纳终止符的内核缓冲区，再设置进程名，避免 `set_proc_name()` 固定长度读取越界。
- 使用 `user_mem_check()` 等核对用户来源数据的读权限。内核启动路径必须兼容 `mm == NULL` 和嵌入镜像；不得无条件把合法内核地址当成非法用户地址。
- 若镜像数据位于旧用户地址空间，在销毁旧映射前保存到可独立存活的内核缓冲区，检查分配失败并负责释放。不要将任意大小镜像直接交给有大小限制的 `kmalloc()`；必要时按实际接口分配连续物理页，记录页数以便回收。
- 处理旧 mm 时，先切回 `boot_pgdir_pa` 并刷新 TLB，再减少 mm 引用计数；最后引用释放时依次清理映射、根页表和元数据。清除当前旧 mm 引用并设置一致的页表状态，再调用 `load_icode()`。
- 参数检查失败且旧映像尚未拆除时返回负错误码。旧映像已拆除后若装载失败，清理资源并通过 `do_exit()` 终止当前进程，不能返回已失效的用户 epc。不在本模块实现 `do_exit()`。
- 内核启动路径调用 `do_execve()` 成功后关闭中断，再通过真实有效的 `current->tf` 进入 `forkrets`；禁止仅返回 0 而继续执行旧内核线程。避免生成会与活动 C 栈相互覆盖的 trapframe。

## 4. load_icode

**Pre-Condition：** 旧 mm 已按约定解除，镜像缓冲区在整个装载期间可读且不会被清理；当前 tf 可用于构造新现场。

**Post-Condition：** 成功返回 0，新 mm 引用计数、`current->mm`、`current->pgdir`、satp 和 tf 一致；失败返回负错误码并回收部分构造的全部资源。

**Requirements：**

- 在读取前验证 ELF 头大小、魔数、当前 RV64 支持的格式、程序头条目大小及表范围。使用减法边界检查等方式防止 `offset + size` 或表大小运算溢出。
- 对每个可装载段检查 `p_filesz <= p_memsz`、文件范围、用户地址范围和入口有效性；处理零长度段，拒绝不支持的布局并完整清理，不静默加载损坏镜像。
- 在建立任何段或栈 VMA 前完成布局预检查：计算所有非空 PT_LOAD 的按页对齐区间，按区间交叠规则检查任意两段，以及各段与完整用户栈 VMA 的冲突，不依赖程序头按虚拟地址排序。未实现合法同页共享合并时，明确拒绝同页相邻或重叠布局并返回 `-E_INVAL`，不得触发内核断言。检查范围和取整运算不溢出，不为预检查新增无上界的内核栈数组。
- 对每处 `mm_map()` 调用保存其返回值，失败后按原值返回并执行清理；VMA 分配失败保留 `-E_NO_MEM`，布局错误保留 `-E_INVAL`。其他分配失败也不得被后续默认错误码覆盖。
- 根据段属性建立 VMA 和 PTE 权限，包含 `PTE_U`，可写映射必须满足 Sv39 权限编码要求。按页处理未对齐段起点、首尾部分页与 BSS，分配后明确清零，准确复制文件字节，不让相邻段内容被错误清零覆盖。
- 用物理页的内核映射写入代码和数据，不依赖尚未启用的新用户页表。对重叠段或同页相邻段，依据 `mm_map()` 真实约束正确处理或明确拒绝，不重复分配覆盖已加载页面。
- 建立 `[USTACKTOP - USTACKSIZE, USTACKTOP)` 的栈 VMA，带 `VM_STACK`，栈底保护页不映射。当前没有按需缺页处理，不可把用户实际可用栈页的分配寄托于尚不存在的页故障逻辑；按本实验栈布局预先映射可用页并清零。
- 构造用户 trapframe：通用寄存器清零，epc 为 ELF 入口，sp 为符合对齐要求的用户栈顶，SPP 清零、SPIE 置位、SIE 清零，保留内核访问用户内存所需的 SUM 等合理状态。不要把用户程序恢复为 S 模式。
- 在所有构造步骤成功后再发布当前进程的新 mm 和用户现场，安装页表、刷新 TLB 并同步指令缓存。失败时按分配的逆序回收，区分 mm 引用、数据页、中间页表、根页表及 VMA 元数据。

## 5. do_wait 与模块四的共同约定

**Pre-Condition：** 当前进程有效，亲属关系由模块三正确建立；模块四按下面约定发布退出状态并唤醒等待者。

**Post-Condition：** 成功返回 0，指定或任意一个僵尸子进程已回收，非空 `code_store` 获得退出码；不存在匹配子进程时返回 `-E_BAD_PROC`。

**Case 1：已存在僵尸子进程。** 验证可写结果地址后读取退出码，移除 PID 散列、进程链表及亲属关系，回收内核栈和 PCB，避免重复增减 `nr_process`。

**Case 2：存在匹配子进程但尚未退出。** 在中断保护下完成查找、设置 `PROC_SLEEPING` 和 `WT_CHILD`，进入调度；唤醒后重新扫描，不能假定唤醒必然意味着目标子进程已经退出。按既有临界区约定恢复中断。

**Case 3：没有匹配子进程。** `pid == 0` 查找任意子进程，正 PID 查找指定且父进程为 current 的进程；负 PID、非子进程或不存在的 PID 返回 `-E_BAD_PROC`，不得等待无关进程。

**Case 4：错误指针或等待期间被终止。** 非空退出码地址需检查 `sizeof(int)` 范围可写，非法时返回 `-E_INVAL`，不提前消费僵尸。允许 `NULL`。睡眠后重新检查 `PF_EXITING`，按框架约定调用 `do_exit(-E_KILLED)`。

**回收责任约定：** `do_exit()` 解除 mm 引用、按引用计数释放地址空间、设置 exit_code 和 `PROC_ZOMBIE`，将孤儿交给 init，并唤醒等待相关子进程的父进程。它不能释放当前仍在使用的内核栈和 PCB。`do_wait()` 负责这些对象的最终回收，不再次释放退出方已处理的 mm。`wakeup_proc()` 已负责清除等待状态，复用其逻辑。

## 6. exit_range 依赖修复

**Pre-Condition：** 范围按页对齐且符合 USER_ACCESS；调用者已撤销相应数据页映射，或正在清理部分构造失败的用户页表。不存在并发页表修改。

**Post-Condition：** 只回收能够确认完全为空的中间页表，不释放根页表、数据页、范围外仍在使用的下级表或共享内核映射；清除已释放表对应的父表项，重复清理安全。

**Requirements：**

- 对目标范围涉及的最低级页表，扫描全部 512 项确认无有效映射后才释放，并清空相应父表项。不能仅依据目标子区间没有映射就释放整个下级表。
- 在考虑回收其上一级页表时，必须检查该表全部 512 个子项；只在所有有效子项均已清除后释放，并清空根页表中的对应项。范围外的子表即使自身为空，只要尚未回收，就必须保留其父表，不能丢失该子表的地址。
- 无效子项表示不存在子表，不应直接把“上级表可以释放”的判断置为假。处理“仅分配了上级表，下级分配失败”的场景，避免部分构造失败后泄漏。
- 复用现有物理地址转换和释放接口，区分叶子与非叶子；不将上层大页叶子当作页表解引用。不新增数据页回收逻辑，不绕过正常引用计数，不改变根页表由 `put_pgdir()` 回收的责任。
`````


### 复制用户进程（普通复制，不含 COW）

**来源：** `lab5:report/功能模块三_复制用户进程_提示词.md`。

`````markdown
# 功能模块三：复制用户进程提示词

[PROMPT]

**任务：**

在当前 RISC-V ucore Lab6 工程中实现进程复制功能，修改以下实际文件：

- `code/kern/process/proc.c`：在前序函数缺失处实现 `static int copy_mm(uint32_t clone_flags, struct proc_struct *proc)` 和 `int do_fork(uint32_t clone_flags, uintptr_t stack, struct trapframe *tf)`。
- `code/kern/mm/vmm.c`：在现有 Lab5 补码区域实现 `int dup_mmap(struct mm_struct *to, struct mm_struct *from)`。
- `code/kern/mm/pmm.c`：在现有 Lab5 补码区域实现 `int copy_range(pde_t *to, pde_t *from, uintptr_t start, uintptr_t end, bool share)`。

完成“父进程 → 子进程”的完整复制链：创建进程控制块、内核栈、用户地址空间、用户页内容和首次执行现场，并把子进程接入进程树、PID 散列表和调度器。成功后父进程得到子进程 PID，子进程首次被调度时从 0 返回；内核线程创建路径（`CLONE_VM`）必须继续可用。

**操作要求：**

- 必须修改项目中的实际文件，不能只展示代码。
- 先阅读现有代码和头文件。只补充上述三个文件的四个目标函数，保留 `//lab5 请补充你在lab5中的代码` 等原有说明，并在新增实现上方添加 `//lab5 function3 2412084`；proc.c 中没有逐个标记的函数按现有声明和依赖安排位置。
- 路径以当前工程为准：以下路径相对工程根目录（包含 `code/`、`report/` 的目录）；若工作区直接打开的是 `code/`，则去掉前缀 `code/`。
- 允许在 `proc.c`、`vmm.c`、`pmm.c` 内增加必要的 `static` 辅助函数和前置声明；不新增公开接口，不修改 `proc.h`、`vmm.h`、`pmm.h` 中的函数签名、结构体或宏定义，不修改 Makefile、用户态代码和测试代码。
- 不实现或覆盖功能模块一（`exception_handler`、`syscall`、`sys_*`）、功能模块二（`alloc_proc`、`kernel_thread`、`init_main`、`user_main`、`kernel_execve`、`do_execve`、`load_icode`、`do_wait`）和功能模块四（`do_exit`、`do_yield`、`do_kill`）。这些函数由其他成员负责，本任务只调用它们或依赖它们已约定的语义。
- 本任务不实现 Copy-on-Write。`copy_range` 的 `share` 参数只需保持正确语义（`true` 时共享同一物理页，`false` 时复制页面内容），本模块的 `dup_mmap` 使用 `share = 0` 的复制路径；不要在本任务中写保护、设置 COW 位或修改页故障处理。
- 不提交或推送 Git。

**输出要求：**

完成后说明四个函数的实现位置、进程创建与失败回滚顺序、`mm_count` 引用计数的变化、内核线程路径与普通用户进程路径的差异，以及实际验证结果。区分单文件编译、完整链接和运行测试；由于功能模块一和四尚未接入而无法链接或运行的部分，应如实说明原因，不得把预计结果写成测试通过。

[RELY]

## 1. 当前框架与进程控制块

以实际代码为准核对 `code/kern/process/proc.c`、`proc.h`、`kern/mm/vmm.h`、`kern/mm/pmm.h`、`kern/schedule/sched.h`、`kern/sync/sync.h`、`libs/unistd.h`、`libs/error.h`、`libs/list.h`、`libs/riscv.h`、`kern/mm/mmu.h`、`kern/mm/memlayout.h`。

`struct proc_struct` 的关键字段：

- `state`：`PROC_UNINIT`、`PROC_SLEEPING`、`PROC_RUNNABLE`、`PROC_ZOMBIE`。
- `pid`、`runs`、`kstack`、`need_resched`、`parent`、`mm`、`context`、`tf`、`pgdir`、`flags`、`name`。
- `list_link`、`hash_link`、`exit_code`、`wait_state`、`cptr`、`optr`、`yptr`。
- `pgdir` 保存页表**物理基址**；`mm->pgdir` 保存页表**内核虚拟地址**。

`proc.c` 中已有、可直接复用的实现：

- `alloc_proc()`：本阶段按 Lab5 规格分配并初始化原有字段，`state = PROC_UNINIT`、`pid = -1`、`mm = NULL`、`pgdir = boot_pgdir_pa`、`context` 清零、`list_link`/`hash_link` 已 `list_init`；Lab6 新增调度字段的专项初始化留到模块一。
- `setup_kstack(proc)`：分配 `KSTACKPAGE` 页内核栈并写入 `proc->kstack`，失败返回 `-E_NO_MEM`；`put_kstack(proc)` 释放。
- `copy_thread(proc, stack, tf)`：由本汇总的 Lab4 初始现场提示词恢复。它在 `proc->kstack` 顶部放置 trapframe，复制 `*tf`，把子进程 `gpr.a0` 置 0；`stack != 0` 时把 `gpr.sp` 设为 `stack`，否则设为 trapframe 地址；并设置 `context.ra = forkret`、`context.sp = proc->tf`。**不要重新实现或修改它。**
- `get_pid()`：在 `proc_list` 中分配唯一 PID。
- `hash_proc(proc)` / `unhash_proc(proc)`：维护 PID 散列表。
- `set_links(proc)` / `remove_links(proc)`：维护全局进程链表、父子/兄弟关系和 `nr_process`。`set_links` 内部已经执行 `nr_process++`，**不要重复增减**。
- `wakeup_proc(proc)`：在中断保护下把非 `PROC_RUNNABLE` 的进程置为 `PROC_RUNNABLE` 并清除 `wait_state`；不能对 `PROC_ZOMBIE` 调用。
- `nr_process` 是 `proc.c` 内的 `static int`；`MAX_PROCESS` 定义在 `proc.h`。

## 2. 地址空间与页表接口

`struct mm_struct` 包含 `mmap_list`、`mmap_cache`、`pgdir`、`map_count`、`sm_priv`、`mm_count`、`mm_lock`。`mm_count` 表示共享该地址空间的进程数，每个进程持有一个引用。

可复用接口：

```c
struct mm_struct *mm_create(void);
void mm_destroy(struct mm_struct *mm);
int mm_map(struct mm_struct *mm, uintptr_t addr, size_t len,
           uint32_t vm_flags, struct vma_struct **vma_store);
void exit_mmap(struct mm_struct *mm);
struct vma_struct *vma_create(uintptr_t vm_start, uintptr_t vm_end,
                              uint32_t vm_flags);
void insert_vma_struct(struct mm_struct *mm, struct vma_struct *vma);
int dup_mmap(struct mm_struct *to, struct mm_struct *from);
pte_t *get_pte(pde_t *pgdir, uintptr_t la, bool create);
int page_insert(pde_t *pgdir, struct Page *page, uintptr_t la, uint32_t perm);
struct Page *alloc_page(void);
void free_page(struct Page *page);
void *page2kva(struct Page *page);
struct Page *pte2page(pte_t pte);
void tlb_invalidate(pde_t *pgdir, uintptr_t la);
void flush_tlb(void);
```

关键语义：

- `mm_create()`：分配并初始化 `mm`，`mm_count = 0`，VMA 链表为空，`pgdir = NULL`。
- `setup_pgdir(mm)`（`proc.c` 内 `static`）：分配一页作为根页表，`memcpy(pgdir, boot_pgdir_va, PGSIZE)`，从而保留内核映射，并设置 `mm->pgdir`（内核虚拟地址）。`put_pgdir(mm)` 释放根页表。
- `exit_mmap(mm)`：要求 `mm_count(mm) == 0`。它遍历 VMA 链表，先 `unmap_range` 撤销数据页映射并处理引用计数，再 `exit_range` 回收空的中间页表。**它不释放 `mm` 本身，也不释放根页表。**
- `mm_destroy(mm)`：要求 `mm_count(mm) == 0`，释放全部 VMA 和 `mm`；**不释放根页表**。
- `insert_vma_struct(mm, vma)`：按 `vm_start` 有序插入，设置 `vma->vm_mm`，并执行 `map_count++`。
- `lock_mm(mm)` / `unlock_mm(mm)`：`mm_lock` 是非递归锁；`lock()` 在竞争时会调用 `schedule()`，因此**不要在已经持有锁的情况下再次加锁**。

页表与地址常量：

- Sv39 三级页表：`PDX1`（1 GiB）、`PDX0`（2 MiB）、`PTX`（4 KiB）。
- `PGSIZE = 4096`、`PTSIZE = 2 MiB`、`PDSIZE = 1 GiB`、`NPTEENTRY = 512`。
- 用户地址范围：`USERBASE <= addr < USERTOP`，`USERTOP == USTACKTOP == 0x80000000`。
- `USER_ACCESS(start, end)` 要求 `USERBASE <= start < end <= USERTOP`。
- `get_pte(pgdir, la, 0)` 在任一级页表不存在时返回 `NULL`；`create = 1` 时会分配缺失的页表页、清零，并以 `PTE_U | PTE_V` 建立非叶子表项。
- `page_insert(pgdir, page, la, perm)`：先 `page_ref_inc(page)`；若该地址已有映射，则通过 `page_remove_pte` 递减旧页引用并在归零时释放旧页；然后写入 `pte_create(page2ppn(page), perm)` 并刷新 TLB。返回 `0` 或 `-E_NO_MEM`。
- `PTE_V/R/W/X/U` 见 `mmu.h`；`PTE_USER` 为 `R | W | X | U | V`。`pte_create` 会自行设置 `PTE_V`。
- 用户栈 VMA 覆盖 `[USTACKTOP - USTACKSIZE, USTACKTOP)`，但**栈底保护页没有建立页映射**；`copy_range` 遇到该页时应自然跳过。

## 3. 两条创建路径

- `kernel_thread(fn, arg, clone_flags)`（功能模块二）构造内核态 trapframe，并调用 `do_fork(clone_flags | CLONE_VM, 0, &tf)`。这条路径中 `current->mm == NULL`，`stack == 0`，`tf` 指向内核栈上的临时 trapframe。
- `sys_fork()`（功能模块一）调用 `do_fork(0, current->tf->gpr.sp, current->tf)`。这条路径中 `current->mm != NULL`，`stack` 是用户栈指针，`tf` 是用户态 trapframe；异常处理已经把 `tf->epc` 前移 4 字节，因此子进程会从 `ecall` 的下一条指令继续执行。
- `do_exit()`（功能模块四）会对 `current->mm` 执行 `mm_count_dec`，只有计数归零时才依次 `exit_mmap`、`put_pgdir`、`mm_destroy`；`do_wait()`（功能模块二）只回收内核栈和 PCB，不释放 `mm`。因此 `copy_mm` 必须让每个新进程恰好持有该 `mm` 的一个引用。

## 4. 中断保护

```c
bool intr_flag;
local_intr_save(intr_flag);
{
    /* 临界区 */
}
local_intr_restore(intr_flag);
```

`local_intr_save` 保存进入前的 `sstatus.SIE` 并关中断；`local_intr_restore` 仅在原来开中断时恢复。PID 分配、散列插入和进程树挂接必须在同一临界区内完成。

[GUARANTEE]

实现以下接口，签名必须与头文件及现有声明一致：

```c
int do_fork(uint32_t clone_flags, uintptr_t stack, struct trapframe *tf);

static int copy_mm(uint32_t clone_flags, struct proc_struct *proc);

int dup_mmap(struct mm_struct *to, struct mm_struct *from);

int copy_range(pde_t *to, pde_t *from, uintptr_t start,
               uintptr_t end, bool share);
```

交付结果必须满足：

- 普通 `fork` 创建的子进程拥有独立的 `mm`、根页表和数据页，父子进程的用户空间内容在创建时刻一致，此后互不影响。
- 内核线程路径（`current->mm == NULL`）不复制用户地址空间，子进程继续使用启动页表。
- `CLONE_VM` 路径共享父进程的 `mm`，并正确增加 `mm_count`。
- 成功时子进程已进入 PID 散列表、`proc_list` 和父子/兄弟关系，状态为 `PROC_RUNNABLE`，父进程得到正 PID。
- 任一失败路径都不泄漏 PCB、内核栈、`mm`、根页表、页表页或数据页，也不留下半挂接的进程。
- 不修改父进程的页表、VMA 链表和页面内容。
- 不在 `do_fork` 内直接调度；只把子进程置为可运行，由调度器决定何时运行。

本任务不新增公开接口和全局变量，不需要修改任何头文件。

[SPECIFICATION]

## 1. do_fork

**Pre-Condition：**

- `current` 有效，且 `current->wait_state == 0`。
- 普通用户路径：`current->mm != NULL`，`tf` 指向当前用户 trapframe，`stack` 是用户栈指针。
- 内核线程路径：`current->mm == NULL`，`stack == 0`，`tf` 指向内核构造的 trapframe。
- `proc_list`、`hash_list` 已由 `proc_init()` 初始化。

**Post-Condition：**

- 成功：返回子进程 PID（正数）。子进程的 PCB、内核栈、`mm`、`pgdir`、trapframe 和 `context` 均已就绪；已通过 `hash_proc`、`set_links` 接入管理结构；状态为 `PROC_RUNNABLE`。子进程第一次被调度时从 `forkret` 进入 `forkrets`，并按 `tf->epc` 返回用户态或内核线程入口，`a0 == 0`。
- 失败：返回负错误码；除 `current` 外不留下任何新对象。

**Case 1：进程数达到上限。** `nr_process >= MAX_PROCESS` 时直接返回 `-E_NO_FREE_PROC`，不分配任何对象。

**Case 2：PCB 分配失败。** `alloc_proc()` 返回 `NULL` 时返回 `-E_NO_MEM`。

**Case 3：内核栈分配失败。** `setup_kstack()` 失败时释放 PCB 并返回 `-E_NO_MEM`。

**Case 4：地址空间复制失败。** `copy_mm()` 失败时依次释放内核栈和 PCB，返回 `copy_mm()` 的原始错误码。

**Case 5：创建成功。** 先 `copy_thread()` 构造初始现场，再在中断保护下完成 `get_pid()`、`hash_proc()`、`set_links()`，最后 `wakeup_proc()` 并把 PID 作为返回值。

**Requirements：**

- 在调用 `set_links()` 之前必须设置 `proc->parent = current`；`set_links()` 依赖该字段。
- `copy_thread()` 必须在 `copy_mm()` 成功之后调用，因为它依赖已经分配好的内核栈。
- `nr_process`、`proc_list`、`hash_list` 和亲属关系只通过 `set_links()`、`hash_proc()` 维护，不能手工重复增减。
- PID 分配、散列插入和链表挂接必须在同一关中断临界区内完成，避免并发创建得到重复 PID 或破坏进程树。
- `wakeup_proc()` 放在临界区之外调用即可；不要对未初始化或僵尸进程调用。
- 失败路径的顺序必须是：`put_kstack(proc)` → `kfree(proc)`；不要对尚未分配的 `mm` 或内核栈执行释放。
- 不在 `do_fork()` 内调用 `schedule()`、`proc_run()` 或 `lsatp()`；不要复制或修改调用者的 trapframe。
- 不手工设置 `proc->pid`、`proc->state` 之外的调度字段；`copy_thread()` 已负责 `context`、`tf` 和子进程返回值。
- 不允许把 `CLONE_VM` 路径误写成复制页表，也不允许把普通 `fork` 误写成共享页表。

## 2. copy_mm

**Pre-Condition：**

- `proc` 的 PCB 已由 `alloc_proc()` 初始化，内核栈已由 `setup_kstack()` 分配。
- `current->mm` 可能为 `NULL`（内核线程）。
- 普通路径下父进程的 VMA 链表和页表处于一致状态。

**Post-Condition：**

- 内核线程路径：返回 `0`，`proc->mm` 保持 `NULL`，`proc->pgdir` 保持 `boot_pgdir_pa`。
- `CLONE_VM` 路径：`proc->mm = current->mm`，`mm_count` 增加 1，`proc->pgdir = PADDR(mm->pgdir)`。
- 普通路径：新建 `mm` 和根页表，复制父进程全部 VMA 及页内容，`mm_count == 1`，`proc->pgdir = PADDR(mm->pgdir)`，返回 `0`。
- 失败：返回负错误码，不留下新建的 `mm`、根页表、页表页、数据页或 VMA。

**Case 1：内核线程。** `current->mm == NULL` 时直接返回 `0`，不创建 `mm`，不修改 `proc->pgdir`。

**Case 2：`CLONE_VM`。** 令 `mm = current->mm`，执行 `mm_count_inc(mm)`，设置 `proc->mm` 和 `proc->pgdir` 后返回 `0`。

**Case 3：普通用户进程。** 依次执行 `mm_create()`、`setup_pgdir(mm)`、`lock_mm(oldmm)`、`dup_mmap(mm, oldmm)`、`unlock_mm(oldmm)`；全部成功后 `mm_count_inc(mm)`，设置 `proc->mm` 和 `proc->pgdir`。

**Case 4：`mm_create()` 失败。** 返回 `-E_NO_MEM`，不需要清理。

**Case 5：`setup_pgdir()` 失败。** 执行 `mm_destroy(mm)` 后返回 `-E_NO_MEM`；此时不能调用 `exit_mmap()` 或 `put_pgdir()`，因为根页表尚未建立。

**Case 6：`dup_mmap()` 失败。** 按 `exit_mmap(mm)` → `put_pgdir(mm)` → `mm_destroy(mm)` 的顺序清理，返回 `dup_mmap()` 的原始错误码。

**Requirements：**

- 只有 `dup_mmap()` 成功后才能执行 `mm_count_inc()`；失败时 `mm_count` 必须仍为 0，否则 `exit_mmap()` 的断言会失败。
- `lock_mm(oldmm)` 只包住 `dup_mmap()`；`dup_mmap()` 内部不得再次加锁，否则会在非递归锁上自旋并调用 `schedule()`。
- 保留 `dup_mmap()` 返回的错误码，不要统一改写成 `-E_INVAL`。
- `proc->pgdir` 必须是页表**物理地址**，即 `PADDR(mm->pgdir)`；不能把内核虚拟地址直接写入。
- 成功路径不切换页表、不刷新 TLB、不调用 `lsatp()`；子进程尚未运行。
- 不修改父进程的 `mm`、VMA 链表和页表；`CLONE_VM` 时也不要释放父进程的 `mm`。
- 本任务不设置写保护、不设置 COW 位；`dup_mmap` 必须使用复制路径。

## 3. dup_mmap

**Pre-Condition：**

- `to != NULL`、`from != NULL`。
- `to->pgdir` 已由 `setup_pgdir()` 建立，且只包含内核映射；`to` 的 VMA 链表为空。
- `from` 的 VMA 链表按 `vm_start` 有序，父进程页表与 VMA 一致。

**Post-Condition：**

- `to` 中按相同顺序、相同起止地址、相同 `vm_flags` 建立全部 VMA，`map_count` 与 `from` 一致。
- 每个已映射的用户页在 `to` 中有独立的数据页，内容与 `from` 相同，权限与 `from` 相同。
- 返回 `0`。

**Case 1：父进程没有 VMA。** 直接返回 `0`。

**Case 2：正常 VMA。** 对每个 VMA 执行 `vma_create()`、`insert_vma_struct()`、`copy_range(to->pgdir, from->pgdir, vma->vm_start, vma->vm_end, 0)`。

**Case 3：`vma_create()` 失败。** 返回 `-E_NO_MEM`；已经插入的 VMA 和已经复制的页面由调用者的 `exit_mmap()` 统一清理。

**Case 4：`copy_range()` 失败。** 返回 `-E_NO_MEM`；同样交由调用者清理。

**Requirements：**

- 必须通过 `vma_create()` + `insert_vma_struct()` 创建新 VMA，不能直接 `*nvma = *vma`，否则会复制 `list_link`、`vm_mm` 并破坏链表。
- 必须保持 VMA 的顺序；`insert_vma_struct()` 会按地址插入并设置 `vm_mm`、增加 `map_count`，不要手工修改这些字段。
- 每建立一个 VMA 后立即复制其页面；不要先建立全部 VMA 再统一复制，否则失败时难以确认哪些区间已经复制。
- 失败时不要自行释放页面、页表或 `to->mm`；`copy_mm()` 的清理路径会处理已经插入的对象。
- 不修改 `from` 的 VMA 链表、页表或页面内容。
- 本任务固定使用 `share = 0`；`share = 1` 的共享语义由 `copy_range()` 支持，但 `dup_mmap()` 不启用。

## 4. copy_range

**Pre-Condition：**

- `start`、`end` 均按 `PGSIZE` 对齐，且满足 `USER_ACCESS(start, end)`。
- `from` 是有效的页表基址（内核虚拟地址）。
- `to` 是有效的页表基址，且已由 `setup_pgdir()` 建立。
- 本模块中 `share == false`；函数仍需正确处理 `share == true`。

**Post-Condition：**

- 对区间内每个有效用户页，`to` 建立对应映射：
  - `share == false`：分配新页，复制原页全部 `PGSIZE` 字节，权限与源页一致。
  - `share == true`：把同一物理页映射到 `to`，权限与源页一致；`page_insert()` 会增加该页引用计数。
- 返回 `0`。

**Case 1：整个 2 MiB 页表不存在。** `get_pte(from, start, 0) == NULL` 表示当前 2 MiB 区间没有任何页表；执行 `start = ROUNDDOWN(start + PTSIZE, PTSIZE)` 跳到下一个 2 MiB 边界后继续。

**Case 2：页表存在但当前 PTE 无效。** `*ptep` 没有 `PTE_V`（例如用户栈底保护页）：执行 `start += PGSIZE` 后继续。

**Case 3：有效页，复制模式。** `get_pte(to, start, 1)` 建立目标 PTE；取 `perm = *ptep & PTE_USER`；取 `page = pte2page(*ptep)`；`npage = alloc_page()`；`memcpy(page2kva(npage), page2kva(page), PGSIZE)`；`page_insert(to, npage, start, perm)`。

**Case 4：有效页，共享模式。** 同样取得 `perm` 和 `page`，执行 `page_insert(to, page, start, perm)`，不分配新页。

**Case 5：目标页表建立失败。** `get_pte(to, start, 1) == NULL` 时返回 `-E_NO_MEM`。

**Case 6：新页分配失败。** `alloc_page() == NULL` 时返回 `-E_NO_MEM`。

**Case 7：`page_insert()` 失败。** 复制模式下先 `free_page(npage)`，再返回 `-E_NO_MEM`；共享模式下直接返回。

**Requirements：**

- 必须通过 `page2kva(page)` 取得内核虚拟地址后 `memcpy`，禁止直接把用户虚拟地址当源或目的。
- 复制长度必须是完整的 `PGSIZE`，不能使用段大小或 VMA 长度。
- 权限必须来自源 PTE 的用户权限位（`PTE_U | PTE_R | PTE_W | PTE_X`，可包含 `PTE_V`）；不得强制添加 `PTE_W`，不得丢失 `PTE_U`。
- 复制模式必须让目标页获得独立物理页；共享模式才允许 `page_insert(to, page, ...)`。
- 只有在“页表不存在”时才按 `PTSIZE` 跳跃；页表存在但 PTE 无效时必须只前进 `PGSIZE`，不能跳过同一页表中的其他有效页。
- 循环必须使用 `while (start != 0 && start < end)` 之类的回绕保护，避免地址溢出导致死循环。
- 失败时不要释放已经成功插入的目标页、页表页或 VMA；这些由 `copy_mm()` 的 `exit_mmap()` 统一回收。只允许释放本次刚刚分配但尚未成功插入的 `npage`。
- 不修改 `from` 的 PTE，不为父进程页面写保护，不设置 COW 位；本任务不做 COW。
- 不手工操作 TLB；`page_insert()` 已经对新映射执行 `tlb_invalidate()`。

## 5. 验证要求

完成后按以下顺序验证，并如实报告结果：

1. 单文件编译：

```bash
cd code
make -B -k obj/kern/process/proc.o obj/kern/mm/vmm.o obj/kern/mm/pmm.o
```

三个目标都应编译通过，不出现新增警告或错误。

2. 静态检查：

- `do_fork` 的失败路径没有重复释放，也没有在 `set_links` 之外修改 `nr_process`。
- `copy_mm` 的 `mm_count_inc` 只在 `dup_mmap` 成功后执行。
- `dup_mmap` 没有重复加锁。
- `copy_range` 在页表不存在和 PTE 无效两种情况下分别按 `PTSIZE` 和 `PGSIZE` 前进。
- `copy_range` 复制页面时使用 `page2kva`。

3. 完整运行验证（依赖功能模块一、二、四）：

- `make qemu` 能启动，`hello` 能输出并退出。
- `make grade` 中 `forktest`、`forktree`、`exit`、`spin`、`badarg` 等与 fork 相关的用例通过。
- `forktest` 输出 `forktest pass.`，不出现 `fork claimed to work ... times!`、`wait stopped early`、`wait got too many`。

如果完整链接因 `do_exit()` 等模块四函数尚未实现而失败，明确说明这是当前阻塞点，不要用空函数绕过，也不要把单文件编译通过写成运行通过。
`````


### 进程退出与进程控制

**来源：** `lab5:report/功能模块四_进程退出与进程控制_提示词.md`。

`````markdown
# 功能模块四：进程退出与进程控制提示词

[PROMPT]

**任务：**

在当前 RISC-V ucore Lab6 工程的 `code/kern/process/proc.c` 中，于前序函数缺失位置实现 `do_exit()`、`do_yield()`、`do_kill()` 三个内核处理入口，把用户态 `exit`、`yield`、`kill` 三个系统调用落到进程状态机、调度器和地址空间回收上，形成“结束、让出、终止”这条进程控制线。

**操作要求：**

明确执行本提示词时，必须修改实际文件，不能只给出示例代码。先核对工程现有定义，仅实现本节三个函数，保留原有注释并在新增实现上方添加 `//lab5 function4 2412084`。允许在本文件补充本模块所需的头文件、前置声明和 `static` 辅助函数，不重复定义已有接口。

`do_wait()`、`init_main()`、`user_main()`、`kernel_execve()`、`do_execve()`、`load_icode()` 由 Lab5 模块二提示词恢复，`do_fork()`、`copy_mm()`、`dup_mmap()`、`copy_range()` 属于模块三，均只读复用，不在本任务中重写或覆盖。不修改 `kern/trap/trap.c`、`kern/syscall/syscall.c`、`kern/schedule/sched.c`、`Makefile` 与既有公共接口签名，不通过空函数绕过依赖，不把 `sys_exit()`、`sys_yield()`、`sys_kill()` 的包装逻辑搬进本模块。

`set_links()`、`remove_links()`、`hash_proc()`、`unhash_proc()`、`get_pid()`、`find_proc()` 等是 `proc.c` 已有内部接口，`nr_process` 由它们统一维护，不得在本模块重复增减。`do_exit()` 不得自行调用 `unhash_proc()`、`remove_links()`、`put_kstack()`、`kfree()` 回收自身 PCB 与内核栈，这些对象的最终回收责任在模块二的 `do_wait()` 中。

**输出要求：**

完成后说明三个函数的实现位置、状态转换顺序、资源回收责任划分、临界区范围，以及 `do_kill()` 的返回值判定依据。区分静态检查、目标文件编译、完整链接和运行验证；未实际执行的测试不能写成通过。

[RELY]

## 1. 当前框架与已实现接口

先读取 `code/kern/process/proc.c`、`proc.h`、`code/kern/schedule/sched.c`、`sched.h`、`code/kern/mm/vmm.c`、`vmm.h`、`code/kern/mm/pmm.h`、`code/kern/trap/trap.c`、`code/kern/sync/sync.h`、`code/libs/error.h`、`code/tools/grade.sh`，以及 `code/user/exit.c`、`spin.c`、`yield.c`、`forktest.c`、`waitkill.c`。

- 当前 `proc.c` 未逐个保留 Lab5 函数标记，应依据已有声明与调用依赖补回三个函数，并补充必要的静态前置声明。
- `struct proc_struct` 提供 `state`、`pid`、`runs`、`kstack`、`need_resched`、`parent`、`mm`、`context`、`tf`、`pgdir`、`flags`、`name`、`list_link`、`hash_link`、`exit_code`、`wait_state`、`cptr/yptr/optr`。
- 进程状态为 `PROC_UNINIT`、`PROC_SLEEPING`、`PROC_RUNNABLE`、`PROC_ZOMBIE`；退出标志为 `PF_EXITING`；等待位为 `WT_CHILD`（即 `WT_INTERRUPTED | 1`）。
- `idleproc`、`initproc`、`current` 已由 `proc_init()` 建立；`idleproc->mm == NULL`，`initproc` 是收养孤儿的特殊进程。
- `set_links()` 与 `remove_links()` 同步维护 `proc_list`、`parent->cptr`、兄弟指针和 `nr_process`；`hash_proc()` / `unhash_proc()` 维护 PID 散列表。
- `find_proc(pid)` 仅在 `0 < pid < MAX_PID` 时查找，否则返回 `NULL`。
- `wakeup_proc()` 在 `sched.c` 中：断言目标不是 `PROC_ZOMBIE`；目标非 `PROC_RUNNABLE` 时置为可运行并清零 `wait_state`，已可运行时只打印告警。
- `schedule()` 使用本汇总中修改后的 Lab6 版本：清除调度请求，通过调度类维护运行队列、选择候选者并出队，无候选者时回退 idle；本节不修改该函数。
- `proc_run()` 切换 `satp`（`lsatp(proc->pgdir)`）并 `flush_tlb()`。
- `exit_mmap()` 断言 `mm_count(mm) == 0`，先撤销 VMA 用户映射再回收中间页表；`put_pgdir()` 回收根页表；`mm_destroy()` 回收 mm 与 VMA 元数据。`exit_mmap()` 不回收根页表与 mm 元数据。
- `do_execve()` 在销毁旧地址空间前执行 `lsatp(boot_pgdir_pa)`、`flush_tlb()` 并更新 `current->pgdir`，本模块退出路径须保持同样的页表切换约定。
- `trap()` 在用户态返回前检查：`current->flags & PF_EXITING` 时调用 `do_exit(-E_KILLED)`；`current->need_resched` 时调用 `schedule()`。因此 `do_yield()` 与 `do_kill()` 不应自行切换进程。
- `kernel_thread_entry` 在线程函数返回后调用 `do_exit(返回值)`，所以 `do_exit()` 必须支持 `mm == NULL` 的内核线程。
- `do_wait()` 已实现：在 `WT_CHILD` 下睡眠并在唤醒后重新扫描，发现 `PF_EXITING` 时调用 `do_exit(-E_KILLED)`；回收僵尸时读取 `exit_code`，再 `unhash_proc()`、`remove_links()`、`put_kstack()`、`kfree()`。

## 2. 模块二的回收契约（必须匹配）

- 退出方负责：解除 mm 引用、按引用计数释放地址空间、写入 `exit_code`、进入 `PROC_ZOMBIE`、把孤儿交给 `initproc`、唤醒等待子进程的父进程。
- 等待方负责：从散列表与进程链表摘除僵尸、回收内核栈与 PCB。
- 双方共同依赖 `WT_CHILD` 作为“本进程正在等待子进程状态变化”的标记；`wakeup_proc()` 已负责清除等待状态，不要手写状态清除。
- `init_main()` 在全部用户进程结束后断言 `initproc->cptr == NULL`、`nr_process == 2`、内核分配量回到基线、空闲页差值与 SLOB 持有页增量一致，并输出 `init check memory pass.`。任何未回收的用户页、页表页或 VMA 都会使该检查失败，因此 `do_exit()` 必须把 mm 侧资源释放干净，同时不得越权释放 PCB 与内核栈。

## 3. 用户程序与评分要求

- `user/exit.c`：子进程 `exit(magic)` 后父进程 `waitpid(pid, &code)` 必须成功且 `code == magic`，随后再次 `waitpid` 必须失败。
- `user/spin.c`：父进程 `kill(pid)` 必须返回 0，随后 `waitpid(pid, NULL)` 必须返回 0，且整个系统在 `init check memory pass.` 前不 panic。
- `user/yield.c`：多次 `yield()` 后仍能继续执行，`need_resched` 的置位不能破坏返回现场。
- `user/forktest.c`：大量子进程 `exit` 与 `wait` 交错，不能出现僵尸无人回收、空闲页泄漏或 `nr_process` 计数错误。
- `user/waitkill.c`：被 `kill()` 的睡眠进程必须能被唤醒并沿 `PF_EXITING` 路径退出，不能永远睡眠。
- `tools/grade.sh` 的 `exit`、`spin`、`yield`、`forktest` 等用例要求不出现 `user panic`，并输出 `init check memory pass.`。

[GUARANTEE]

实现以下接口，签名与 `proc.h` 一致，不得改变：

```c
int do_exit(int error_code);
int do_yield(void);
int do_kill(int pid);
```

交付代码应保证：

- `do_exit()` 对有效进程完成 mm 回收、僵尸发布、孤儿收养与等待者唤醒，然后调度离开且不再返回；`idleproc`、`initproc` 不允许退出。
- `do_yield()` 只发布重新调度请求并返回 0，不改变进程状态、不直接切换、不清除等待状态。
- `do_kill()` 对不存在的 PID 返回 `-E_INVAL`，对已处于退出中的目标返回 `-E_KILLED`，成功置位并唤醒时返回 0。
- 三者的状态修改与唤醒动作在同一临界区内完成，不留下半更新状态；不重复维护 `nr_process`，不释放 `do_wait()` 应回收的对象。

[SPECIFICATION]

## 1. do_exit

**Pre-Condition：** `current != NULL` 且不是 `idleproc`、`initproc`；`current` 可以持有独占或共享的 mm，也可以是 `mm == NULL` 的内核线程。

**Post-Condition：** 当前进程的用户地址空间已按引用计数释放或解除，`exit_code` 已发布，状态为 `PROC_ZOMBIE`，子进程已转交 `initproc`，父进程在等待子进程时被唤醒，随后调度离开且永不返回。

**Case 1：非法退出者。** `current == idleproc` 或 `current == initproc` 时通过 `panic()` 明确报告，不允许其进入僵尸态；不要只返回值后继续执行。

**Case 2：持有用户地址空间。** 在仍然有效的状态下先完成 mm 侧的解除与释放，再发布僵尸态：切回 `boot_pgdir_pa` 并 `flush_tlb()`，更新 `current->pgdir`，把 `current->mm` 置空；`mm_count_dec()` 减到 0 时依次执行 `exit_mmap()`、`put_pgdir()`、`mm_destroy()`，减后非 0 时只解除本进程的引用。共享地址空间（`CLONE_VM`）不得被单个退出者销毁。

**Case 3：内核线程退出。** `current->mm == NULL` 时跳过地址空间处理，只完成状态发布、孤儿收养与唤醒。

**Case 4：父进程与子进程。** 在中断保护下：写入 `exit_code`、设置 `PROC_ZOMBIE`；若 `current->parent->wait_state == WT_CHILD`，唤醒父进程；把 `current->cptr` 起的全部子进程逐个改挂到 `initproc`，维护 `parent`、`cptr/optr/yptr` 指针；若被转交的子进程已经是 `PROC_ZOMBIE` 且 `initproc` 正在 `WT_CHILD` 等待，唤醒 `initproc`。唤醒必须复用 `wakeup_proc()`，不要手写状态与 `wait_state` 更新。

**Case 5：调度离开。** 在中断关闭状态下调用 `schedule()`，返回则 `panic()`，因为死亡进程不应被再次调度。不得在本函数中回收自身内核栈、PCB，也不得摘除自身散列与链表节点。

**Requirements：**

- 资源释放与僵尸发布之间不得出现“父进程已可回收 PCB，而本进程仍在继续使用内核栈”的窗口；推荐顺序为：先完成 mm 解除/释放，再在同一临界区发布 `exit_code` 与 `PROC_ZOMBIE`、收养孤儿、唤醒等待者，随后直接 `schedule()`。
- 释放地址空间前必须已经离开旧页表，不能在自己仍使用的用户页表上执行 `exit_mmap()` 与 `put_pgdir()`。
- 不得重复调用 `remove_links()` / `unhash_proc()`，不得直接修改 `nr_process`。
- 不得把 `PF_EXITING` 当成“已经退出”，僵尸态只由 `PROC_ZOMBIE` 表示。
- `exit_code` 的写入必须先于父进程唤醒，保证 `do_wait()` 读到的退出码正确。
- 不修改 `trap()`、`do_wait()`、`do_fork()` 或调度器来迁就本函数。

## 2. do_yield

**Pre-Condition：** `current` 有效且处于可运行状态。

**Post-Condition：** 当前进程的 `need_resched` 被置位，函数返回 0；当前进程状态、`wait_state`、页表与上下文均不改变。

**Requirements：**

- 只发布重新调度请求，由 `trap()` 的返回路径或显式调用者决定何时 `schedule()`；本函数不直接切换进程。
- 不修改 `state`、不调用 `wakeup_proc()`、不清零其他进程的 `need_resched`。
- 不使用会阻塞或睡眠的接口，不引入新的临界区依赖；置位动作需对调度器可见。

## 3. do_kill

**Pre-Condition：** `pid` 来自不可信的用户输入；目标可能不存在、正在运行、正在睡眠或已经退出。

**Post-Condition：** 目标被标记 `PF_EXITING` 并在必要时被唤醒；返回值准确反映本次操作结果，不留下部分修改。

**Case 1：PID 非法或目标不存在。** `find_proc()` 返回 `NULL`（包括 `pid <= 0`、超过 `MAX_PID`）时返回 `-E_INVAL`。

**Case 2：目标已处于退出流程。** `flags & PF_EXITING` 已置位时返回 `-E_KILLED`，不重复唤醒。

**Case 3：目标正常。** 在中断保护下置位 `PF_EXITING`；若目标处于 `PROC_SLEEPING` 且 `wait_state` 含 `WT_INTERRUPTED`（`WT_CHILD` 已包含该位），调用 `wakeup_proc()` 使其重新进入调度并沿 `PF_EXITING` 路径退出；对 `PROC_RUNNABLE` 的目标不重复唤醒，避免 `wakeup_proc()` 的重复唤醒告警；对 `PROC_ZOMBIE` 目标不调用 `wakeup_proc()`，避免触发断言。成功返回 0。

**Case 4：目标是自身。** 允许置位并返回 0，由 `trap()` 的用户态返回路径调用 `do_exit(-E_KILLED)`；不得在 `do_kill()` 内直接退出或直接调度。

**Requirements：**

- 查找目标、检查标志、置位、判断唤醒条件必须在同一个中断保护区间内完成，避免与 `do_fork()` 的散列插入、`do_wait()` 的摘除并发交叉。
- 退出意图只通过 `PF_EXITING` 表达，不直接修改目标状态为 `PROC_ZOMBIE`，不代替目标执行资源回收。
- 不向目标写入 `exit_code`，该值由目标自己的 `do_exit()` 写入；被杀死进程的退出码由调用方通过 `do_exit(-E_KILLED)` 决定。
- 不使用 `do_kill()` 唤醒正在 `WT_CHILD` 之外等待的无关进程，唤醒条件必须与目标 `wait_state` 一致。

## 4. 与调度器、等待路径的一致性

**Pre-Condition：** 调度器可能在任意中断返回点接管 CPU；`do_wait()` 可能在被唤醒后重新扫描子进程。

**Post-Condition：** 三个函数的所有状态转换都能被 `schedule()`、`do_wait()`、`trap()` 正确观察，不出现“状态已改但资源未处理”或“资源已释放但状态仍可运行”的中间态。

**Requirements：**

- `do_exit()` 发布 `PROC_ZOMBIE` 后不得再被调度执行；`do_wait()` 只回收僵尸，不回收仍可运行的进程。
- `do_kill()` 唤醒的睡眠进程若在 `do_wait()` 中，`do_wait()` 会检查 `PF_EXITING` 并调用 `do_exit(-E_KILLED)`，本模块不得抢先替它退出。
- `do_yield()` 只影响 `need_resched`，与 `trap()` 的调度时机保持一致，不与 `wakeup_proc()` 的 `wait_state` 语义混用。
- 所有 `local_intr_save()` 必须配对 `local_intr_restore()`，临界区内不得调用可能睡眠或长时间阻塞的接口。

## 5. 验证要求

**Pre-Condition：** 模块二、模块三已可编译链接，测试注入脚本可运行。

**Post-Condition：** 如实给出各层验证结果，不以静态推断代替运行结果。

**Requirements：**

- 静态检查：确认 `//lab5 function4 2412084` 位置、函数签名、返回路径、临界区配对、无重复定义与未使用变量。
- 编译验证：至少完成本文件所在目标的编译；说明是否完成完整链接。
- 运行验证：说明当前 `grade.sh` 中 `exit`、`spin`、`yield`、`forktest` 用例实际观察到哪些输出；未能运行时明确注明原因，不将预期结果写成通过。
- 内存验证：结合 `init_main()` 的 `init check memory pass.` 说明 mm 侧资源确已释放，并指出 PCB 与内核栈由 `do_wait()` 回收。
`````
