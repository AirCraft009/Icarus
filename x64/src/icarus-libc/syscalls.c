//
// Created by Mxsxll on 6.11.2026.
//
/*
 * Icarus syscall stubs for newlib.
 *
 * newlib's POSIX layer (read(), write(), open(), malloc() via sbrk, ...) ends up
 * calling the underscore-prefixed functions in this file. Every stub currently
 * just fails with ENOSYS. Replace the body with the real Icarus syscall as you
 * connect them.
 */
#include <errno.h>
#include <stddef.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/times.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include "syscalls_definitions.h"
#include <stdint.h>

static inline uint64_t icarus_syscall5(uint64_t number, uint64_t first, uint64_t second, uint64_t third, uint64_t fourth, uint64_t fifth)
{
    register long rfourth __asm__("r10") = fourth;
    register long rfifth __asm__("r8") = fifth;
    uint64_t result;
    __asm__ volatile ("syscall"
                      : "=a"(result)
                      : "a"(number), "D"(first), "S"(second), "d"(third), "r"(rfourth), "r"(rfifth)
                      : "rcx", "r11", "memory");
    return result;
}

void empty_call () {
    icarus_syscall5(SYS_EMPTY, 0,0,0, 0, 0);
}

static int fail(int error_code)
{
    errno = error_code;
    return -1;
}


// Process

void _exit(int status)
{
    icarus_syscall5(SYS_EXIT_PROCESS, status, 0, 0, 0, 0);
    for (;;) { }
}

pid_t _getpid(void)
{
    uint64_t pid = icarus_syscall5(SYS_GET_PID, 0, 0, 0, 0, 0);
    if (pid == 0)
        return fail(EPERM);
    return pid;
}

int _kill(pid_t pid, int signal_number)
{
    (void)pid;
    (void)signal_number;                //TODO: impl real signals
    return icarus_syscall5(SYS_KILL, pid, signal_number, 0, 0, 0);
}

pid_t _fork(void)
{
    return fail(ENOSYS);
}

int _execve(const char *path, char *const argv[], char *const envp[])
{
    (void)path;
    (void)argv;
    (void)envp;
    return fail(ENOSYS);
}

pid_t _wait(int *status)
{
    (void)status;
    return fail(ENOSYS);
}

/* Files */

int _open(const char *path, int flags, ...)
{
    (void)path;
    (void)flags;
    return fail(ENOSYS);
}

int _close(int fd)
{
    (void)fd;
    return fail(ENOSYS);
}

_READ_WRITE_RETURN_TYPE _read(int fd, void *buffer, size_t length)
{
    (void)fd;
    (void)buffer;
    (void)length;
    return icarus_syscall5(SYS_READ, fd, (uint64_t) buffer, length, 0, 0);
}

_READ_WRITE_RETURN_TYPE _write(int fd, const void *buffer, size_t length)
{
    (void)fd;
    (void)buffer;
    (void)length;
    return icarus_syscall5(SYS_WRITE, fd, (uint64_t) buffer, length, 0, 0);
}

_off_t _lseek(int fd, _off_t offset, int whence)
{
    (void)fd;
    (void)offset;
    (void)whence;
    return fail(ENOSYS);
}

int _fstat(int fd, struct stat *status)
{
    (void)fd;
    (void)status;
    return fail(ENOSYS);
}

int _stat(const char *path, struct stat *status)
{
    (void)path;
    (void)status;
    return fail(ENOSYS);
}

int _isatty(int fd)
{
    (void)fd;
    errno = ENOSYS;
    return 0;
}

int _link(const char *old_path, const char *new_path)
{
    (void)old_path;
    (void)new_path;
    return fail(ENOSYS);
}

int _unlink(const char *path)
{
    (void)path;
    return fail(ENOSYS);
}

/* Memory (malloc grows the heap through this) */

void *_sbrk(ptrdiff_t increment)
{
    (void)increment;
    errno = ENOMEM;
    return (void *)-1;
}

/* Time and randomness */

clock_t _times(struct tms *buffer)
{
    (void)buffer;
    return (clock_t)fail(ENOSYS);
}

int _gettimeofday(struct timeval *time_value, void *timezone_pointer)
{
    (void)time_value;
    (void)timezone_pointer;
    return fail(ENOSYS);
}

int _getentropy(void *buffer, size_t length)
{
    (void)buffer;
    (void)length;
    return fail(ENOSYS);
}