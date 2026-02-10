#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <errno.h>

static void setup_stdio(void)
{
    int fd = open("/dev/console", O_RDWR);
    if (fd < 0) {
        /* PID 1：不能 printf / perror，直接死 */
        _exit(1);
    }

    dup2(fd, 0);
    dup2(fd, 1);
    dup2(fd, 2);

    if (fd > 2)
        close(fd);
}

static void early_mounts(void)
{
    mkdir("/proc", 0555);
    mkdir("/sys",  0555);

    if (mount("proc", "/proc", "proc", 0, NULL) < 0)
        _exit(1);

    if (mount("sysfs", "/sys", "sysfs", 0, NULL) < 0)
        _exit(1);
}

int main(void)
{
    setup_stdio();

    early_mounts();

    printf("Hello World from glibc dynamic init!\n");
    fflush(stdout);

    /* PID 1 不能退出 */
    for (;;)
        sleep(1);

    return 0;
}
