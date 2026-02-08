#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <dirent.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <pwd.h>
#include <grp.h>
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

/* 格式化文件大小 */
const char* opt_h(off_t size) 
{
    static char buf[16];
    const char* units[] = {"B", "K", "M", "G", "T"};
    int unit_index = 0;
    double fsize = size;
    
    while (fsize >= 1024 && unit_index < 4) 
    {
        fsize /= 1024;
        unit_index++;
    }
    
    if (unit_index == 0)
        snprintf(buf, sizeof(buf), "%ldB", size);
    else
        snprintf(buf, sizeof(buf), "%.1f%s", fsize, units[unit_index]);

    return buf;
}

/* 获取文件类型 */
char get_file_type_char(mode_t mode) 
{
    if (S_ISDIR(mode)) 
        return 'd';
    if (S_ISCHR(mode)) 
        return 'c';
    if (S_ISBLK(mode)) 
        return 'b';
    if (S_ISFIFO(mode)) 
        return 'p';
    if (S_ISLNK(mode)) 
        return 'l';
    if (S_ISSOCK(mode)) 
        return 's';
    return '-';
}

/* 获取文件后缀标识符 */
char* get_classify_suffix(mode_t mode) 
{
    if (S_ISDIR(mode)) 
        return "/";
    if (mode & (S_IXUSR | S_IXGRP | S_IXOTH)) 
        return "*";
    return "";
}

void sim_ls(int is_a_opt, int is_A_opt, int is_l_opt, int is_h_opt, int is_F_opt, int is_G_opt) 
{
    DIR *dir;
    struct dirent *entry;
    struct stat st;
    int total_blocks = 0;
    int file_count = 0;
    int displayed_count = 0;
    
    dir = opendir(".");
    if (!dir) 
    {
        printf("ls: cannot open directory: %s\n", strerror(errno));
        return;
    }

    // 统计文件并计算总块数
    if (is_l_opt) 
    {
        while ((entry = readdir(dir)) != NULL) 
        {
            if (!is_a_opt && !is_A_opt && entry->d_name[0] == '.')
                continue;
            if (is_A_opt && (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0))
                continue;
                
            if (stat(entry->d_name, &st) == 0) 
            {
                total_blocks += st.st_blocks;
                file_count++;
            }
        }
        rewinddir(dir);
        printf("total %d\n", total_blocks / 2); // 1K 块
    }

    // 显示文件列表
    while ((entry = readdir(dir)) != NULL) 
    {
        // 过滤隐藏文件
        if (!is_a_opt && !is_A_opt && entry->d_name[0] == '.')
            continue;
        if (is_A_opt && (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0))
            continue;

        // 获取文件信息
        int stat_ok = (stat(entry->d_name, &st) == 0);
        
        if (is_l_opt && stat_ok) 
        {
            // 长格式显示
            char type_char = get_file_type_char(st.st_mode);
            printf("%c", type_char);
            printf((st.st_mode & S_IRUSR) ? "r" : "-");
            printf((st.st_mode & S_IWUSR) ? "w" : "-");
            printf((st.st_mode & S_IXUSR) ? "x" : "-");
            printf((st.st_mode & S_IRGRP) ? "r" : "-");
            printf((st.st_mode & S_IWGRP) ? "w" : "-");
            printf((st.st_mode & S_IXGRP) ? "x" : "-");
            printf((st.st_mode & S_IROTH) ? "r" : "-");
            printf((st.st_mode & S_IWOTH) ? "w" : "-");
            printf((st.st_mode & S_IXOTH) ? "x" : "-");
            
            // 链接数
            printf(" %2lu", st.st_nlink);
            
            // 所有者和组
            struct passwd *pwd = getpwuid(st.st_uid);
            struct group *grp = getgrgid(st.st_gid);
            
            if (pwd)
                printf(" %-8s", pwd->pw_name);
            else
                printf(" %-8u", st.st_uid);
                
            if (grp)
                printf(" %-8s", grp->gr_name);
            else
                printf(" %-8u", st.st_gid);
            
            // 文件大小
            if (S_ISDIR(st.st_mode))
                printf("       -");
            else if (S_ISCHR(st.st_mode) || S_ISBLK(st.st_mode))
                printf(" %3u,%3u", major(st.st_rdev), minor(st.st_rdev));
            else 
            {
                if (is_h_opt)
                    printf(" %8s", opt_h(st.st_size));
                else
                    printf(" %8lu", st.st_size);
            }
            
            // 修改时间
            char time_buf[20];
            time_t now = time(NULL);
            struct tm *mod_time = localtime(&st.st_mtime);
            
            if (now - st.st_mtime > 15552000)
                strftime(time_buf, sizeof(time_buf), "%b %d  %Y", mod_time);
            else
                strftime(time_buf, sizeof(time_buf), "%b %d %H:%M", mod_time);
            printf(" %s", time_buf);
            
            // 文件名 
            if (is_G_opt) 
            {
                const char *color_code = "";
                if (S_ISDIR(st.st_mode))
                    color_code = "\033[1;34m";
                else if (S_ISLNK(st.st_mode))
                    color_code = "\033[1;36m";
                else if (st.st_mode & (S_IXUSR | S_IXGRP | S_IXOTH))
                    color_code = "\033[1;32m";
                else if (S_ISCHR(st.st_mode) || S_ISBLK(st.st_mode))
                    color_code = "\033[1;33m";
                    
                printf(" %s%s\033[0m", color_code, entry->d_name);
            }
            else
                printf(" %s", entry->d_name);
            
            // 分类后缀 
            if (is_F_opt)
                printf("%s", get_classify_suffix(st.st_mode));
            
            printf("\n");
            displayed_count++;
        } 
        else 
        {
            // 短格式显示
            if (is_G_opt && stat_ok) 
            {
                const char *color_code = "";
                if (S_ISDIR(st.st_mode))
                    color_code = "\033[1;34m";
                else if (S_ISLNK(st.st_mode))
                    color_code = "\033[1;36m";
                else if (st.st_mode & (S_IXUSR | S_IXGRP | S_IXOTH))
                    color_code = "\033[1;32m";
                else if (S_ISCHR(st.st_mode) || S_ISBLK(st.st_mode))
                    color_code = "\033[1;33m";
                    
                printf("%s%s\033[0m", color_code, entry->d_name);
            } 
            else
                printf("%s", entry->d_name);
            
            if (is_F_opt && stat_ok)
                printf("%s", get_classify_suffix(st.st_mode));
            
            printf("  ");
            displayed_count++;
        }
    }
    
    if (!is_l_opt && displayed_count > 0)
        printf("\n");

    closedir(dir);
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

    if (strcmp(args[0], "ls") == 0) 
    {
        int is_a_opt = 0;
        int is_A_opt = 0;
        int is_l_opt = 0;
        int is_h_opt = 0;
        int is_F_opt = 0;
        int is_G_opt = 0;
        int help = 0;

        int i;
        for (i = 1; i < argc; i++) 
        {
            if (strcmp(args[i], "-a") == 0)
                is_a_opt = 1;
            else if (strcmp(args[i], "-A") == 0)
                is_A_opt = 1;
            else if (strcmp(args[i], "-l") == 0)
                is_l_opt = 1;
            else if (strcmp(args[i], "-h") == 0)
                is_h_opt = 1;
            else if (strcmp(args[i], "-F") == 0)
                is_F_opt = 1;
            else if (strcmp(args[i], "-G") == 0)
                is_G_opt = 1;
            else if (strcmp(args[i], "--help") == 0)
                help = 1;
            else if (args[i][0] == '-') 
            {
                // 组合参数 
                int j;
                for (j = 1; args[i][j] != '\0'; j++) 
                {
                    switch (args[i][j]) 
                    {
                        case 'a': is_a_opt = 1; break;
                        case 'A': is_A_opt = 1; break;
                        case 'l': is_l_opt = 1; break;
                        case 'h': is_h_opt = 1; break;
                        case 'F': is_F_opt = 1; break;
                        case 'G': is_G_opt = 1; break;
                        default:
                            printf("ls: invalid option -- '%c'\n", args[i][j]);
                            printf("Try 'ls --help' for more information.\n");
                            return;
                    }
                }
            } 
            else
                printf("ls: directory '%s' not supported yet, using current directory\n", args[i]);
        }
        
        if (help) 
        {
            printf("Usage: ls [OPTION]... [FILE]...\n");
            printf("List directory contents.\n\n");
            printf("Options:\n");
            printf("  -a    do not ignore entries starting with .\n");
            printf("  -A    do not list implied . and ..\n");
            printf("  -l    use a long listing format\n");
            printf("  -h    with -l, print sizes like 1K 234M 2G etc.\n");
            printf("  -F    append indicator (one of */) to entries\n");
            printf("  -G    colorize the output\n");
            printf("  --help display this help\n");
            return;
        }
        
        sim_ls(is_a_opt, is_A_opt, is_l_opt, is_h_opt, is_F_opt, is_G_opt);
    } 
    else if (strcmp(args[0], "exit") == 0) 
    {
        // PID 1 不能退出，仅模拟
        printf("Exiting shell\n");
        for (;;) sleep(1);
    } 
    else if (strcmp(args[0], "help") == 0) 
    {
        printf("Available commands:\n");
        printf("  ls [options]        List directory contents\n");
        printf("    -a, -A, -l, -h, -F, -G, --help\n");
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

    printf("\n");
    printf("=====================================\n");
    printf("    Simple Shell (PID 1) Started    \n");
    printf("=====================================\n");
    printf("Type 'help' for available commands.\n");

    while (1) 
    {
        printf("# ");
        fflush(stdout);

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

    sim_shell();

    for (;;)
        sleep(1);

    return 0;
}