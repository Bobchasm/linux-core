#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <pwd.h>
#include <grp.h>
#include <errno.h>
#include <limits.h>

#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "_ls.h"
#include "_pwd.h"
#include "_clear.h"
#include "_cat.h"
#include "_mkdir.h"
#include "_touch.h"
#include "_rm.h"
#include "_cp.h"
#include "_mv.h"
#include "_echo.h"
#include "_grep.h"
#include "_find.h"
#include "_cd.h"
#include "_tree.h"

#include "_ps.h"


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



void parse_and_execute(char *cmd) 
{
    char *args[10];
    int argc = 0;
    char *token = strtok(cmd, " \t\n");

    while (token && argc < 10) 
    {
        args[argc++] = token;
        token = strtok(NULL, " \t\n");
    }
    if (argc == 0) return;

    args[argc] = NULL;


    /* 执行指令 */
    if (strcmp(args[0], "ls") == 0) 
        excute_ls(argc,args);
    else if (strcmp(args[0], "pwd") == 0)
        execute_pwd(argc,args);
    else if (strcmp(args[0], "clear") == 0)
        execute_clear(argc,args);
    else if (strcmp(args[0], "cat") == 0)
        execute_cat(argc,args);
    else if (strcmp(args[0], "mkdir") == 0)
        execute_mkdir(argc,args);
    else if (strcmp(args[0], "touch") == 0)
        execute_touch(argc,args);
    else if (strcmp(args[0], "rm") == 0)
        execute_rm(argc,args);
    else if (strcmp(args[0], "cp") == 0)
        execute_cp(argc,args);
    else if (strcmp(args[0], "mv") == 0)
        execute_mv(argc,args);
    else if (strcmp(args[0], "echo") == 0)
        execute_echo(argc,args);
    else if (strcmp(args[0], "grep") == 0)
        execute_grep(argc,args);
    else if (strcmp(args[0], "find") == 0)
        execute_find(argc,args);
    else if (strcmp(args[0], "cd") == 0)
        execute_cd(argc,args);
    else if (strcmp(args[0], "tree") == 0)
        execute_tree(argc,args);
    else if (strcmp(args[0], "ps") == 0)
        execute_ps(argc,args);

    else if (strcmp(args[0], "exit") == 0) 
    {
        // PID 1 不能退出，仅模拟
        printf("Exiting shell\n");
        for (;;) sleep(1);
    } 
    else if (strcmp(args[0], "help") == 0) 
    {
        // 支持命令(顺序主要按常用程度)
        printf("Available commands:\n");
        ls_printSimHelp();
        cd_printSimHelp();
        pwd_printSimHelp();
        clear_printSimHelp();
        cat_printSimHelp();
        echo_printSimHelp();
        mkdir_printSimHelp();
        rm_printSimHelp();
        cp_printSimHelp();
        mv_printSimHelp();
        touch_printSimHelp();
        grep_printSimHelp();
        find_printSimHelp();
        tree_printSimHelp();
        ps_printSimHelp();

        printf("  help                Show this help\n");
        printf("  exit                Exit shell\n");
    }
    else 
    {
        printf("Unknown command: %s\n", args[0]);
        printf("Type 'help' for available commands.\n");
    }
}

void sim_shell(void) 
{
    char buf[256];
    char cwd[PATH_MAX];

    printf("\n");
    printf("=====================================\n");
    printf("    Simple Shell (PID 1) Started    \n");
    printf("=====================================\n");
    printf("Type 'help' for available commands.\n");

    while (1) 
    {
        // 展示当前工作目录
        if (getcwd(cwd, sizeof(cwd)) != NULL)
            printf("[%s] # ", cwd);
        else 
            printf("[?] # ");
        

        if (fgets(buf, sizeof(buf), stdin) == NULL) 
        {
            clearerr(stdin);
            printf("\n");
            continue;
        }

        buf[strcspn(buf, "\n")] = 0;

        if (strlen(buf) == 0)
            continue;

        parse_and_execute(buf);
    }
}

int main(void)
{
    setup_stdio();

    early_mounts();

    printf("Hello World from glibc dynamic init!\n");
    fflush(stdout);

    // 模拟busybox程序
    sim_shell();

    for (;;)
        sleep(1);

    return 0;
}