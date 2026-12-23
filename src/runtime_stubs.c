void _init(void) {}
void _fini(void) {}

#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>

int mkdir(const char *path, mode_t mode)
{
    (void)path;
    (void)mode;
    errno = ENOSYS;
    return -1;
}
