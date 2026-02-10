#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <errno.h>

#include <sys/stat.h>
#include <sys/types.h>

#define BUFFER_SIZE 8192

void cp_help(void) 
{
    printf("Usage: cp [OPTION]... SOURCE DEST\n");
    printf("  or:  cp [OPTION]... SOURCE... DIRECTORY\n");
    printf("Copy SOURCE to DEST, or multiple SOURCE(s) to DIRECTORY.\n\n");
    printf("Options:\n");
    printf("  -r, -R   copy directories recursively\n");
    printf("  -f       force copy (overwrite existing)\n");
    printf("  -v       explain what is being done\n");
    printf("  -p       preserve file attributes (not fully implemented)\n");
    printf("  --help   display this help\n");
}

void cp_printSimHelp()
{
    printf("  cp [options]        Copy SOURCE to DEST\n");
    printf("     -r, -f, -v, -p, --help\n");
}


int copy_file(const char *src, const char *dst, int force, int verbose, int preserve) 
{
    if (verbose)
        printf("'%s' -> '%s'\n", src, dst);
    
    // 检查目标文件是否存在
    struct stat dst_st;
    if (stat(dst, &dst_st) == 0 && !force) 
    {
        printf("cp: overwrite '%s'? (y/n [n]) ", dst);
        // 直接拒绝覆盖
        printf("not overwritten\n");
        return 0;
    }
    
    int src_fd = open(src, O_RDONLY);
    if (src_fd == -1) 
    {
        printf("cp: cannot open '%s': %s\n", src, strerror(errno));
        return -1;
    }
    
    int dst_fd = open(dst, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (dst_fd == -1) 
    {
        printf("cp: cannot create '%s': %s\n", dst, strerror(errno));
        close(src_fd);
        return -1;
    }
    
    // 复制数据
    char buffer[BUFFER_SIZE];
    ssize_t bytes_read, bytes_written;
    
    while ((bytes_read = read(src_fd, buffer, sizeof(buffer))) > 0) 
    {
        bytes_written = write(dst_fd, buffer, bytes_read);
        if (bytes_written != bytes_read)
        {
            printf("cp: write error to '%s': %s\n", dst, strerror(errno));
            close(src_fd);
            close(dst_fd);
            return -1;
        }
    }
    
    if (bytes_read == -1)
        printf("cp: read error from '%s': %s\n", src, strerror(errno));
    
    close(src_fd);
    close(dst_fd);
    
    // 尝试保留属性（简化版）
    if (preserve) 
    {
        struct stat src_st;
        if (stat(src, &src_st) == 0)
            chmod(dst, src_st.st_mode & 07777);
    }
    
    return 0;
}

/* 递归复制目录 */
int copy_directory(const char *src, const char *dst, int force, int verbose, int preserve) 
{
    // 创建目标目录
    if (mkdir(dst, 0755) == -1 && errno != EEXIST) 
    {
        printf("cp: cannot create directory '%s': %s\n", dst, strerror(errno));
        return -1;
    }
    
    if (verbose)
        printf("'%s' -> '%s'\n", src, dst);
    
    DIR *dir = opendir(src);
    if (!dir) 
    {
        printf("cp: cannot open directory '%s': %s\n", src, strerror(errno));
        return -1;
    }
    
    struct dirent *entry;
    int has_error = 0;
    
    while ((entry = readdir(dir)) != NULL) 
    {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;
        
        char src_path[1024];
        char dst_path[1024];
        snprintf(src_path, sizeof(src_path), "%s/%s", src, entry->d_name);
        snprintf(dst_path, sizeof(dst_path), "%s/%s", dst, entry->d_name);
        
        struct stat st;
        if (lstat(src_path, &st) == -1) 
        {
            printf("cp: cannot stat '%s': %s\n", src_path, strerror(errno));
            has_error = 1;
            continue;
        }
        
        if (S_ISDIR(st.st_mode)) 
        {
            if (copy_directory(src_path, dst_path, force, verbose, preserve) == -1)
                has_error = 1;
        } 
        else 
        {
            if (copy_file(src_path, dst_path, force, verbose, preserve) == -1)
                has_error = 1;
        }
    }
    
    closedir(dir);
    return has_error ? -1 : 0;
}

void execute_cp(int argc, char *args[10])
{
    int r_flag = 0;      // -r 递归复制
    int f_flag = 0;      // -f 强制覆盖
    int v_flag = 0;      // -v 显示详细信息
    int p_flag = 0;      // -p 保留属性
    int help_flag = 0;
    int i;
    
    for (i = 1; i < argc; i++) 
    {
        if (strcmp(args[i], "-r") == 0 || strcmp(args[i], "-R") == 0) 
            r_flag = 1;
        else if (strcmp(args[i], "-f") == 0) 
            f_flag = 1;
        else if (strcmp(args[i], "-v") == 0) 
            v_flag = 1;
        else if (strcmp(args[i], "-p") == 0) 
            p_flag = 1;
        else if (strcmp(args[i], "--help") == 0) 
            help_flag = 1;
        else if (args[i][0] == '-') 
        {
            int j;
            for (j = 1; args[i][j] != '\0'; j++) 
            {
                switch (args[i][j]) 
                {
                    case 'r': 
                    case 'R': r_flag = 1; break;
                    case 'f': f_flag = 1; break;
                    case 'v': v_flag = 1; break;
                    case 'p': p_flag = 1; break;
                    default:
                        printf("cp: invalid option -- '%c'\n", args[i][j]);
                        printf("Try 'cp --help' for more information.\n");
                        return;
                }
            }
        } 
        else 
            break;
    }
    
    if (help_flag) 
    {
        cp_help();
        return;
    }
    
    if (argc - i < 2) 
    {
        printf("cp: missing file operand\n");
        printf("Try 'cp --help' for more information.\n");
        return;
    }
    
    char *sources[10];
    int source_count = 0;
    char *destination = NULL;
    
    for (; i < argc; i++) 
    {
        if (i == argc - 1) 
            destination = args[i];
        else if (source_count < 10) 
            sources[source_count++] = args[i];
        else 
        {
            printf("cp: too many source files\n");
            return;
        }
    }
    
    if (source_count == 0 || !destination) 
    {
        printf("cp: missing file operand\n");
        return;
    }
    
    struct stat dst_st;
    int dst_is_dir = 0;
    
    if (stat(destination, &dst_st) == 0)
        dst_is_dir = S_ISDIR(dst_st.st_mode);
    else if (errno == ENOENT) 
    {
        // 目标不存在
        if (source_count > 1) 
        {
            // 多个源文件，目标必须是目录
            printf("cp: target '%s' is not a directory\n", destination);
            return;
        }
    }
    
    if (source_count > 1 && !dst_is_dir) 
    {
        printf("cp: target '%s' is not a directory\n", destination);
        return;
    }
    
    int success = 1;
    
    int j;
    for (j = 0; j < source_count; j++) 
    {
        char *src = sources[j];
        char actual_dst[1024];
        
        if (dst_is_dir) 
        {
            // 在目录内创建同名文件
            const char *basename = strrchr(src, '/');
            if (basename)
                basename++;   // 跳过 '/'
            else
                basename = src;
            snprintf(actual_dst, sizeof(actual_dst), "%s/%s", destination, basename);
        } 
        else 
        {
            strncpy(actual_dst, destination, sizeof(actual_dst) - 1);
            actual_dst[sizeof(actual_dst) - 1] = '\0';
        }
        
        // 检查源文件类型
        struct stat src_st;
        if (lstat(src, &src_st) == -1) 
        {
            printf("cp: cannot stat '%s': %s\n", src, strerror(errno));
            success = 0;
            continue;
        }
        
        if (S_ISDIR(src_st.st_mode)) 
        {
            if (!r_flag) 
            {
                printf("cp: -r not specified; omitting directory '%s'\n", src);
                success = 0;
            } 
            else 
            {
                if (copy_directory(src, actual_dst, f_flag, v_flag, p_flag) == -1)
                    success = 0;
            }
        } 
        else 
        {
            if (copy_file(src, actual_dst, f_flag, v_flag, p_flag) == -1)
                success = 0;
        }
    }
}