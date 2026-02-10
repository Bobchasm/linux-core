#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <dirent.h>
#include <errno.h>

#include <sys/stat.h>
#include <sys/types.h>


#define MAX_DEPTH 20  // 最大递归深度

void tree_help(void) 
{
    printf("Usage: tree [OPTION]... [DIRECTORY]\n");
    printf("List contents of directories in a tree-like format.\n\n");
    printf("Options:\n");
    printf("  -a         All files, include hidden files\n");
    printf("  -d         List directories only\n");
    printf("  -L level   Descend only level directories deep\n");
    printf("  --help     display this help\n");
}

void tree_printSimHelp()
{
    printf("  tree [options]        List contents of directories in a tree-like format\n");
    printf("     -a, -d, -L, --help\n");
}

// 递归打印目录树
void print_tree(const char *dirpath, int depth, int max_depth, int show_all, int dirs_only, int is_last[], int prefix_len)
{
    if (max_depth > 0 && depth >= max_depth)
        return;
    
    DIR *dir = opendir(dirpath);
    if (!dir)
    {
        if (errno == EACCES)
            printf("%*s[Permission denied]\n", prefix_len, "");
        else
            printf("%*s[Error opening directory]\n", prefix_len, "");
        return;
    }
    
    struct dirent **namelist;
    int n = scandir(dirpath, &namelist, NULL, alphasort);
    if (n < 0) 
    {
        closedir(dir);
        return;
    }
    
    int count = 0;
    int i;
    for (i = 0; i < n; i++) 
    {
        if (!show_all && namelist[i]->d_name[0] == '.') 
        {
            free(namelist[i]);
            continue;
        }
        if (dirs_only && namelist[i]->d_type != DT_DIR) 
        {
            free(namelist[i]);
            continue;
        }
        // 跳过 . 和 ..
        if (strcmp(namelist[i]->d_name, ".") == 0 || strcmp(namelist[i]->d_name, "..") == 0) 
        {
            free(namelist[i]);
            continue;
        }
        namelist[count++] = namelist[i];
    }
    
    // 排序后处理
    for (i = 0; i < count; i++) 
    {
        char fullpath[1024];
        snprintf(fullpath, sizeof(fullpath), "%s/%s", dirpath, namelist[i]->d_name);
        
        struct stat st;
        int is_dir = 0;
        if (lstat(fullpath, &st) == 0)
            is_dir = S_ISDIR(st.st_mode);
        
        if (depth > 0) 
        {
            int j;
            for (j = 0; j < depth; j++) 
            {
                if (is_last[j])
                    printf("    ");  // 父目录是最后一项
                else
                    printf("│   ");  // 父目录不是最后一项
            }
        }
        
        // 当前项的连接符
        if (i == count - 1)
            printf("└── ");
        else 
            printf("├── ");
        
        // 文件名
        printf("%s", namelist[i]->d_name);
        
        // 目录添加 /
        if (is_dir)
            printf("/");
        
        printf("\n");
        
        // 如果是目录且不是符号链接，递归处理
        if (is_dir && namelist[i]->d_type != DT_LNK) 
        {
            // 设置当前层级的状态
            is_last[depth] = (i == count - 1);
            
            // 递归打印子目录
            print_tree(fullpath, depth + 1, max_depth, show_all, dirs_only, is_last, 0);
        }
        
        free(namelist[i]);
    }
    
    free(namelist);
    closedir(dir);
}

void execute_tree(int argc, char *args[10])
{
    int a_flag = 0;      // -a 显示所有文件（包括隐藏文件）
    int d_flag = 0;      // -d 只显示目录
    int help_flag = 0;
    int max_depth = 0;   // -L 最大深度
    char *start_dir = ".";
    int i;
    
    // 参数解析
    for (i = 1; i < argc; i++) 
    {
        if (strcmp(args[i], "-a") == 0) 
            a_flag = 1; 
        else if (strcmp(args[i], "-d") == 0) 
            d_flag = 1;
        else if (strcmp(args[i], "-L") == 0) 
        {
            if (i + 1 < argc) 
            {
                max_depth = atoi(args[++i]);
                if (max_depth <= 0) 
                {
                    printf("tree: Invalid level, must be greater than 0.\n");
                    return;
                }
            } 
            else 
            {
                printf("tree: Option '-L' requires an argument.\n");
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
                    case 'a': a_flag = 1; break;
                    case 'd': d_flag = 1; break;
                    default:
                        printf("tree: invalid option -- '%c'\n", args[i][j]);
                        printf("Try 'tree --help' for more information.\n");
                        return;
                }
            }
        } 
        else 
        {
            start_dir = args[i];
            i++;
            break;
        }
    }
    
    if (help_flag) 
    {
        tree_help();
        return;
    }
    
    int dir_count = 0;
    int file_count = 0;
    
    int is_last[MAX_DEPTH] = {0};
    
    // 获取基目录名
    const char *basename = strrchr(start_dir, '/');
    if (basename && basename[1])
        printf("%s\n", basename + 1);
    else
        printf("%s\n", start_dir);
    
    print_tree(start_dir, 0, max_depth, a_flag, d_flag, is_last, 0);
    
}