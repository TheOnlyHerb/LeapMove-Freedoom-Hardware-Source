#include <sys/types.h>
#include <sys/stat.h>
#include <stdint.h>
#include <stddef.h>
#include <errno.h>

void _init(void) {}
void _fini(void) {}

int mkdir(const char *path, mode_t mode)
{
    (void)path;
    (void)mode;
    errno = ENOSYS;
    return -1;
}

/*
 * Newlib heap for the LeapMove application.
 * Heap starts at _end and cannot grow into the reserved stack.
 */
void *_sbrk(int incr)
{
    extern char _end;
    extern char __stack_bottom;

    static uintptr_t heap_end;

    const uintptr_t heap_start =
        ((uintptr_t)&_end + 7u) & ~(uintptr_t)7u;

    const uintptr_t heap_limit =
        (uintptr_t)&__stack_bottom;

    if (heap_end == 0)
        heap_end = heap_start;

    if (heap_end < heap_start || heap_end > heap_limit) {
        errno = ENOMEM;
        return (void *)-1;
    }

    uintptr_t next = heap_end;

    if (incr > 0) {
        uintptr_t amount =
            ((uintptr_t)incr + 7u) & ~(uintptr_t)7u;

        if (amount > heap_limit - heap_end) {
            errno = ENOMEM;
            return (void *)-1;
        }

        next = heap_end + amount;
    }
    else if (incr < 0) {
        uintptr_t amount =
            ((uintptr_t)(-(int64_t)incr) + 7u) & ~(uintptr_t)7u;

        if (amount > heap_end - heap_start) {
            errno = ENOMEM;
            return (void *)-1;
        }

        next = heap_end - amount;
    }

    uintptr_t previous = heap_end;
    heap_end = next;

    return (void *)previous;
}
