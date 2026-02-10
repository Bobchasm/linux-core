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

#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/sysmacros.h>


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

void ls_printSimHelp()
{
    printf("  ls [options]        List directory contents\n");
    printf("    -a, -A, -l, -h, -F, -G, --help\n");
}

void sim_ls(const char *dirname, int is_a_opt, int is_A_opt, int is_l_opt, int is_h_opt, int is_F_opt, int is_G_opt) 
{
    DIR *dir;
    struct dirent *entry;
    struct stat st;
    int total_blocks = 0;
    int file_count = 0;
    int displayed_count = 0;
    
    dir = opendir(dirname);
    if (!dir) 
    {
        printf("ls: cannot open directory '%s': %s\n", dirname, strerror(errno));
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
                
            // 构建完整路径用于 stat
            char fullpath[PATH_MAX];
            snprintf(fullpath, sizeof(fullpath), "%s/%s", dirname, entry->d_name);
            
            if (stat(fullpath, &st) == 0) 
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

        // 构建完整路径
        char fullpath[PATH_MAX];
        snprintf(fullpath, sizeof(fullpath), "%s/%s", dirname, entry->d_name);
        
        // 获取文件信息
        int stat_ok = (stat(fullpath, &st) == 0);
        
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
                printf(" %-8u", (unsigned int)st.st_uid);
                
            if (grp)
                printf(" %-8s", grp->gr_name);
            else
                printf(" %-8u", (unsigned int)st.st_gid);
            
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
                    printf(" %8lu", (unsigned long)st.st_size);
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

void excute_ls(int argc, char *args[10])
{
    int is_a_opt = 0;   // 所有文件和目录
    int is_A_opt = 0;   // 排除 . , .. 的所有文件和目录
    int is_l_opt = 0;   // 详细列表信息
    int is_h_opt = 0;   // 可读格式的文件大小
    int is_F_opt = 0;   // 文件名后添加类型标识符
    int is_G_opt = 0;   // 启用彩色输出(直接默认设为1了)
    int help = 0;
    
    // 存储要列出的目录
    char *directories[10];
    int dir_count = 0;
    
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
        {
            if (dir_count < 10)
                directories[dir_count++] = args[i];
            else 
            {
                printf("ls: too many directories specified\n");
                return;
            }
        }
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
    
    if (dir_count == 0)
        directories[dir_count++] = ".";
    
    for (i = 0; i < dir_count; i++) 
    {
        if (dir_count > 1)
            printf("\n%s:\n", directories[i]);
        
        struct stat st;
        if (stat(directories[i], &st) == 0) 
        {
            if (S_ISDIR(st.st_mode)) 
                sim_ls(directories[i], is_a_opt, is_A_opt, is_l_opt, is_h_opt, is_F_opt, 1);

            else 
            {
                // 文件直接显示文件名
                if (is_l_opt) 
                {
                    // 长格式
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
                    
                    printf(" %2lu", st.st_nlink);
                    
                    struct passwd *pwd = getpwuid(st.st_uid);
                    struct group *grp = getgrgid(st.st_gid);
                    
                    if (pwd)
                        printf(" %-8s", pwd->pw_name);
                    else
                        printf(" %-8u", (unsigned int)st.st_uid);
                        
                    if (grp)
                        printf(" %-8s", grp->gr_name);
                    else
                        printf(" %-8u", (unsigned int)st.st_gid);
                    
                    if (S_ISDIR(st.st_mode))
                        printf("       -");
                    else if (S_ISCHR(st.st_mode) || S_ISBLK(st.st_mode))
                        printf(" %3u,%3u", major(st.st_rdev), minor(st.st_rdev));
                    else 
                    {
                        if (is_h_opt)
                            printf(" %8s", opt_h(st.st_size));
                        else
                            printf(" %8lu", (unsigned long)st.st_size);
                    }
                    
                    char time_buf[20];
                    time_t now = time(NULL);
                    struct tm *mod_time = localtime(&st.st_mtime);
                    
                    if (now - st.st_mtime > 15552000)
                        strftime(time_buf, sizeof(time_buf), "%b %d  %Y", mod_time);
                    else
                        strftime(time_buf, sizeof(time_buf), "%b %d %H:%M", mod_time);
                    printf(" %s", time_buf);
                    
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
                            
                        printf(" %s%s\033[0m", color_code, directories[i]);
                    }
                    else
                        printf(" %s", directories[i]);
                    
                    if (is_F_opt)
                        printf("%s", get_classify_suffix(st.st_mode));
                    
                    printf("\n");
                } 
                else 
                {
                    // 短格式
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
                            
                        printf("%s%s\033[0m", color_code, directories[i]);
                    } 
                    else
                        printf("%s", directories[i]);
                    
                    if (is_F_opt)
                        printf("%s", get_classify_suffix(st.st_mode));
                    
                    printf("\n");
                }
            }
        } 
        else
            printf("ls: cannot access '%s': %s\n", directories[i], strerror(errno));
    }
}