#include <unistd.h>
#include <proc.h>
#include <syscall.h>
#include <trap.h>
#include <stdio.h>
#include <pmm.h>
#include <assert.h>
#include <clock.h>
#include <error.h>

//lab5 请补充你在lab5中的代码
//lab5 function1 2412084
static int sys_exit(uint64_t arg[]);
static int sys_fork(uint64_t arg[]);
static int sys_wait(uint64_t arg[]);
static int sys_exec(uint64_t arg[]);
static int sys_yield(uint64_t arg[]);
static int sys_kill(uint64_t arg[]);
static int sys_getpid(uint64_t arg[]);
static int sys_putc(uint64_t arg[]);
static int sys_pgdir(uint64_t arg[]);
// ==================== 吴佳璐新增：作业长度系统调用声明 ====================
static int sys_lab6_set_burst(uint64_t arg[]);
// ==================== 吴佳璐新增结束 ====================


static int sys_gettime(uint64_t arg[]){
    return (int)ticks*10;
}
static int sys_lab6_set_priority(uint64_t arg[]){
    uint64_t priority = (uint64_t)arg[0];
    lab6_set_priority(priority);
    return 0;
}

// ==================== 吴佳璐新增：处理设置预计执行长度的系统调用 ====================
// arg[0] 是用户态传入的 burst 值，直接交给进程管理模块保存。
static int sys_lab6_set_burst(uint64_t arg[]){
    lab6_set_burst((uint32_t)arg[0]);
    return 0;
}
// ==================== 吴佳璐新增结束 ====================
static int (*syscalls[])(uint64_t arg[]) = {
    [SYS_exit]              sys_exit,
    [SYS_fork]              sys_fork,
    [SYS_wait]              sys_wait,
    [SYS_exec]              sys_exec,
    [SYS_yield]             sys_yield,
    [SYS_kill]              sys_kill,
    [SYS_getpid]            sys_getpid,
    [SYS_putc]              sys_putc,
    [SYS_pgdir]             sys_pgdir,
    [SYS_gettime]           sys_gettime,
    // ==================== 吴佳璐新增：作业长度系统调用表项 ====================
    [SYS_lab6_set_burst]    sys_lab6_set_burst,
    // ==================== 吴佳璐新增结束 ====================
    [SYS_lab6_set_priority]  sys_lab6_set_priority,
};

#define NUM_SYSCALLS        ((sizeof(syscalls)) / (sizeof(syscalls[0])))

//lab5 function1 2412084
// syscall - dispatch the saved a0-a5 from the current trapframe
void syscall(void)
{
    assert(current != NULL && current->tf != NULL);

    /* Save the frame once: do_execve() may update epc/sp in the same frame,
     * and the dispatcher must not overwrite those changes with an old copy. */
    struct trapframe *tf = current->tf;
    uint64_t num = tf->gpr.a0;
    uint64_t arg[5] = {
        tf->gpr.a1,
        tf->gpr.a2,
        tf->gpr.a3,
        tf->gpr.a4,
        tf->gpr.a5,
    };
    int ret = -E_INVAL;

    /* Keep the full register width while checking the number: an invalid
     * value with high bits set must not be truncated into a valid index. */
    if (num < NUM_SYSCALLS && syscalls[num] != NULL)
    {
        ret = syscalls[num](arg);
    }

    /* Sign-extend the int result to the register width.  Only a0 is written,
     * so do_execve()'s changes to epc and user sp are preserved. */
    tf->gpr.a0 = (uintptr_t)(intptr_t)ret;
}

static int sys_exit(uint64_t arg[])
{
    return do_exit((int)arg[0]);
}

static int sys_fork(uint64_t arg[])
{
    (void)arg;
    return do_fork(0, current->tf->gpr.sp, current->tf);
}

static int sys_wait(uint64_t arg[])
{
    int pid = (int)arg[0];
    int *store = (int *)(uintptr_t)arg[1];
    return do_wait(pid, store);
}

static int sys_exec(uint64_t arg[])
{
    const char *name = (const char *)(uintptr_t)arg[0];
    size_t len = (size_t)arg[1];
    unsigned char *binary = (unsigned char *)(uintptr_t)arg[2];
    size_t size = (size_t)arg[3];
    return do_execve(name, len, binary, size);
}

static int sys_yield(uint64_t arg[])
{
    (void)arg;
    return do_yield();
}

static int sys_kill(uint64_t arg[])
{
    return do_kill((int)arg[0]);
}

static int sys_getpid(uint64_t arg[])
{
    (void)arg;
    return current->pid;
}

static int sys_putc(uint64_t arg[])
{
    cputchar((int)arg[0]);
    return 0;
}

static int sys_pgdir(uint64_t arg[])
{
    (void)arg;
    print_pgdir();
    return 0;
}



