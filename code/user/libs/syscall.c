#include <defs.h>
#include <unistd.h>
#include <syscall.h>

static inline int
syscall(int64_t num, uint64_t arg1, uint64_t arg2, uint64_t arg3,
        uint64_t arg4, uint64_t arg5)
{
    register intptr_t a0 asm("a0") = (intptr_t)num;
    register uintptr_t a1 asm("a1") = (uintptr_t)arg1;
    register uintptr_t a2 asm("a2") = (uintptr_t)arg2;
    register uintptr_t a3 asm("a3") = (uintptr_t)arg3;
    register uintptr_t a4 asm("a4") = (uintptr_t)arg4;
    register uintptr_t a5 asm("a5") = (uintptr_t)arg5;

    asm volatile("ecall"
                 : "+r"(a0)
                 : "r"(a1), "r"(a2), "r"(a3), "r"(a4), "r"(a5)
                 : "memory");
    return (int)a0;
}

int
sys_exit(int64_t error_code) {
    return syscall(SYS_exit, (uint64_t)error_code, 0, 0, 0, 0);
}

int
sys_fork(void) {
    return syscall(SYS_fork, 0, 0, 0, 0, 0);
}

int
sys_wait(int64_t pid, int *store) {
    return syscall(SYS_wait, (uint64_t)pid, (uintptr_t)store, 0, 0, 0);
}

int
sys_yield(void) {
    return syscall(SYS_yield, 0, 0, 0, 0, 0);
}

int
sys_kill(int64_t pid) {
    return syscall(SYS_kill, (uint64_t)pid, 0, 0, 0, 0);
}

int
sys_getpid(void) {
    return syscall(SYS_getpid, 0, 0, 0, 0, 0);
}

int
sys_putc(int64_t c) {
    return syscall(SYS_putc, (uint64_t)c, 0, 0, 0, 0);
}

int
sys_pgdir(void) {
    return syscall(SYS_pgdir, 0, 0, 0, 0, 0);
}

int
sys_gettime(void) {
    return syscall(SYS_gettime, 0, 0, 0, 0, 0);
}

void
sys_lab6_set_priority(uint64_t priority)
{
    (void)syscall(SYS_lab6_set_priority, priority, 0, 0, 0, 0);
}

// ==================== 吴佳璐新增：设置预计执行长度的用户态封装 ====================
void
sys_lab6_set_burst(uint64_t burst)
{
    (void)syscall(SYS_lab6_set_burst, burst, 0, 0, 0, 0);
}
// ==================== 吴佳璐新增结束 ====================
