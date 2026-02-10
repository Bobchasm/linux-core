#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <dirent.h>
#include <time.h>
#include <errno.h>
#include <unistd.h>
#include <fnmatch.h>

#include <sys/stat.h>
#include <sys/types.h>

#define MAX_DEPTH 100

void find_help(void) 
{
    printf("Usage: find [PATH]... [EXPRESSION]\n");
    printf("Search for files in a directory hierarchy.\n\n");
    printf("Basic expressions:\n");
    printf("  -name PATTERN   match file name with shell pattern\n");
    printf("  -type TYPE      match file type (f=file, d=directory)\n");
    printf("  -size [+-]SIZE  match file size (c=bytes, k=KB, M=MB)\n");
    printf("  -mtime DAYS     match modification time\n");
    printf("  --help          display this help\n");
}

void find_printSimHelp()
{
    printf("  find [options]        Search for files in a directory hierarchy\n");
    printf("    -name, -type, -size, -mtime, --help\n");
}

long parse_size(const char *size_str)
{
    char *endptr;
    long size = strtol(size_str, &endptr, 10);
    
    if (endptr == size_str)
        return -1;
    
    switch (*endptr) 
    {
        case 'c':  // bytes
        case 'b':
            break;
        case 'k':  // kilobytes
        case 'K':
            size *= 1024;
            break;
        case 'M':  // megabytes
            size *= 1024 * 1024;
            break;
        case 'G':  // gigabytes
            size *= 1024 * 1024 * 1024;
            break;
        case '\0':  // 默认字节
            break;
        default:
            return -1;
    }
    
    return size;
}

void find_recursive(const char *path, int depth, 
                    const char *name_pattern, int has_name,
                    char file_type, int has_type,
                    long min_size, long max_size, int has_size,
                    int mtime_days, int has_mtime)
{
    if (depth >= MAX_DEPTH)
        return;
    
    DIR *dir = opendir(path);
    if (!dir) 
    {
        if (errno != EACCES)
            fprintf(stderr, "find: cannot open '%s': %s\n", path, strerror(errno));
        return;
    }
    
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) 
    {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;
        
        char fullpath[1024];
        snprintf(fullpath, sizeof(fullpath), "%s/%s", path, entry->d_name);
        
        struct stat st;
        if (lstat(fullpath, &st) == -1)
            continue;  // 跳过无法stat的文件
        
        // 检查类型
        int type_matches = 1;
        if (has_type) 
        {
            switch (file_type) 
            {
                case 'f':
                    type_matches = S_ISREG(st.st_mode);
                    break;
                case 'd':
                    type_matches = S_ISDIR(st.st_mode);
                    break;
                case 'l':
                    type_matches = S_ISLNK(st.st_mode);
                    break;
                default:
                    type_matches = 0;
            }
        }
        
        if (!type_matches)
            continue;
        
        int name_matches = 1;
        if (has_name)
            name_matches = (fnmatch(name_pattern, entry->d_name, 0) == 0);
        
        if (!name_matches)
            continue;
        
        int size_matches = 1;
        if (has_size) 
        {
            if (min_size > 0 && max_size > 0)
                size_matches = (st.st_size >= min_size && st.st_size <= max_size);
            else if (min_size > 0)
                size_matches = (st.st_size >= min_size);
            else if (max_size > 0)
                size_matches = (st.st_size <= -max_size);  // -size 表示小于
        }
        
        if (!size_matches)
            continue;
        
        int time_matches = 1;
        if (has_mtime) 
        {
            time_t now = time(NULL);
            time_t file_time = st.st_mtime;
            time_t diff_days = (now - file_time) / (24 * 3600);
            
            if (mtime_days > 0)
                time_matches = (diff_days == mtime_days);  // -mtime n
            else if (mtime_days < 0)
                time_matches = (diff_days < -mtime_days);  // -mtime -n (n天内)
            else
                time_matches = (diff_days > 0);  // -mtime +n (n天前)
        }
        
        if (!time_matches)
            continue;
        
        printf("%s\n", fullpath);
        
        if (S_ISDIR(st.st_mode)) 
        {
            find_recursive(fullpath, depth + 1, 
                          name_pattern, has_name,
                          file_type, has_type,
                          min_size, max_size, has_size,
                          mtime_days, has_mtime);
        }
    }
    
    closedir(dir);
}

void execute_find(int argc, char *args[10])
{
    int help_flag = 0;
    char *start_dir = ".";
    
    char *name_pattern = NULL;
    int has_name = 0;
    char file_type = 0;
    int has_type = 0;
    long min_size = 0;
    long max_size = 0;
    int has_size = 0;
    int mtime_days = 0;
    int has_mtime = 0;
    
    int i = 1;
    
    // 解析起始目录
    if (argc > 1 && args[i][0] != '-') 
    {
        start_dir = args[i];
        i++;
    }
    
    // 解析表达式
    while (i < argc) 
    {
        if (strcmp(args[i], "-name") == 0) 
        {
            if (i + 1 < argc) 
            {
                name_pattern = args[++i];
                has_name = 1;
            } 
            else 
            {
                printf("find: missing argument to -name\n");
                return;
            }
        } 
        else if (strcmp(args[i], "-type") == 0) 
        {
            if (i + 1 < argc) 
            {
                file_type = args[++i][0];
                has_type = 1;
                if (file_type != 'f' && file_type != 'd' && file_type != 'l') 
                {
                    printf("find: unknown type '%c'\n", file_type);
                    return;
                }
            } 
            else 
            {
                printf("find: missing argument to -type\n");
                return;
            }
        } 
        else if (strcmp(args[i], "-size") == 0) 
        {
            if (i + 1 < argc) 
            {
                char *size_str = args[++i];
                long size = parse_size(size_str);
                
                if (size == -1) 
                {
                    printf("find: invalid size '%s'\n", size_str);
                    return;
                }
                
                if (size_str[0] == '+')
                    min_size = size;  // +100k -> >= 100KB
                else if (size_str[0] == '-')
                    max_size = -size; // -100k -> <= 100KB
                else 
                {
                    min_size = size;
                    max_size = size;
                }
                has_size = 1;
            } 
            else 
            {
                printf("find: missing argument to -size\n");
                return;
            }
        } 
        else if (strcmp(args[i], "-mtime") == 0) 
        {
            if (i + 1 < argc) 
            {
                mtime_days = atoi(args[++i]);
                has_mtime = 1;
            } 
            else 
            {
                printf("find: missing argument to -mtime\n");
                return;
            }
        } 
        else if (strcmp(args[i], "--help") == 0)
            help_flag = 1;
        else 
        {
            printf("find: unknown predicate '%s'\n", args[i]);
            return;
        }
        i++;
    }
    
    if (help_flag) 
    {
        find_help();
        return;
    }
    
    find_recursive(start_dir, 0, 
                  name_pattern, has_name,
                  file_type, has_type,
                  min_size, max_size, has_size,
                  mtime_days, has_mtime);
}