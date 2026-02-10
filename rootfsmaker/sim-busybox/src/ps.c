#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <dirent.h>
#include <ctype.h>
#include <errno.h>

void ps_help(void) 
{
    printf("Usage: ps [OPTION]...\n");
    printf("Display information about processes.\n\n");
    printf("Options:\n");
    printf("  -e       show all processes\n");
    printf("  -f       full format listing\n");
    printf("  -l       long format listing\n");
    printf("  --help   display this help\n");
    printf("\n");
    printf("Note: This is a simplified version reading from /proc\n");
}

void ps_printSimHelp()
{
    printf("  ps [options]        Display information about processes\n");
    printf("     -e, -f, -l, --help\n");
}


// 读取进程信息
int read_proc_info(pid_t pid, char *comm, char *state, pid_t *ppid, uid_t *uid) 
{
    char path[64];
    snprintf(path, sizeof(path), "/proc/%d/stat", pid);
    
    FILE *f = fopen(path, "r");
    if (!f)
        return -1;
    
    // pid (comm) state ppid ...
    fscanf(f, "%*d (%[^)]) %c %d", comm, state, ppid);
    
    fclose(f);
    
    snprintf(path, sizeof(path), "/proc/%d/status", pid);
    f = fopen(path, "r");
    if (f) 
    {
        char line[256];
        while (fgets(line, sizeof(line), f)) 
        {
            if (strncmp(line, "Uid:", 4) == 0) 
            {
                sscanf(line + 4, "%*d %*d %*d %d", uid);
                break;
            }
        }
        fclose(f);
    }
    
    return 0;
}

/* 获取用户名 */
const char *get_username(uid_t uid) 
{
    static char buf[16];
    if (uid == 0)
        return "root";
    else 
    {
        snprintf(buf, sizeof(buf), "%d", uid);
        return buf;
    }
}

void execute_ps(int argc, char *args[10])
{
    int e_flag = 0;      // -e 显示所有进程
    int f_flag = 0;      // -f 完整格式
    int l_flag = 0;      // -l 长格式
    int help_flag = 0;
    int i;
    
    for (i = 1; i < argc; i++) 
    {
        if (strcmp(args[i], "-e") == 0) 
            e_flag = 1;
        else if (strcmp(args[i], "-f") == 0) 
            f_flag = 1;
        else if (strcmp(args[i], "-l") == 0) 
            l_flag = 1;
        else if (strcmp(args[i], "--help") == 0) 
            help_flag = 1;
        else if (args[i][0] == '-') 
        {
            int j;
            for (j = 1; args[i][j] != '\0'; j++) 
            {
                switch (args[i][j]) 
                {
                    case 'e': e_flag = 1; break;
                    case 'f': f_flag = 1; break;
                    case 'l': l_flag = 1; break;
                    default:
                        printf("ps: invalid option -- '%c'\n", args[i][j]);
                        printf("Try 'ps --help' for more information.\n");
                        return;
                }
            }
        } 
        else 
        {
            printf("ps: extra operand '%s'\n", args[i]);
            printf("Try 'ps --help' for more information.\n");
            return;
        }
    }
    
    if (help_flag) 
    {
        ps_help();
        return;
    }
    
    DIR *proc_dir = opendir("/proc");
    if (!proc_dir) 
    {
        printf("ps: cannot open /proc: %s\n", strerror(errno));
        return;
    }
    
    if (f_flag) 
        printf("UID        PID  PPID  STIME TTY          TIME CMD\n");
    else if (l_flag) 
        printf("F S   UID   PID  PPID  C PRI  NI ADDR SZ WCHAN  TTY          TIME CMD\n");
    else 
        printf("  PID TTY          TIME CMD\n");
    
    struct dirent *entry;
    int count = 0;
    
    while ((entry = readdir(proc_dir)) != NULL) 
    {
        // 检查是否是进程目录
        int is_pid = 1;
        int j;
        for (j = 0; entry->d_name[j]; j++) 
        {
            if (!isdigit(entry->d_name[j])) 
            {
                is_pid = 0;
                break;
            }
        }
        
        if (!is_pid)
            continue;
        
        pid_t pid = atoi(entry->d_name);
        
        // 总是显示进程属于当前用户
        if (!e_flag) {}
        
        // 读取进程信息
        char comm[256];
        char state;
        pid_t ppid;
        uid_t uid = 0;
        
        if (read_proc_info(pid, comm, &state, &ppid, &uid) == -1) 
            continue; // 进程可能已结束
        
        const char *username = get_username(uid);
        

        if (f_flag) 
            printf("%-9s %5d %5d      ? pts/0    00:00:00 %s\n", username, pid, ppid, comm);
        else if (l_flag) 
            printf("0 %c %5d %5d %5d  0  80   0 -     0 -      pts/0    00:00:00 %s\n", state, uid, pid, ppid, comm);
        else 
            printf("%5d pts/0    00:00:00 %s\n", pid, comm);
        
        count++;
    }
    
    closedir(proc_dir);
    
    if (count == 0) 
        printf("ps: no processes found\n");
}