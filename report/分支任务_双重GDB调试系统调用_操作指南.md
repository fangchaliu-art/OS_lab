# 分支任务：双重 GDB 观测系统调用（ecall / sret）操作指南

本指南用于 Lab5 分支任务：用「guest GDB 调试 ucore + host GDB 调试 QEMU」的双重 GDB 方案，完整观察一次系统调用从 U 态 `ecall` 进入 S 态、内核处理、再由 `sret` 返回 U 态的过程，并结合 QEMU 源码理解指令翻译（TCG）与陷入处理。

---

## 0. 方案总览

| 角色 | 调试对象 | 连接方式 | 关注点 |
| --- | --- | --- | --- |
| guest GDB | ucore 内核 + 内嵌用户程序 | `riscv64-unknown-elf-gdb` 连 QEMU gdbstub `localhost:1234` | 在用户库 `ecall` 前停住；在内核 `__trapret` 的 `sret` 前停住 |
| host GDB | QEMU 进程本身（x86-64） | 直接调试 `qemu-system-riscv64`（用带调试符号的二进制） | 在 `riscv_cpu_do_interrupt`（ecall 陷入）与 `helper_sret`（sret 处理）处停住，读 `CPURISCVState` |

关键点：

1. 用户程序以「link-in-kernel」方式嵌在 `bin/ucore.img` 中，`make debug`/`make gdb` 默认只加载内核符号，必须手动 `add-symbol-file obj/__user_xxx.out`。
2. `/opt/qemu-4.1.1/bin/qemu-system-riscv64` 是 **stripped** 的，无法按源码打断点；请改用源码构建出的带调试信息版本：
   `/home/luoisa/qemu-4.1.1/riscv64-softmmu/qemu-system-riscv64`（`file` 显示 with debug_info）。
3. `ecall` 和 `sret` 在 QEMU 里不是逐条解释执行的，而是先被 TCG 翻译成宿主代码，翻译结果中对 `ecall` 生成 `helper` 调用并 `exit_tb`，对 `sret` 生成 `gen_helper_sret` 调用。断点实际命中在陷入处理函数与 helper 函数上。

---

## 1. 环境准备

```bash
# WSL 中进入工程
cd /mnt/d/OS_CS/OS_lab/lab5/OS_lab/code

# RISC-V 工具链（含 riscv64-unknown-elf-gdb）
export PATH=/mnt/d/OS_CS/riscv64-unknown-elf-toolchain-10.2.0-2020.12.8-x86_64-linux-ubuntu14/riscv64-unknown-elf-toolchain-10.2.0-2020.12.8-x86_64-linux-ubuntu14/bin:$PATH

# 确认三件套
which riscv64-unknown-elf-gcc riscv64-unknown-elf-gdb gdb
file /home/luoisa/qemu-4.1.1/riscv64-softmmu/qemu-system-riscv64
```

host GDB 要 attach 到 QEMU 进程，而 Ubuntu 默认 `kernel.yama.ptrace_scope = 1`，普通 attach 会被拒绝。二选一：

- 直接用 `sudo gdb` 附加；或
- 临时放宽：`echo 0 | sudo tee /proc/sys/kernel/yama/ptrace_scope`
- 或者采用下文「方式 A」，让 QEMU 作为 GDB 的子进程启动，天然允许 ptrace。

---

## 2. 选择被测用户程序并构建

建议用会「返回」的系统调用，例如 `yield`（`SYS_yield = 10`）或 `getpid`（`SYS_getpid = 18`）。不要用 `exit`：`do_exit()` 成功时进程直接变僵尸，永远不会执行到 `sret`，无法观察返回路径。

```bash
make build-yield      # 生成含 __user_yield 的 bin/ucore.img
ls -l obj/__user_yield.out bin/ucore.img
```

`obj/__user_yield.out` 是用户程序 ELF，按 `tools/user.ld` 链接到固定虚拟地址 `0x800020` 起。这是后面 `add-symbol-file` 时 GDB 自动定位符号地址的依据。

---

## 3. 启动双重 GDB

### 方式 A（推荐）：host GDB 直接拉起 QEMU

终端 A：

```bash
cd /mnt/d/OS_CS/OS_lab/lab5/OS_lab/code
gdb --args /home/luoisa/qemu-4.1.1/riscv64-softmmu/qemu-system-riscv64 \
  -machine virt -nographic -bios default \
  -device loader,file=bin/ucore.img,addr=0x80200000 -s -S
```

host GDB 中**先不下断点**，只做基础设置并启动（断点等 guest 停到 ecall 后再下，见第 5 节）：

```gdb
set pagination off
set confirm off
handle SIGUSR1 nostop noprint
handle SIGIO nostop noprint
run        # --args 首次启动必须用 run；-S 会让 QEMU 停在复位等 guest 连接
```

> **为什么不在 `run` 前下断点：** ① `run` 后 host 命令行被运行中的 inferior 占住，此时敲 `break` 不会被执行；② 若提前下好 `cpu_helper.c:562`，启动时每次定时器/sret 都会命中、把 QEMU 反复冻住，得不停回 host 按 `continue` 才能让 guest 跑到 ecall。所以更稳的是 guest 停到 ecall 后，从终端 C 执行 `pkill -INT -x gdb` 让 host 拿到提示符再下断点。
>
> **断点位置（实测 env 可读）：** 不要用 `break riscv_cpu_do_interrupt if cs->exception_index == 8`（入口 `cs`/`env` 被 `-O2` 优化掉，会报 `value has been optimized out`）。ecall 用 `break cpu_helper.c:562`（`env->sepc = env->pc`），sret 用 `break op_helper.c:80`（`retpc = env->sepc`）。
>
> **关于中断 host（终端 C）：** 上面用了 `-nographic`，终端 A 会实时显示 OpenSBI / ucore 输出，但终端 A 被设为 raw 模式，按 `Ctrl+C` 会被转发给 guest、host GDB 收不到。需要让 host 停下来时，另开**终端 C** 执行 `pkill -INT -x gdb`（`-x gdb` 精确匹配进程名恰为 `gdb` 的 host GDB，不会误伤进程名是 `riscv64-unknown-elf-gdb` 的 guest GDB）。整条流程只需在第 5 节观测 ecall 前执行一次，之后 host 命中自己的断点会自动停住出提示符。
>
> **⚠️ 若执行后 host 直接退出回到 shell（没停在 `(gdb)`）：** 信号本身可靠（已用真实伪终端验证：inferior 运行中 / guest 已连接运行 / gdb 空闲三种情况都能回到提示符），出现退出几乎都是上一次失败留下的**残留 gdb/qemu 进程把状态搞乱了**。先清理残留再重来：
> ```bash
> pkill -9 -f qemu-system-riscv64
> pkill -9 -x gdb
> pkill -9 -f riscv64-unknown-elf-gdb
> ```
> 杀掉 `riscv64-unknown-elf-gdb` 后其父进程 `make gdb` 会自动退出（实测打印 `Killed` 后结束），无需单独杀 make。`ps -ef | grep -E 'gdb|qemu'` 确认无残留后，重新从终端 A 启动。

终端 B：

```bash
cd /mnt/d/OS_CS/OS_lab/lab5/OS_lab/code
make gdb        # 内部使用 riscv64-unknown-elf-gdb，自动连 localhost:1234 并加载 bin/kernel
```

guest GDB 中：

```gdb
# 不要写 break kern_entry！其符号地址是高半区虚拟地址 0xffffffffc0200000，但复位后 CPU
# 在物理地址 0x80200000 执行 kern_entry（satp 是在 kern_entry 内部才打开的），这段代码在
# 物理地址的 TB 中连续执行，PC 一直不等于虚拟地址；QEMU gdbstub 的断点又按 guest PC 匹配，
# 所以虚拟地址断点永远不命中（表现为 continue 后一直 Continuing.）。
# 改用物理地址（虚拟 0xffffffffc0200000 == 物理 0x80200000）确认连接：
break *0x80200000
continue
# 命中（停在 0x80200000）后立刻 delete 1！MMU 开启后该物理地址在当前地址空间不可访问，
# 后续 continue/si 重新插入断点时会报 "Cannot insert breakpoint 1 ... Command aborted"
# （实测 remote 日志：m80200000,40 → E14）。
delete 1
```

### 方式 B：`make debug` + 事后 attach

```bash
# 终端 A：必须显式指定带符号的 qemu，否则 /opt 的 stripped 版本无法按源码断点
make debug QEMU=/home/luoisa/qemu-4.1.1/riscv64-softmmu/qemu-system-riscv64
```

```bash
# 终端 C：找到 qemu 进程后附加（ptrace_scope=1 时需要 sudo）
pgrep -af qemu-system-riscv64
sudo gdb /home/luoisa/qemu-4.1.1/riscv64-softmmu/qemu-system-riscv64 -p <PID>
```

attach 后 QEMU 会停住，在 host GDB 里下同样的两个断点，然后 `continue`。之后 guest GDB 的 `make gdb` 照常使用。

> 两种方式本质相同。方式 A 不容易出现「attach 权限 / qemu 无符号」问题，建议优先使用。

---

## 4. 加载用户程序符号并停在 ecall 之前

guest GDB 中内核已启动后，会依次执行 `init_main → user_main → kernel_execve → 用户程序入口`。

```gdb
# 1) 加载用户程序符号（关键一步）
add-symbol-file obj/__user_yield.out
# GDB 会问 (y or n)，输入 y；无需手动指定地址，user.ld 已链接到 0x800020

# 2) 在 ecall 所在的源码行打断点（user/libs/syscall.c 第 20 行是 asm volatile("ecall" ...)）
# 能解析出 "Breakpoint at ... (4 locations)" 即说明符号已加载成功
break user/libs/syscall.c:20
continue
```

如果仍然提示 `No source file named user/libs/syscall.c`，说明 `add-symbol-file` 没执行或路径不在当前目录；也可以退化为按地址打断点：

```gdb
disassemble sys_yield          # 找到 ecall 的地址
break *0x800104                # 以上一步反汇编得到的实际地址为准
```

命中后确认这就是 ecall：

```gdb
x/6i $pc
info registers a0 a1 a2 a3 a4 a5
# a0 = 系统调用号（yield 为 10），a1~a5 = 参数
```

若停在该行的前一条（如 `asm volatile (` 所在行），用 `si` 单步到 `ecall` 为止：

```gdb
si
x/i $pc        # 应为 ecall
```

---

## 5. 观察 ecall：从 U 态陷入 S 态

此时 guest 已停在 `ecall` 前。host 的 inferior 还在运行、命令行阻塞，先回 host 下断点。步骤：

1. 切到**终端 C**，执行 **`pkill -INT -x gdb`** 中断 host GDB 的 inferior，拿到 `(gdb)` 提示符；随后回终端 A 操作。
2. 在 host GDB 下断点（确认打印 `Breakpoint N at 0x...` 才算装上）：
   ```gdb
   break cpu_helper.c:562      # ecall 陷入，env 可读
   break op_helper.c:80        # sret 返回，env 可读
   continue                     # 恢复 QEMU 运行
   ```
3. 回到终端 B（guest GDB），执行 `si`，真正执行 `ecall`。
4. host GDB 命中 `cpu_helper.c:562`（`riscv_cpu_do_interrupt` 的 S 态分支，`env` 可读）。

host GDB 中观察：

```gdb
bt
info registers
p env->priv
p/x env->pc
p/x env->sepc
p/x env->scause
p/x env->mstatus
p/x env->stvec
```

> 注意：`break cpu_helper.c:562` 在 `-O2` 下实际落在第 564 行（`env->pc = ...`），`env` 可读；函数入口处 `env` 会被优化掉。命中时 `scause/sepc` 已经由 561~563 行赋值。

想观察陷入完成后的状态（用 `$env` 保存指针，`finish` 后 `env` 已不在作用域）：

```gdb
set $env = env
finish                # 走完陷入处理
p $env->priv          # 应变为 S 模式（PRV_S = 1）
p/x $env->pc          # 应为 stvec 指向的 __alltraps
p/x $env->sepc        # 应为 ecall 指令的地址
p/x $env->scause      # 应为 U_ECALL 对应值（8）
```

> `finish` 之后直接 `p env->priv` 会报 `value has been optimized out` / `No symbol env`（实测），必须用 `$env`。

对应的 QEMU 源码（本机 `/home/luoisa/qemu-4.1.1`）：

| 阶段 | 文件与函数 | 关键行为 |
| --- | --- | --- |
| 翻译阶段 | `target/riscv/insn_trans/trans_privileged.inc.c` 的 `trans_ecall()` | `generate_exception(ctx, RISCV_EXCP_U_ECALL)`，并 `exit_tb()`，本 TB 结束后不再链接 |
| 执行 helper | `target/riscv/op_helper.c` 的 `helper_raise_exception()` → `riscv_raise_exception()` | 记录 `cs->exception_index = 8`，调用 `cpu_loop_exit_restore()` 退出当前 TB，回到主循环 |
| 陷入处理 | `target/riscv/cpu_helper.c` 的 `riscv_cpu_do_interrupt()` | 按 `env->priv` 把 U_ECALL 映射为 S 态可见的 cause；置 `scause`、`sepc = env->pc`、`sstatus.SPIE = 旧 SIE`、`sstatus.SPP = 旧 priv`、`SIE = 0`、`pc = stvec`、`priv = S` |

可在翻译阶段再加一个断点观察「一大段代码只翻译一次」：

```gdb
break trans_ecall        # 若被内联则不命中，此时改用 b generate_exception
```

---

## 6. 回到 guest：沿内核路径到 sret

host GDB 中 `continue` 放行 QEMU，guest GDB 会停在用户态断点之后继续执行。接下来：

```gdb
# guest GDB
break trapentry.S:154       # 内核 __trapret 末尾的 sret 指令（行号以实际文件为准）
continue
```

命中后确认：

```gdb
x/i $pc        # 应为 sret
info registers
```

注意：定时器中断也会经过这里，第一次命中的不一定是系统调用返回。可结合 `x/i $pc` 与前面 `ecall` 的返回地址 `sepc` 判断，必要时继续 `continue` 过滤。

---

## 7. 观察 sret：从 S 态返回 U 态

步骤与 ecall 对称：

1. host GDB 已在 `op_helper.c:80`（`helper_sret` 内 `env` 可读处）设好断点，`continue` 放行。
2. guest GDB 中 `si` 执行 `sret`，host GDB 命中 `helper_sret`（停在第 80 行）。

host GDB 观察：

```gdb
bt
p env->priv
p/x env->mstatus
p/x env->sepc

# 先保存 env，finish 后 env 已不在作用域
set $env = env
finish
p $env->priv                # 应恢复为 U（由 mstatus.SPP 决定）
p/x $env->pc                # 注意：finish 后仍是 sret 地址（写回 pc 的指令还没执行）
si                          # 再单步一步，执行生成代码里把 helper 返回值写回 pc 的指令
p/x $env->pc                # 应等于进入前的 sepc，即 ecall 的下一条指令
p/x $env->mstatus           # SIE = 旧 SPIE，SPIE = 0（本机 QEMU 4.1.1 实现），SPP = U
```

QEMU 源码对应：

| 阶段 | 文件与函数 | 关键行为 |
| --- | --- | --- |
| 翻译阶段 | `target/riscv/insn_trans/trans_privileged.inc.c` 的 `trans_sret()` | 生成 `gen_helper_sret(cpu_pc, cpu_env, cpu_pc)` 并 `exit_tb()` |
| 执行 helper | `target/riscv/op_helper.c` 的 `helper_sret()` | 取 `retpc = env->sepc`；`mstatus.SIE = mstatus.SPIE`、`SPIE = 0`（本机 QEMU 4.1.1 实现，新版 QEMU 改为置 1）、`SPP = U`；`riscv_cpu_set_mode(env, prev_priv)` 恢复特权级；返回 `retpc` 写入 `cpu_pc` |

观察结束后：

```gdb
# 两个 GDB 都要清理断点，避免后续执行被反复打断
delete
continue
```

guest GDB 中再检查用户程序 `a0` 是否得到系统调用返回值（如 `yield` 返回 0），即完成一次 U→S→U 的闭环。

---

## 8. 双重 GDB 的状态配合（最容易混乱的地方）

- QEMU 是单线程主循环（TCG 模式），任一 GDB 让 QEMU 停下，两个 GDB 看到的都是同一个「已停止」的 QEMU。
- 规律：**谁执行 `continue`/`si`，谁就在驱动 QEMU**。另一个 GDB 只在断点命中时抢到控制权。
- 典型顺序：guest GDB `si` 执行 ecall → host GDB 命中断点 → 在 host GDB 里 `finish`/`continue` → guest GDB 恢复可控。
- 如果 host GDB 显示 `Continuing` 而 guest 已停，说明 QEMU 被 guest GDB 的断点停住了；要先在 guest 里 `continue`。
- 如果 host GDB 迟迟不回提示符，从终端 C 执行 `pkill -INT -x gdb` 中断 QEMU 主循环，再检查断点与调用栈。

---

## 9. 常见问题排查

| 现象 | 原因 | 处理 |
| --- | --- | --- |
| `No source file named user/libs/syscall.c`，断点变 pending | 只加载了内核符号 | `add-symbol-file obj/__user_yield.out` 后重新打断点 |
| `add-symbol-file` 后仍无法解析用户函数 | 用户库函数被内联（`syscall` 是 `static inline`） | 直接按 `user/libs/syscall.c` 行号或反汇编出的 `ecall` 地址打断点 |
| host GDB 提示 `No symbol table` / 无法按函数名断点 | 用了 `/opt` 下 stripped 的 QEMU | 改用 `/home/luoisa/qemu-4.1.1/riscv64-softmmu/qemu-system-riscv64` |
| attach 报 `ptrace: Operation not permitted` | `ptrace_scope = 1` | `sudo gdb -p` 或临时设 `ptrace_scope = 0`，或用方式 A |
| 断点不触发 | 程序没执行到；地址写错；TB 已翻译 | `info break` 检查命中次数；确认用的是 `make build-yield` 后的镜像；**不要用** `cs->exception_index == 8` 条件断点（入口 `cs` 被优化掉，会报 optimized out），改下到 `cpu_helper.c:562` |
| 一开始就在定时器/异常上频繁停下 | `cpu_helper.c:562` 对所有委托到 S 态的 trap 生效 | 命中后 `p/x env->scause`，只留 `0x8`（U 态 ecall）那次，其余 `continue` 跳过；定时器是 `0x8000000000000005` |
| `p env->priv` 报 `value has been optimized out` | 断点下在了 `riscv_cpu_do_interrupt` / `helper_sret` 的函数入口，`env` 被 `-O2` 优化掉 | 把断点下移到函数体内 `env` 已使用的行：ecall 用 `cpu_helper.c:562`（`-O2` 下实际落在第 564 行），sret 用 `op_helper.c:80` |
| `break kern_entry` 后 `continue` 一直 `Continuing.`，断点不命中 | QEMU gdbstub 的断点按 guest PC 匹配；`kern_entry` 是在物理地址 `0x80200000` 处执行的（satp 在它内部才打开，之后 jr 到虚拟地址），PC 从未等于虚拟地址 `0xffffffffc0200000`，断点不是“插不进去”而是“等不到” | 改用物理地址 `break *0x80200000` 确认连接；MMU 开启后的符号（`syscall.c:20`、`trapentry.S:154`）用虚拟地址断即可 |
| `si`/`continue` 报 `Cannot insert breakpoint 1: Cannot access memory at address 0x80200000`，随后 `Command aborted` | `break *0x80200000` 是物理地址断点，MMU 开启后该地址在当前地址空间不可访问；gdb 重新插入断点时会访问它（remote 日志 `m80200000,40` → `E14`） | 命中 `0x80200000` 确认连接后立刻 `delete 1` 删掉它 |
| host 下了 `break cpu_helper.c:562` 但 `si` 后 host 不停 | `run` 后 host 命令行不读输入（终端输入会送给 QEMU 串口），敲的 `break` 没被执行 | 先从终端 C 执行 `pkill -INT -x gdb` 拿 host 的 `(gdb)` 提示符，再下断点，确认 `Breakpoint N at` 后 `continue`，再回 guest `si` |
| guest `sret` 断点一直打不到 | 选用了 `exit` 程序，`do_exit()` 不返回 | 换 `yield`/`getpid` 等会返回的系统调用 |
| 两个 GDB 互相「卡住」 | 一方停住 QEMU，另一方在等待 | 先确认谁在 `Continuing`，由持有控制权的一方 `continue`/`si` |

---

## 10. TCG 与 Lab2 地址翻译实验的联系

- QEMU 不是逐条解释 guest 指令，而是把一段 guest 代码翻译成宿主机器码（TranslationBlock, TB）后缓存执行。`ecall` 翻译结果是「调用 `helper_raise_exception` + 结束 TB」，`sret` 翻译结果是「调用 `helper_sret` + 结束 TB」。所以我们在 host GDB 里看到的是 helper 与陷入处理函数，而不是一条条 guest 指令。
- TB 只翻译一次，后续命中缓存。guest 断点的实现方式是 gdbstub 把 `Z0` 断点登记为 QEMU 内部的 CPU breakpoint，执行每个 TB 前按 guest PC 检查，**不往 guest 内存写 `ebreak`**；所以下断点时 MMU 未开也能命中。只有 gdb 直接写 guest 内存（例如加载二进制/改代码）时，才需要让相关 TB 失效。
- `break kern_entry` 必须用物理地址，也是 TCG 语义的体现：`satp` 的切换只对之后新翻译/执行的代码生效；`kern_entry` 里从 `csrw satp` 到 `jr kern_init` 的代码早已在物理地址 `0x80200000` 的 TB 中翻译并连续执行，PC 一直是物理地址（实测 `0x80200000→0x80200038`），直到 `jr` 才跳到虚拟地址。
- Lab2 观察的「虚拟地址 → 物理地址」发生在访存路径上：TCG 生成的访存指令进入 QEMU 的 softmmu，TLB 未命中时调用 `riscv_cpu_tlb_fill()` 走页表遍历。它与本次 `ecall/sret` 同属「TCG 翻译 + 运行时 helper/异常路径」这一套机制：前者看的是**访存翻译**，后者看的是**特权级与控制流切换**。
- 可以顺手对照的源码：`accel/tcg/translate-all.c`（`tb_gen_code` 生成 TB）、`accel/tcg/cpu-exec.c`（`cpu_tb_exec` 执行 TB）、`tcg/tcg.c`（TCG 中间表示与后端）。

---

## 11. 建议记录的实验内容（供报告使用）

1. **操作时间线表**：终端/命令/停在哪条指令/观察到的寄存器或变量。
2. **两组关键观察值**：
   - ecall 前：`a0` 调用号、`sp`、`pc`；ecall 后：`sepc`、`scause`、`stvec`、`priv`、`mstatus` 的 SPP/SPIE/SIE。
   - sret 前：`sepc`、`mstatus`；sret 后：`pc`、`priv`、`mstatus`。
3. **QEMU 源码笔记**：`trans_ecall` / `trans_sret`、`helper_raise_exception`、`riscv_cpu_do_interrupt`、`helper_sret` 四个位置各做了什么。
4. **抓马细节**：pending breakpoint、内联函数打不上断点、stripped QEMU 无符号、两个 GDB 互相等待等。
5. **AI 协作记录**：当时的问题、给出的提示词、模型的建议、自己如何验证建议是否有效。
