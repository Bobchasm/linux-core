#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>

#include <sys/stat.h>
#include <sys/types.h>

void mkdir_help(void) 
{
    printf("Usage: mkdir [OPTION]... DIRECTORY...\n");
    printf("Create the DIRECTORY(ies), if they do not already exist.\n\n");
    printf("Options:\n");
    printf("  -p         create parent directories as needed\n");
    printf("  -m MODE    set file mode (as in chmod)\n");
    printf("  -v         print a message for each created directory\n");
    printf("  --help     display this help\n");
}

void mkdir_printSimHelp()
{
    printf("  mkdir [options]        Create the DIRECTORY(ies), if they do not already exist\n");
    printf("     -p, -m, -v, --help\n");
}

/* 递归创建目录 */
int mkdir_recursive(const char *path, mode_t mode, int verbose) 
{
    char *path_copy = strdup(path);
    char *p = path_copy;
    
    // 跳过开头的 /
    while (*p == '/') p++;
    
    while (*p) 
    {
        // 查找下一个 /
        while (*p && *p != '/') p++;
        
        char saved = *p;
        *p = '\0';
        
        if (mkdir(path_copy, mode) == -1) 
        {
            if (errno != EEXIST) 
            {
                free(path_copy);
                return -1;
            }
        } 
        else if (verbose) 
            printf("mkdir: created directory '%s'\n", path_copy);
        
        if (saved == '/') 
        {
            *p = saved;
            p++;
        }
    }
    
    free(path_copy);
    return 0;
}

void execute_mkdir(int argc, char *args[10])
{
    int p_flag = 0;      // -p 创建父目录
    int v_flag = 0;      // -v 显示详细信息
    int m_flag = 0;      // -m 设置权限
    mode_t mode = 0755;  // 默认权限
    int help_flag = 0;
    int i;
    
    // 参数解析
    for (i = 1; i < argc; i++) 
    {
        if (strcmp(args[i], "-p") == 0) 
            p_flag = 1;
        else if (strcmp(args[i], "-v") == 0) 
            v_flag = 1;
        else if (strcmp(args[i], "-m") == 0) 
        {
            m_flag = 1;
            if (i + 1 < argc) 
            {
                // 解析权限模式
                char *mode_str = args[++i];
                if (mode_str[0] >= '0' && mode_str[0] <= '7') 
                    mode = strtol(mode_str, NULL, 8);
                else 
                {
                    printf("mkdir: invalid mode '%s'\n", mode_str);
                    return;
                }
            } 
            else 
            {
                printf("mkdir: option requires an argument -- 'm'\n");
                return;
            }
        } 
        else if (strcmp(args[i], "--help") == 0) 
            help_flag = 1;
        else if (args[i][0] == '-') 
        {
            int j;
            for (j = 1; args[i][j] != '\0'; j++) 
            {
                switch (args[i][j]) 
                {
                    case 'p': p_flag = 1; break;
                    case 'v': v_flag = 1; break;
                    default:
                        printf("mkdir: invalid option -- '%c'\n", args[i][j]);
                        printf("Try 'mkdir --help' for more information.\n");
                        return;
                }
            }
        } 
        else 
            break;
    }
    
    if (help_flag) 
    {
        mkdir_help();
        return;
    }
    
    if (i == argc) 
    {
        printf("mkdir: missing operand\n");
        printf("Try 'mkdir --help' for more information.\n");
        return;
    }
    
    int success = 1;
    for (; i < argc; i++) 
    {
        if (p_flag) 
        {
            if (mkdir_recursive(args[i], mode, v_flag) == -1) 
            {
                printf("mkdir: cannot create directory '%s': %s\n", args[i], strerror(errno));
                success = 0;
            }
        } 
        else 
        {
            if (mkdir(args[i], mode) == -1) 
            {
                printf("mkdir: cannot create directory '%s': %s\n", args[i], strerror(errno));
                success = 0;
            } 
            else if (v_flag) 
                printf("mkdir: created directory '%s'\n", args[i]);
        }
    }
}